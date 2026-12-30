// ESP32 evaluator (Board B)
// Receives framed expressions from the Nano, runs the parser, and sends back
// the result or the error name in a frame with the same SEQ. Sends a NAK on
// a bad CRC.
//
// Wiring
//   GPIO16 (RX2) <- divider from Nano D11
//   GPIO17 (TX2) -> Nano D10
//   GND -- GND, 5V <- Nano 5V (this board's USB unplugged)
//
// Shared files: copy link.h, link.cpp, parser.h and parser.cpp into this folder
// Upload with the 5V wire removed.

#include <stdio.h>
#include <string.h>
#include "link.h"
#include "parser.h"

const int RX_PIN = 16;
const int TX_PIN = 17;
const uint32_t DEBUG_BAUD = 115200;
const uint32_t LINK_BAUD = 9600;

static Receiver rx;
static Frame frame; // last good frame
static uint32_t lastByteTime = 0; // when the last byte arrived, in ms

// Send one frame: the type marker, then the text
static void sendReply(uint8_t seq, uint8_t type, const char* text) {
  uint8_t payload[MAX_PAYLOAD];
  uint8_t out[MAX_FRAME];

  size_t textLen = strlen(text);
  if (textLen > MAX_PAYLOAD - 1) textLen = MAX_PAYLOAD - 1;

  payload[0] = type;
  memcpy(&payload[1], text, textLen);

  size_t n = buildFrame(seq, payload, (uint8_t)(textLen + 1), out, sizeof(out));
  Serial2.write(out, n);
}

// Evaluate the expression in a good frame and send the answer
static void handleFrame(const Frame* f) {
  // A good CRC but not an expression. Stay silent.
  if (f->len == 0 || f->payload[0] != TYPE_EXPR) {
    Serial.println("Ignored a frame that is not an expression");
    return;
  }

  size_t exprLen = f->len - 1; // skip the type marker

  // A zero byte would end the text early and hide whatever follows it
  if (memchr(&f->payload[1], '\0', exprLen) != nullptr) {
    sendReply(f->seq, TYPE_ERROR, errorName(ERR_INVALID_CHAR));
    Serial.println("Zero byte in the expression, sent ERR_INVALID_CHAR");
    return;
  }

  // The payload does not end in '\0', so copy the text and add one
  char expr[MAX_PAYLOAD];
  memcpy(expr, &f->payload[1], exprLen);
  expr[exprLen] = '\0';

  double result = 0.0;
  ParseError err = evaluate(expr, &result);

  char text[32];
  if (err == PARSE_OK) {
    snprintf(text, sizeof(text), "%.15g", result); // output format (D-007)
    sendReply(f->seq, TYPE_RESULT, text);
  } else {
    snprintf(text, sizeof(text), "%s", errorName(err));
    sendReply(f->seq, TYPE_ERROR, text);
  }

  Serial.printf("SEQ %u  %s = %s\n", (unsigned)f->seq, expr, text);

  // Lowest free stack so far, in bytes (D-005 stack check)
  Serial.printf("Free stack low point: %u\n", (unsigned)uxTaskGetStackHighWaterMark(NULL));
}

void setup() {
  Serial.begin(DEBUG_BAUD);
  Serial2.begin(LINK_BAUD, SERIAL_8N1, RX_PIN, TX_PIN);
  receiverReset(&rx);
  Serial.println("Evaluator ready");
}

void loop() {
  // Drop a frame that stalled partway through
  if (rx.state != WAIT_START && millis() - lastByteTime > BYTE_TIMEOUT_MS) {
    receiverReset(&rx);
    Serial.println("Frame stalled, receiver reset");
  }

  while (Serial2.available() > 0) {
    uint8_t inByte = (uint8_t)Serial2.read();
    lastByteTime = millis();

    RxStatus status = receiverPush(&rx, inByte, &frame);

    if (status == RX_FRAME_OK) {
      handleFrame(&frame);
    } else if (status == RX_BAD_CRC) {
      // SEQ 0 because the received SEQ might be the corrupted byte
      sendReply(0, TYPE_NAK, "");
      Serial.println("Bad CRC, sent NAK");
    } else if (status == RX_BAD_LENGTH) {
      // Stay silent. The rest of the frame is still arriving, so let the Nano time out.
      Serial.println("Bad length, no reply");
    }
  }
}