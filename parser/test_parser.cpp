// ./test_parser
#include <stdio.h>
#include <math.h>
#include "parser.h"

static int passed = 0;
static int failed = 0;

// Expect a number back, within a small relative tolerance
static void expectValue(const char* input, double expected) {
  double result = 0.0;
  ParseError err = evaluate(input, &result);
  // 1e-9 relative tolerance accommodates IEEE-754 double rounding across chained operations
  double tolerance = 1e-9 * (fabs(expected) > 1.0 ? fabs(expected) : 1.0);
  if (err == PARSE_OK && fabs(result - expected) <= tolerance) {
    passed++;
  } else {
    failed++;
    printf("FAIL  \"%s\"  expected %.10g  got %s %.10g\n",
           input, expected, errorName(err), result);
  }
}

// Expect a specific error code back
static void expectError(const char* input, ParseError expected) {
  double result = 0.0;
  ParseError err = evaluate(input, &result);
  if (err == expected) {
    passed++;
  } else {
    failed++;
    printf("FAIL  \"%s\"  expected %s  got %s\n",
           input, errorName(expected), errorName(err));
  }
}

int main() {
  // Example from the task brief
  expectValue("-sqrt(2+4.25*8)", -6.0);
  expectError("1/0", ERR_DIV_ZERO);

  // Basic operators
  expectValue("42", 42.0);       // single number
  expectValue("2+3", 5.0);       // addition
  expectValue("10-4", 6.0);      // subtraction
  expectValue("6*7", 42.0);      // multiplication
  expectValue("15/3", 5.0);      // division

  // Precedence and left to right order
  expectValue("2+3*4", 14.0);    // multiplication before addition
  expectValue("20-12/4", 17.0);  // division before subtraction
  expectValue("10-3-2", 5.0);    // left-to-right subtraction
  expectValue("24/6/2", 2.0);    // left-to-right division
  expectValue("12/3*2", 8.0);    // left-to-right mixed * and /

  // Unary minus
  expectValue("-5", -5.0);       // negative number
  expectValue("--5", 5.0);       // double minus
  expectValue("---5", -5.0);     // triple minus
  expectValue("2*-3", -6.0);     // minus after *
  expectValue("2--3", 5.0);      // minus after -
  expectValue("-(2+3)", -5.0);   // minus before brackets

  // Brackets and nesting
  expectValue("(2+3)*4", 20.0);         // brackets override precedence
  expectValue("((2+3)*(4-1))", 15.0);   // nested brackets
  expectValue("(((7)))", 7.0);          // redundant nested brackets

  // sqrt
  expectValue("sqrt(0)", 0.0);              // sqrt of zero
  expectValue("sqrt(9)", 3.0);              // perfect square
  expectValue("sqrt(3*3+4*4)", 5.0);        // expression inside sqrt
  expectValue("sqrt(sqrt(16))", 2.0);       // nested sqrt

  // Decimals and spaces
  expectValue("0.5+2.25", 2.75);                       // decimal addition
  expectValue("   2   +   3  *  (  4 - 1 )   ", 11.0); // extra spaces
  expectValue("sqrt(  25  )", 5.0);                    // spaces inside sqrt brackets

  // Every error code at least once
  expectError("", ERR_EMPTY);               // empty string
  expectError("   \t  ", ERR_EMPTY);        // spaces only
  expectError("SQRT(9)", ERR_INVALID_CHAR); // uppercase letters rejected
  expectError("2^3", ERR_INVALID_CHAR);     // unknown operator rejected
  expectError("sqrt (9)", ERR_SYNTAX);      // space between sqrt and '('
  expectError(".5", ERR_SYNTAX);            // missing leading digit
  expectError("2.", ERR_SYNTAX);            // missing trailing digit
  expectError("+5", ERR_SYNTAX);            // unary plus rejected
  expectError("2(3)", ERR_SYNTAX);          // missing '*' before bracket
  expectError("2*/3", ERR_SYNTAX);          // consecutive binary operators
  expectError("(2+3", ERR_BRACKET);         // missing closing bracket
  expectError("2+3)", ERR_BRACKET);         // extra closing bracket
  expectError("sqrt(9", ERR_BRACKET);       // unclosed sqrt bracket
  expectError("5/(3-3)", ERR_DIV_ZERO);     // divide by zero expression
  expectError("sqrt(-1)", ERR_SQRT_NEG);    // negative literal in sqrt
  expectError("sqrt(2-5)", ERR_SQRT_NEG);   // negative expression in sqrt

  // Limits: MAX_INPUT_LEN (100) and MAX_DEPTH (32)
  expectValue("1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+10", 59.0);     // 100 chars (at MAX_INPUT_LEN)
  expectError("1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1", ERR_TOO_LONG); // 101 chars (over limit)
  expectValue("((((((((((((((((((((((((((((((((1))))))))))))))))))))))))))))))))", 1.0);          // 32 nested brackets (at MAX_DEPTH)
  expectError("(((((((((((((((((((((((((((((((((1)))))))))))))))))))))))))))))))))", ERR_DEPTH);   // 33 nested brackets (over limit)
  expectValue("--------------------------------1", 1.0);                                          // 32 unary minuses (at MAX_DEPTH)
  expectError("---------------------------------1", ERR_DEPTH);                                   // 33 unary minuses (over limit)

  // Null pointer checks (tested directly so helpers never print a null string)
  double dummyResult = 0.0;
  if (evaluate(nullptr, &dummyResult) == ERR_NULL_PTR) {
    passed++; // null input pointer
  } else {
    failed++;
    printf("FAIL  null input pointer  expected ERR_NULL_PTR\n");
  }

  if (evaluate("1+1", nullptr) == ERR_NULL_PTR) {
    passed++; // null result pointer
  } else {
    failed++;
    printf("FAIL  null result pointer  expected ERR_NULL_PTR\n");
  }

  printf("\n%d passed, %d failed\n", passed, failed);
  return failed == 0 ? 0 : 1;
}