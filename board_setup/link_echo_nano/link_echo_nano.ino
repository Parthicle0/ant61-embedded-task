// Link echo test, Nano side (Board A)
// Sends a numbered line to the ESP32 once a second, waits for the echo,
// and counts OK, wrong reply and no reply.
//
// Wiring
//   D11 (TX) -> 2.2k -> midpoint -> ESP32 GPIO16, midpoint -> 3.3k -> GND
//   D10 (RX) <- ESP32 GPIO17
//   GND      -- ESP32 GND
//   5V       -> ESP32 5V (only while the ESP32 USB is unplugged)
//
// Upload with Tools > Processor > ATmega328P (Old Bootloader)

#include <SoftwareSerial.h>

// Create the link port on RX = 10, TX = 11
SoftwareSerial linkSerial(10, 11);

// Counters for OK, wrong reply and no reply
unsigned long countOK = 0;
unsigned long countWrong = 0;
unsigned long countNoReply = 0;

// Message counter for the "ping N" number
unsigned long pingNumber = 1;

const size_t MAX_LINE_LEN = 64;

void setup() {
  // Start USB serial at 9600 for results
  Serial.begin(9600);

  // Start the link port at 9600
  linkSerial.begin(9600);
}

void loop() {
  unsigned long cycleStart = millis();

  // Build the line to send
  char outLine[MAX_LINE_LEN];
  snprintf(outLine, sizeof(outLine), "ping %lu", pingNumber++);

  // Flush any stale unread bytes before sending
  while (linkSerial.available() > 0) {
    linkSerial.read();
  }

  // Send the line plus a newline on the link port
  linkSerial.println(outLine);

  // Wait up to about 500 ms for a reply line ending in a newline
  char inLine[MAX_LINE_LEN];
  size_t inIndex = 0;
  bool gotLine = false;
  unsigned long waitStart = millis();

  while (millis() - waitStart < 500) {
    if (linkSerial.available() > 0) {
      char c = linkSerial.read();
      if (c == '\r') {
        continue; // Ignore carriage returns from println()
      }
      if (c == '\n') {
        inLine[inIndex] = '\0';
        gotLine = true;
        break;
      }
      if (inIndex < MAX_LINE_LEN - 1) {
        inLine[inIndex++] = c;
      }
    }
  }

  // Compare the reply with what you sent and update the counters
  if (!gotLine) {
    countNoReply++;
    strcpy(inLine, "<none>");
  } else if (strcmp(outLine, inLine) == 0) {
    countOK++;
  } else {
    countWrong++;
  }

  // Print the sent line, the reply and the three counts to USB
  Serial.print("Sent: ");
  Serial.print(outLine);
  Serial.print(" | Reply: ");
  Serial.print(inLine);
  Serial.print(" | OK: ");
  Serial.print(countOK);
  Serial.print(" Wrong: ");
  Serial.print(countWrong);
  Serial.print(" NoReply: ");
  Serial.println(countNoReply);

  // Wait so one message goes out each second
  unsigned long elapsed = millis() - cycleStart;
  if (elapsed < 1000) {
    delay(1000 - elapsed);
  }
}
