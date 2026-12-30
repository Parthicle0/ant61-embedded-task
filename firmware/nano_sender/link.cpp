// Link protocol shared by both boards (D-006)

#include "link.h"

uint16_t crc16(const uint8_t* data, size_t len) {
  uint16_t crc = 0xFFFF;

  for (size_t i = 0; i < len; i++) {
    crc ^= (uint16_t)data[i] << 8; // XOR the byte into the high byte

    for (int bit = 0; bit < 8; bit++) {
      bool topBit = (crc & 0x8000) != 0;
      crc <<= 1;
      if (topBit) crc ^= 0x1021;
    }
  }
  return crc;
}

size_t buildFrame(uint8_t seq, const uint8_t* payload, uint8_t len,
                  uint8_t* out, size_t outSize) {
  size_t total = (size_t)len + 5; // start, SEQ, LEN, CRC high, CRC low
  if (len > MAX_PAYLOAD) return 0;
  if (outSize < total) return 0;

  out[0] = FRAME_START;
  out[1] = seq;
  out[2] = len;
  for (size_t i = 0; i < len; i++) {
    out[3 + i] = payload[i];
  }

  // The CRC covers SEQ, LEN and payload, so it skips the start byte
  uint16_t crc = crc16(&out[1], (size_t)len + 2);
  out[total - 2] = (uint8_t)(crc >> 8);
  out[total - 1] = (uint8_t)(crc & 0xFF);
  return total;
}

void receiverReset(Receiver* rx) {
  rx->state = WAIT_START;
  rx->count = 0;
  rx->crc = 0;
}

RxStatus receiverPush(Receiver* rx, uint8_t byte, Frame* out) {
  switch (rx->state) {
    case WAIT_START:
      // Ignore everything else. This throws away the reset junk.
      if (byte == FRAME_START) rx->state = WAIT_SEQ;
      return RX_BUSY;

    case WAIT_SEQ:
      rx->frame.seq = byte;
      rx->state = WAIT_LEN;
      return RX_BUSY;

    case WAIT_LEN:
      if (byte > MAX_PAYLOAD) {
        receiverReset(rx);
        return RX_BAD_LENGTH;
      }
      rx->frame.len = byte;
      rx->count = 0;
      if (byte == 0) {
        rx->state = WAIT_CRC_HIGH;
      } else {
        rx->state = WAIT_PAYLOAD;
      }
      return RX_BUSY;

    case WAIT_PAYLOAD:
      rx->frame.payload[rx->count] = byte;
      rx->count++;
      if (rx->count == rx->frame.len) rx->state = WAIT_CRC_HIGH;
      return RX_BUSY;

    case WAIT_CRC_HIGH:
      rx->crc = (uint16_t)byte << 8;
      rx->state = WAIT_CRC_LOW;
      return RX_BUSY;

    case WAIT_CRC_LOW: {
      rx->crc |= byte;

      // Frame is all single bytes, so SEQ, LEN and payload sit side by side
      uint16_t expected = crc16((const uint8_t*)&rx->frame, (size_t)rx->frame.len + 2);
      bool match = (rx->crc == expected);
      receiverReset(rx); // clears the state only, the frame bytes stay

      if (!match) return RX_BAD_CRC;
      *out = rx->frame;
      return RX_FRAME_OK;
    }
  }

  // Should never get here. Safety net only, setup() must call receiverReset.
  receiverReset(rx);
  return RX_BUSY;
}
