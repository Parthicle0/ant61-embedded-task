// Laptop test runner for the link protocol
//
// Build and run from this folder
//   g++ -std=c++11 -Wall -Wextra link.cpp test_link.cpp -o test_link
//   ./test_link

#include <stdio.h>
#include <string.h>
#include "link.h"

static int passed = 0;
static int failed = 0;

static void check(bool ok, const char* name) {
  if (ok) {
    passed++;
  } else {
    failed++;
    printf("FAIL  %s\n", name);
  }
}

// Push bytes until the receiver reports something other than RX_BUSY
static RxStatus pushAll(Receiver* rx, const uint8_t* data, size_t len, Frame* out) {
  for (size_t i = 0; i < len; i++) {
    RxStatus status = receiverPush(rx, data[i], out);
    if (status != RX_BUSY) return status;
  }
  return RX_BUSY;
}

// Check that a received frame holds what was sent
static bool sameFrame(const Frame* f, uint8_t seq, const uint8_t* payload, uint8_t len) {
  if (f->seq != seq) return false;
  if (f->len != len) return false;
  return memcmp(f->payload, payload, len) == 0;
}

static void testCrc() {
  // Published check value for CRC-16 CCITT (start 0xFFFF)
  const uint8_t checkData[] = "123456789";
  check(crc16(checkData, 9) == 0x29B1, "crc16 check value 0x29B1");
}

static void testBuildFrame() {
  const uint8_t payload[] = {'E', '1', '+', '2'};
  // CRC worked out separately with Python: binascii.crc_hqx(data, 0xFFFF)
  const uint8_t expected[] = {0x02, 0x01, 0x04, 'E', '1', '+', '2', 0x2E, 0xF7};
  uint8_t out[MAX_FRAME];

  size_t n = buildFrame(1, payload, 4, out, sizeof(out));
  check(n == sizeof(expected), "buildFrame returns the frame length");
  check(memcmp(out, expected, sizeof(expected)) == 0, "buildFrame gives the expected bytes");

  uint8_t big[MAX_PAYLOAD + 1] = {0};
  uint8_t bigOut[MAX_FRAME + 1];
  check(buildFrame(1, big, MAX_PAYLOAD, bigOut, sizeof(bigOut)) == MAX_FRAME, "buildFrame accepts MAX_PAYLOAD");
  check(buildFrame(1, big, MAX_PAYLOAD + 1, bigOut, sizeof(bigOut)) == 0, "buildFrame rejects a payload over MAX_PAYLOAD");
  check(buildFrame(1, payload, 4, out, 8) == 0, "buildFrame rejects an out buffer that is too small");
}

static void testRoundTrip() {
  uint8_t payload[MAX_PAYLOAD];
  for (size_t i = 0; i < MAX_PAYLOAD; i++) {
    payload[i] = (uint8_t)(i * 7); // includes 0x00 and values above 127
  }

  Receiver rx;
  receiverReset(&rx);
  bool allGood = true;

  // Every payload length, including 0
  for (size_t len = 0; len <= MAX_PAYLOAD; len++) {
    uint8_t data[MAX_FRAME];
    Frame f;
    size_t n = buildFrame((uint8_t)len, payload, (uint8_t)len, data, sizeof(data));
    if (pushAll(&rx, data, n, &f) != RX_FRAME_OK) {
      allGood = false;
    } else if (!sameFrame(&f, (uint8_t)len, payload, (uint8_t)len)) {
      allGood = false;
    }
  }
  check(allGood, "round trip for every payload length");
}

static void testJunk() {
  const uint8_t payload[] = {'E', '1', '+', '2'};
  const uint8_t junk[] = {0x00, 0x00, 0xFF, 0x00, 0x41}; // no 0x02 in here
  uint8_t data[MAX_FRAME];
  size_t n = buildFrame(5, payload, 4, data, sizeof(data));

  Receiver rx;
  Frame f;
  receiverReset(&rx);
  check(pushAll(&rx, junk, sizeof(junk), &f) == RX_BUSY, "junk before the start byte is ignored");
  check(pushAll(&rx, data, n, &f) == RX_FRAME_OK, "good frame arrives after junk");
}

static void testFlippedBits() {
  const uint8_t payload[] = {'E', '1', '+', '2'};
  uint8_t data[MAX_FRAME];
  size_t n = buildFrame(5, payload, 4, data, sizeof(data));

  bool neverAccepted = true;
  bool alwaysBadCrc = true;

  for (size_t i = 0; i < n; i++) {
    for (int bit = 0; bit < 8; bit++) {
      Receiver rx;
      Frame f;
      receiverReset(&rx);

      data[i] ^= (uint8_t)(1 << bit); // flip
      RxStatus status = pushAll(&rx, data, n, &f);
      data[i] ^= (uint8_t)(1 << bit); // flip back

      if (status == RX_FRAME_OK) neverAccepted = false;

      // A flip in the start byte or LEN moves the frame boundary,
      // so those two bytes do not always end in RX_BAD_CRC
      bool isStartOrLen = (i == 0 || i == 2);
      if (!isStartOrLen && status != RX_BAD_CRC) alwaysBadCrc = false;
    }
  }
  check(neverAccepted, "one flipped bit anywhere is never accepted");
  check(alwaysBadCrc, "one flipped bit in SEQ, payload or CRC gives RX_BAD_CRC");
}

