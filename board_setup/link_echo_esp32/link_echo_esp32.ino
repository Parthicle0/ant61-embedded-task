// Link echo test, ESP32 side (Board B)
// Reads a line from the Nano on Serial2 and sends the same line back.
//
// Wiring
//   GPIO16 (RX2) <- divider midpoint from Nano D11
//   GPIO17 (TX2) -> Nano D10
//   GND          -- Nano GND
//   5V           <- Nano 5V (only while this board's USB is unplugged)
//
// Upload with the 5V wire removed.

// Buffer to hold one incoming line, with a fixed maximum length

const size_t MAX_LINE_LEN = 128;
char lineBuffer[MAX_LINE_LEN];
size_t lineIndex = 0;

void setup() {
  // Start USB serial for debug prints (115200 also shows the boot message)
  Serial.begin(115200);

  // Start Serial2 at 9600 with pins given: SERIAL_8N1, RX 16, TX 17
  Serial2.begin(9600, SERIAL_8N1, 16, 17);
}

void loop() {
  // Read bytes from Serial2 into the buffer until a newline
  while (Serial2.available() > 0) {
    char incomingByte = Serial2.read();

     // Ignore carriage returns
    if (incomingByte == '\r') {
      continue;
    }

    // When a full line arrives...
    if (incomingByte == '\n') {
      lineBuffer[lineIndex] = '\0'; // Null-terminate the string

      // Send it back on Serial2 with a newline
      Serial2.println(lineBuffer);

      // Print the line to USB for debugging
      Serial.print("Echoed: ");
      Serial.println(lineBuffer);

      // Clear the buffer for the next line
      lineIndex = 0;
      lineBuffer[0] = '\0';
    } 

    // Guard against a line longer than the buffer
    else if (lineIndex < MAX_LINE_LEN - 1) {
      lineBuffer[lineIndex++] = incomingByte;
    }
  }
}
