# ANT61 Embedded Test Task

Two microcontrollers talk over a UART link. An Arduino Nano (Board A) takes a maths expression typed into the Serial Monitor and sends it to an ESP32 (Board B). The ESP32 evaluates it and sends back the result or an error name.

```
Board A input:  -sqrt(2+4.25*8)
Board B output: -6
```

It supports `+ - * /`, `sqrt()`, round brackets, decimals, unary minus and spaces. The exact rules are in decision D-004.

Every design decision, measurement and test result is in [decision_log.md](decision_log.md).

## Hardware

| Part | Role |
|---|---|
| Arduino Nano (clone, ATmega328P, 5 V) | Board A, reads input, sends frames, retries |
| Keyestudio ESP32 Core Board (3.3 V) | Board B, parses and evaluates |
| 2.2 kΩ and 3.3 kΩ resistors | Divider that drops the Nano's 5 V TX to 3.0 V for the ESP32 |
| Breadboard and jumper wires | |

## Wiring

| From | Through | To |
|---|---|---|
| Nano D11 (TX) | 2.2 kΩ | ESP32 GPIO16 (RX2), with 3.3 kΩ from GPIO16 to GND |
| ESP32 GPIO17 (TX2) | direct | Nano D10 (RX) |
| Nano GND | direct | ESP32 GND |
| Nano 5V | direct | ESP32 5V |

The ESP32 runs from the Nano's 5V pin. Never plug the ESP32 into USB while the 5V wire is connected. Remove the 5V wire before uploading to the ESP32.

Measured levels are in D-002. The divider gives 3.01 V from 5.05 V. The ESP32 TX line reads 3.26 V at the Nano with both boards running.

## Folders

| Folder | What it holds |
|---|---|
| `parser/` | Expression parser (recursive descent) and its laptop tests |
| `link/` | Framed link protocol (start byte, SEQ, LEN, CRC-16) and its laptop tests |
| `firmware/nano_sender/` | Final Nano sketch |
| `firmware/esp32_evaluator/` | Final ESP32 sketch |
| `board_setup/` | Early bring up sketches: data sizes and the plain text echo test |

`parser/` and `link/` hold the original shared code. The firmware folders hold copies, because the Arduino IDE only builds files inside the sketch folder. After changing a shared file, copy it again:

```bash
cp link/link.h link/link.cpp firmware/nano_sender/
cp link/link.h link/link.cpp parser/parser.h parser/parser.cpp firmware/esp32_evaluator/
```

## Run the laptop tests

Needs a C++ compiler (`g++` or Apple clang).

```bash
cd parser
g++ -std=c++11 -Wall -Wextra parser.cpp test_parser.cpp -o test_parser
./test_parser

cd ../link
g++ -std=c++11 -Wall -Wextra link.cpp test_link.cpp -o test_link
./test_link
```

Both should end with `0 failed`. The parser has 52 tests and the link has 24.

## Upload and run

1. ESP32. Remove the 5V wire. Plug the ESP32 into USB. In the Arduino IDE, open `firmware/esp32_evaluator/esp32_evaluator.ino`, select **ESP32 Dev Module** and upload. Unplug it.
2. Nano. Open `firmware/nano_sender/nano_sender.ino`, select **Arduino Nano** with processor **ATmega328P (Old Bootloader)** and upload.
3. Put the 5V wire back. Plug in only the Nano.
4. Open the Serial Monitor at **9600 baud** with **New Line** selected. Type an expression and press Enter.

Results print as `expression = result`. Errors print as `expression -> ERR_NAME`. Failed attempts print the reason, such as a NAK or a timeout.

## How the link works

Each message is a frame.

```
[0x02 start][SEQ][LEN][payload][CRC16 high][CRC16 low]
```

The first payload byte marks the type. `E` is an expression, `R` a result, `X` an error name and `N` a NAK. The CRC is CRC-16/CCITT-FALSE over SEQ, LEN and payload.

The ESP32 answers a good frame with a result or error frame carrying the same SEQ. A bad CRC gets a NAK, and the Nano resends at once. No reply within 500 ms also triggers a resend, up to 3 retries. Full details are in D-006.

## Testing done

| Test | Result |
|---|---|
| Parser, 52 laptop tests | All pass |
| Link protocol, 24 laptop tests | All pass |
| Echo test, 1000 plain text messages | 999 OK, 1 wrong from a Nano reset |
| ESP32 not answering | 4 attempts, then "Link failed" |
| Nano reset mid run | First framed expression after the reset comes back right |
| Reply wire pulled | Attempt 1 times out, attempt 2 comes back right |
| One flipped bit on attempt 1 | NAK, then the right answer |
| Deepest input, 32 nested brackets, on the ESP32 | 1644 bytes of stack left |
| Nano RAM | 784 of 2048 bytes used |

Outputs and details for each test are in the decision log.

## Known limits

- A `0x02` byte inside line noise can start a false frame and cost one real frame. The retry recovers it. Byte stuffing or a rescan would remove this. See D-006.
- Whole numbers print without `.0`, so the brief's example prints `-6`, not `-6.0`. See D-007.
- `ERR_OVERFLOW` cannot happen within 100 characters. The largest value possible is about 1e99. The check stays as a safety net.

## AI use

AI use is logged in the AI use log at the end of [decision_log.md](decision_log.md).
