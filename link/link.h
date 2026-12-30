// Link protocol shared by both boards (D-006)
// Builds on the Nano, the ESP32 and a laptop for testing.
//
// Frame layout
//   [0x02 start][SEQ][LEN][payload, LEN bytes][CRC16 high][CRC16 low]
//   CRC-16/CCITT-FALSE (poly 0x1021, start 0xFFFF, no reflection, no final XOR)
//   over SEQ, LEN and payload.
//
// Reply rules
//   Good frame  -> ESP32 sends a result frame with the same SEQ. That is the ACK.
//   Bad CRC     -> ESP32 sends a NAK so the Nano retries at once.
//   Bad length  -> ESP32 sends nothing. The Nano times out and retries.
//   No reply    -> Nano waits REPLY_TIMEOUT_MS, then retries, up to MAX_RETRIES.
//
// Rules
//   No dynamic memory. Fixed size buffers only.
//   A bad or partial frame must never crash the receiver.
//   If a frame stalls for BYTE_TIMEOUT_MS, the caller calls receiverReset.

#ifndef LINK_H
#define LINK_H

#include <stdint.h>
#include <stddef.h>

const uint8_t FRAME_START = 0x02;
const size_t MAX_PAYLOAD = 120; // type marker (1) + longest expression (100), with room to spare
const size_t MAX_FRAME = MAX_PAYLOAD + 5; // plus start, SEQ, LEN, CRC high, CRC low
const uint32_t REPLY_TIMEOUT_MS = 500;
const uint32_t BYTE_TIMEOUT_MS = 50; // longest gap allowed between bytes of one frame
const uint8_t MAX_RETRIES = 3;

// Type marker: the first payload byte says what the frame carries.
// ASCII letters, so a frame is easy to read in a debug print.
const uint8_t TYPE_EXPR = 'E'; // Nano to ESP32: 'E' + expression text
const uint8_t TYPE_RESULT = 'R'; // ESP32 to Nano: 'R' + result as text
const uint8_t TYPE_ERROR = 'X'; // ESP32 to Nano: 'X' + error name, e.g. ERR_DIV_ZERO
const uint8_t TYPE_NAK = 'N'; // ESP32 to Nano: 'N' alone, bad CRC, please resend

// The payload has no '\0' at the end. Check len > 0 before reading payload[0].
struct Frame {
  uint8_t seq;
  uint8_t len;
  uint8_t payload[MAX_PAYLOAD];
};
static_assert(offsetof(Frame, payload) == 2, "CRC assumes seq, len, payload sit side by side");

// CRC-16/CCITT-FALSE over len bytes of data.
// Known check value: crc16("123456789") = 0x29B1
uint16_t crc16(const uint8_t* data, size_t len);

// Write a complete frame into out. Returns the number of bytes written,
// or 0 if the payload is too long or out is too small.
// An out buffer of MAX_FRAME bytes always fits.
size_t buildFrame(uint8_t seq, const uint8_t* payload, uint8_t len,
                  uint8_t* out, size_t outSize);

// What the receiver reports after each byte
enum RxStatus {
  RX_BUSY = 0, // waiting for a frame or still collecting one
  RX_FRAME_OK, // a full frame arrived and the CRC matched
  RX_BAD_CRC, // a full frame arrived but the CRC did not match
  RX_BAD_LENGTH // LEN was larger than MAX_PAYLOAD
};

// Which part of the frame the receiver expects next
enum RxState {
  WAIT_START = 0,
  WAIT_SEQ,
  WAIT_LEN,
  WAIT_PAYLOAD, // skipped when LEN is 0
  WAIT_CRC_HIGH,
  WAIT_CRC_LOW
};

// Receiver state, one per board
struct Receiver {
  RxState state; // part of the frame expected next
  uint8_t count; // payload bytes stored so far
  uint16_t crc; // CRC received from the sender
  Frame frame; // frame being filled in
};

// Put the receiver back to waiting for a start byte.
// Call once at startup, and again when a frame stalls.
void receiverReset(Receiver* rx);

// Feed one byte. When it returns RX_FRAME_OK, out holds the frame.
RxStatus receiverPush(Receiver* rx, uint8_t byte, Frame* out);

#endif
