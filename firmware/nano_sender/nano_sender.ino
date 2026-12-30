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

// TODO include SoftwareSerial and link.h

// TODO link port on RX 10, TX 11

// TODO input buffer for one expression (MAX_INPUT_LEN 100 plus the end marker)
// Keep big buffers global or static so the IDE's RAM figure counts them.
// Wrap fixed debug text in F("...") to keep it out of RAM.
// TODO sequence number, goes up by one per new expression
// TODO a Receiver for replies

void setup() {
  // TODO USB serial at 9600 for typing and results
  // TODO link port at 9600
  // TODO reset the receiver
  // TODO print a prompt
}

void loop() {
  // TODO read characters from USB until a newline, with a length guard
  //      (read the whole line before sending, see D-003)

  // TODO for attempt 1 to 1 + MAX_RETRIES:
  //        build the frame and send it
  //        feed reply bytes to the receiver until a frame or REPLY_TIMEOUT_MS
  //        call receiverReset before each attempt and when BYTE_TIMEOUT_MS passes between bytes
  //        check TYPE_NAK before comparing SEQ, since a NAK's SEQ can't be trusted
  //        frame OK with the same SEQ -> print the result or error, stop
  //        NAK or wrong SEQ or timeout -> print why, try again
  // TODO after the last attempt, print that the link failed

  // TODO print the prompt again
}
