// Nano sender (Board A)
// Reads an expression from the Serial Monitor, sends it to the ESP32 in a
// frame, waits for the result, retries on NAK or timeout, prints the answer.
//
// Wiring (same as the echo test)
//   D11 (TX) -> 2.2k -> ESP32 GPIO16, with 3.3k to GND
//   D10 (RX) <- ESP32 GPIO17
//   GND -- GND, 5V -> ESP32 5V (ESP32 USB unplugged)
//
// Shared files: copy link.h and link.cpp into this folder (see README)
// Upload with ATmega328P (Old Bootloader)
// Set the Serial Monitor to 9600 baud and "New Line"

#include <SoftwareSerial.h>
#include "link.h"

const int RX_PIN = 10;
const int TX_PIN = 11;
const uint32_t USB_BAUD = 9600;
const uint32_t LINK_BAUD = 9600;
const size_t MAX_EXPR = 100; // same as MAX_INPUT_LEN in parser.h

// How one attempt ended
enum ReplyStatus {
  REPLY_OK = 0, // result or error frame with the right SEQ
  REPLY_NAK, // ESP32 got a bad CRC
  REPLY_WRONG_SEQ, // late answer to an earlier expression, ignored
  REPLY_DAMAGED, // reply had a bad CRC, a bad length or an unknown type
  REPLY_TIMEOUT // nothing useful within REPLY_TIMEOUT_MS
};

static SoftwareSerial linkPort(RX_PIN, TX_PIN);

// Big buffers are static so the IDE's RAM figure counts them
static uint8_t payload[MAX_EXPR + 1]; // type marker, then the expression
static size_t exprLen = 0; // characters typed so far
static bool tooLong = false; // the line went past MAX_EXPR
static uint8_t sendBuf[MAX_FRAME];
static Receiver rx;
static Frame reply;
static uint8_t seq = 0; // goes up by one per new expression

static void printPrompt() {
  Serial.println();
  Serial.println(F("Type an expression and press Enter"));
}

// Read what has been typed so far. Returns true when a full line is in.
static bool readLine() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();

    if (c == '\n') return true;
    if (c == '\r') continue;

    if (exprLen < MAX_EXPR) {
      payload[1 + exprLen] = (uint8_t)c; // payload[0] is the type marker
      exprLen++;
    } else {
      tooLong = true; // drop the extra characters
    }
  }
  return false;
}

// Decide what a good frame means
static ReplyStatus checkReply() {
  if (reply.len == 0) return REPLY_DAMAGED;

  // Check for a NAK first, because its SEQ can't be trusted
  uint8_t type = reply.payload[0];
  if (type == TYPE_NAK) return REPLY_NAK;
  if (type != TYPE_RESULT && type != TYPE_ERROR) return REPLY_DAMAGED;
  if (reply.seq != seq) return REPLY_WRONG_SEQ;
  return REPLY_OK;
}

// Collect reply bytes until a frame arrives or time runs out
static ReplyStatus waitForReply() {
  uint32_t startTime = millis();
  uint32_t lastByteTime = startTime;

  while (millis() - startTime < REPLY_TIMEOUT_MS) {
    // Drop a frame that stalled partway through
    if (rx.state != WAIT_START && millis() - lastByteTime > BYTE_TIMEOUT_MS) {
      receiverReset(&rx);
    }

    if (linkPort.available() == 0) continue;

    uint8_t inByte = (uint8_t)linkPort.read();
    lastByteTime = millis();

    RxStatus status = receiverPush(&rx, inByte, &reply);
    if (status == RX_FRAME_OK) {
      ReplyStatus result = checkReply();
      if (result != REPLY_WRONG_SEQ) return result;
      // A late reply to an earlier expression. Ignore it and keep waiting.
    }
    if (status == RX_BAD_CRC || status == RX_BAD_LENGTH) return REPLY_DAMAGED;
  }
  return REPLY_TIMEOUT;
}

static void printStatus(ReplyStatus status) {
  switch (status) {
    case REPLY_OK: Serial.println(F("OK")); break;
    case REPLY_NAK: Serial.println(F("NAK, the ESP32 got a bad CRC")); break;
    case REPLY_WRONG_SEQ: break; // never gets here, waitForReply ignores these
    case REPLY_DAMAGED: Serial.println(F("reply was damaged")); break;
    case REPLY_TIMEOUT: Serial.println(F("no reply in time")); break;
  }
}

// Print the expression and its answer. The payload has no '\0', so use the length.
static void printAnswer() {
  Serial.write(&payload[1], exprLen);
  if (reply.payload[0] == TYPE_RESULT) {
    Serial.print(F(" = "));
  } else {
    Serial.print(F(" -> "));
  }
  Serial.write(&reply.payload[1], reply.len - 1);
  Serial.println();
}

// Send the expression, with retries, and print what happened
static void sendExpression() {
  seq++;
  payload[0] = TYPE_EXPR;
  size_t frameLen = buildFrame(seq, payload, (uint8_t)(exprLen + 1), sendBuf, sizeof(sendBuf));

  for (uint8_t attempt = 1; attempt <= 1 + MAX_RETRIES; attempt++) {
    // Start clean: throw away old bytes and any half finished frame
    while (linkPort.available() > 0) {
      linkPort.read();
    }
    receiverReset(&rx);

    linkPort.write(sendBuf, frameLen); // returns once every byte is sent

    ReplyStatus status = waitForReply();
    if (status == REPLY_OK) {
      printAnswer();
      return;
    }

    Serial.print(F("Attempt "));
    Serial.print(attempt);
    Serial.print(F(" failed: "));
    printStatus(status);
  }

  Serial.println(F("Link failed, no answer from the ESP32"));
}

void setup() {
  Serial.begin(USB_BAUD);
  linkPort.begin(LINK_BAUD);
  receiverReset(&rx);
  printPrompt();
}

void loop() {
  // Read the whole line before sending anything (D-003)
  if (!readLine()) return;

  if (tooLong) {
    Serial.println(F("Too long, the limit is 100 characters"));
  } else {
    sendExpression();
  }

  // Get ready for the next line
  exprLen = 0;
  tooLong = false;
  printPrompt();
}