static void testRecoverAfterBadCrc() {
  const uint8_t payload[] = {'E', '1', '+', '2'};
  uint8_t data[MAX_FRAME];
  size_t n = buildFrame(5, payload, 4, data, sizeof(data));

  // Same receiver for both frames, with no reset in between.
  // The NAK and retry rely on this.
  Receiver rx;
  Frame f;
  receiverReset(&rx);

  data[4] ^= 0x01; // corrupt one payload byte
  check(pushAll(&rx, data, n, &f) == RX_BAD_CRC, "corrupted frame gives RX_BAD_CRC");
  data[4] ^= 0x01; // put it back

  check(pushAll(&rx, data, n, &f) == RX_FRAME_OK, "good frame arrives after a bad CRC");
  check(sameFrame(&f, 5, payload, 4), "frame after a bad CRC is correct");
}

static void testFakeStartByte() {
  const uint8_t payload[] = {'E', '1', '+', '2'};
  const uint8_t junk[] = {0x00, FRAME_START}; // the last byte looks like a start
  uint8_t data[MAX_FRAME];
  size_t n = buildFrame(5, payload, 4, data, sizeof(data));

  Receiver rx;
  Frame f;
  receiverReset(&rx);

  // The receiver starts a frame at the fake start byte and swallows the
  // real one as SEQ, LEN and payload. Push every byte and count what arrives.
  int good = 0;
  int badCrc = 0;
  pushAll(&rx, junk, sizeof(junk), &f);
  for (size_t i = 0; i < n; i++) {
    RxStatus status = receiverPush(&rx, data[i], &f);
    if (status == RX_FRAME_OK) good++;
    if (status == RX_BAD_CRC) badCrc++;
  }
  check(good == 0, "known limit: 0x02 in junk costs one frame");
  check(badCrc == 1, "the lost frame gives RX_BAD_CRC, so a NAK goes out");

  // The retry brings it back
  check(pushAll(&rx, data, n, &f) == RX_FRAME_OK, "retry arrives after a fake start byte");
}

static void testBadLength() {
  const uint8_t payload[] = {'E', '1', '+', '2'};
  const uint8_t bad[] = {FRAME_START, 0x01, MAX_PAYLOAD + 1};
  uint8_t data[MAX_FRAME];
  size_t n = buildFrame(5, payload, 4, data, sizeof(data));

  Receiver rx;
  Frame f;
  receiverReset(&rx);
  check(pushAll(&rx, bad, sizeof(bad), &f) == RX_BAD_LENGTH, "LEN over MAX_PAYLOAD gives RX_BAD_LENGTH");
  check(pushAll(&rx, data, n, &f) == RX_FRAME_OK, "receiver recovers after a bad length");
}

static void testCutOff() {
  const uint8_t payload[] = {'E', '1', '+', '2'};
  uint8_t data[MAX_FRAME];
  size_t n = buildFrame(5, payload, 4, data, sizeof(data));

  Receiver rx;
  Frame f;
  receiverReset(&rx);
  check(pushAll(&rx, data, n / 2, &f) == RX_BUSY, "half a frame reports RX_BUSY");

  // The main loop does this when a frame stalls for BYTE_TIMEOUT_MS
  receiverReset(&rx);
  check(pushAll(&rx, data, n, &f) == RX_FRAME_OK, "good frame arrives after a cut off frame and a reset");
}

static void testBackToBack() {
  const uint8_t first[] = {'E', '1', '+', '2'};
  const uint8_t second[] = {'E', '9', '/', '3'};
  uint8_t data[2 * MAX_FRAME];
  size_t n1 = buildFrame(1, first, 4, data, MAX_FRAME);
  size_t n2 = buildFrame(2, second, 4, &data[n1], MAX_FRAME);

  Receiver rx;
  Frame got[2];
  int count = 0;
  receiverReset(&rx);

  for (size_t i = 0; i < n1 + n2; i++) {
    Frame f;
    if (receiverPush(&rx, data[i], &f) == RX_FRAME_OK) {
      if (count < 2) got[count] = f;
      count++;
    }
  }

  check(count == 2, "two frames back to back both arrive");
  if (count == 2) {
    check(sameFrame(&got[0], 1, first, 4), "first frame is correct");
    check(sameFrame(&got[1], 2, second, 4), "second frame is correct");
  }
}

int main() {
  testCrc();
  testBuildFrame();
  testRoundTrip();
  testJunk();
  testFlippedBits();
  testRecoverAfterBadCrc();
  testFakeStartByte();
  testBadLength();
  testCutOff();
  testBackToBack();

  printf("\n%d passed, %d failed\n", passed, failed);
  if (failed > 0) return 1;
  return 0;
}
