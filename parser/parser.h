// Expression parser and evaluator
// Runs on the ESP32 (Board B). Also builds on a laptop for testing.
//
// Rules
//   No dynamic memory (no malloc, no new, no String).
//   Never crash on bad input. Return an error code instead.

#ifndef PARSER_H
#define PARSER_H

#include <stddef.h>

// Limits (documented in decision_log.md)
const size_t MAX_INPUT_LEN = 100;  // longest expression accepted
const int    MAX_DEPTH     = 32;   // deepest nesting of brackets and unary minus

// One code for every way an expression can fail
enum ParseError {
  PARSE_OK = 0,
  ERR_NULL_PTR,       // input or result pointer is null
  ERR_EMPTY,          // nothing but spaces
  ERR_TOO_LONG,       // longer than MAX_INPUT_LEN
  ERR_INVALID_CHAR,   // a character that is not part of the grammar
  ERR_SYNTAX,         // characters are valid but in the wrong order
  ERR_BRACKET,        // brackets do not match
  ERR_DEPTH,          // nesting deeper than MAX_DEPTH
  ERR_DIV_ZERO,       // divide by zero
  ERR_SQRT_NEG,       // square root of a negative number
  ERR_OVERFLOW        // number or result exceeds double range (inf / nan)
};


// Evaluate one expression.
//   input   the expression as text, ending in '\0'
//   result  set to the answer when the return value is PARSE_OK
//   returns PARSE_OK or the first error found
ParseError evaluate(const char* input, double* result);

// Short text for an error code, for printing
const char* errorName(ParseError err);

#endif
