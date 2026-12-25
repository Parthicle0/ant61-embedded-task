// Expression parser and evaluator
// Method: recursive descent (D-005)
//
// Grammar:
//   expression := term   { ('+' | '-') term }
//   term       := factor { ('*' | '/') factor }
//   factor     := '-' factor
//               | number
//               | '(' expression ')'
//               | "sqrt" '(' expression ')'

#include "parser.h"
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

// State shared by the parse functions
static const char* g_next = nullptr;  // next character to read
static ParseError g_error = PARSE_OK; // first error found
static int g_depth = 0;               // current nesting level

static double parseExpression();

// Save the first error.
static double fail(ParseError err) {
  if (g_error == PARSE_OK) {
    g_error = err;
  }
  return 0.0;
}

// Return the value, or fail if it overflowed
static double checkFinite(double val) {
  if (!isfinite(val)) return fail(ERR_OVERFLOW);
  return val;
}


// Skip spaces at the current position
static void skipSpaces() {
  while (isspace((unsigned char)*g_next)) {
    g_next++;
  }
}

// Read a number at the current position
static double parseNumber() {
  char* end = nullptr;
  double val = strtod(g_next, &end);
  if (end[-1] == '.' || *end == '.') {
    return fail(ERR_SYNTAX);
  }
  g_next = end;
  return checkFinite(val);
}

// Read '(' expression ')'.
static double parseBrackets() {
  if (*g_next != '(') return fail(ERR_SYNTAX);
  if (g_depth >= MAX_DEPTH) return fail(ERR_DEPTH);

  g_next++; // skip '('
  g_depth++;
  double val = parseExpression();
  g_depth--;

  if (*g_next != ')') return fail(ERR_BRACKET);
  g_next++; // skip ')'
  return val;
}

// Factor := '-' factor | number | '(' expression ')' | sqrt '(' expression ')'
static double parseFactor() {
  if (g_error != PARSE_OK) return 0.0; // stop once anything has failed

  skipSpaces();

  if (isdigit((unsigned char)*g_next)) return parseNumber();
  if (*g_next == '(') return parseBrackets();
  if (*g_next == ')') return fail(ERR_BRACKET);

  // Each unary minus counts as one nesting level
  if (*g_next == '-') {
    if (g_depth >= MAX_DEPTH) return fail(ERR_DEPTH);
    g_next++;
    g_depth++;
    double val = -parseFactor();
    g_depth--;
    return val;
  }

  // No space allowed between "sqrt" and '('
  if (strncmp(g_next, "sqrt", 4) == 0) {
    g_next += 4;
    double val = parseBrackets();
    if (val < 0.0) return fail(ERR_SQRT_NEG);
    return sqrt(val);
  }

  return fail(ERR_SYNTAX);
}

// Term := factor { ('*' | '/') factor }
static double parseTerm() {
  double left = parseFactor();
  skipSpaces();

  while (*g_next == '*' || *g_next == '/') {
    char op = *g_next++;
    double right = parseFactor();

    if (op == '*') {
      left = checkFinite(left * right);
    } else if (right == 0.0) {
      return fail(ERR_DIV_ZERO);
    } else {
      left = checkFinite(left / right);
    }
    skipSpaces();
  }
  return left;
}

// Expression := term { ('+' | '-') term }
static double parseExpression() {
  double left = parseTerm();

  while (*g_next == '+' || *g_next == '-') {
    char op = *g_next++;
    double right = parseTerm();

    if (op == '+') {
      left = checkFinite(left + right);
    } else {
      left = checkFinite(left - right);
    }
  }
  return left;
}

ParseError evaluate(const char* input, double* result) {
  if (input == nullptr || result == nullptr) return ERR_NULL_PTR;

  // Check the length without reading past the limit
  size_t len = strnlen(input, MAX_INPUT_LEN + 1);
  if (len > MAX_INPUT_LEN) return ERR_TOO_LONG;

  // Check that every character belongs to the grammar
  if (strspn(input, "0123456789.+-*/()sqrt \t\r\n") != len) {
    return ERR_INVALID_CHAR;
  }

  // Reset the shared state
  g_next = input;
  g_error = PARSE_OK;
  g_depth = 0;

  // Check for empty input
  skipSpaces();
  if (*g_next == '\0') return ERR_EMPTY;

  // Parse, then check nothing is left over
  double val = parseExpression();
  if (g_error != PARSE_OK) return g_error;
  if (*g_next == ')') return ERR_BRACKET;
  if (*g_next != '\0') return ERR_SYNTAX;

  // Write the result only on success
  if (val == 0.0) val = 0.0;
  *result = val;
  return PARSE_OK;
}

const char* errorName(ParseError err) {
  switch (err) {
    case PARSE_OK:         return "PARSE_OK";
    case ERR_NULL_PTR:     return "ERR_NULL_PTR";
    case ERR_EMPTY:        return "ERR_EMPTY";
    case ERR_TOO_LONG:     return "ERR_TOO_LONG";
    case ERR_INVALID_CHAR: return "ERR_INVALID_CHAR";
    case ERR_SYNTAX:       return "ERR_SYNTAX";
    case ERR_BRACKET:      return "ERR_BRACKET";
    case ERR_DEPTH:        return "ERR_DEPTH";
    case ERR_DIV_ZERO:     return "ERR_DIV_ZERO";
    case ERR_SQRT_NEG:     return "ERR_SQRT_NEG";
    case ERR_OVERFLOW:     return "ERR_OVERFLOW";
    default:               return "ERR_UNKNOWN";
  }
}
