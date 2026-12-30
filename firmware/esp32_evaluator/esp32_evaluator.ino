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

// TODO include link.h and parser.h

// TODO a Receiver

void setup() {
  // TODO USB serial at 115200 for debug
  // TODO Serial2 at 9600, SERIAL_8N1, RX 16, TX 17
  // TODO reset the receiver
}

void loop() {
  // TODO feed every byte from Serial2 to the receiver
  // TODO if more than BYTE_TIMEOUT_MS passed since the last byte, call receiverReset first

  // TODO RX_FRAME_OK:
  //        turn the payload into a string ending in '\0'
  //        run evaluate()
  //        PARSE_OK -> format the number (output format still to decide, D-007)
  //        error    -> errorName()
  //        send the reply frame with the same SEQ

  // TODO RX_BAD_CRC: send a NAK
  // TODO RX_BAD_LENGTH: decide whether to NAK or stay silent

  // TODO optional: on the first deepest input, print uxTaskGetStackHighWaterMark(NULL)
  //      for the D-005 stack check
}
