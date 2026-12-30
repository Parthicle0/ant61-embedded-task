# Decision Log

ANT61 Embedded Test Task. Parth Patel.

Every decision here is mine. AI lists options and finds sources. I choose. Each AI use is logged at the bottom.

Add an entry the day you make a call. Never delete an old entry. If you change your mind, mark the old one "Replaced by D-0xx" and write a new one. The git history then shows the real order of decisions.

Numbers in square brackets point to the References section.

## Entry template

```markdown
### D-0xx Short title

| Field | Entry |
|---|---|
| Date | YYYY-MM-DD |
| Problem | What needs deciding and why it matters |
| Options | A. ... (pro / con)<br>B. ... (pro / con) |
| Choice | |
| Reason | The deciding factor in one or two lines |
| How I will check it | Test, measurement or demo that proves it works |
| Status | Proposed / Accepted / Replaced by D-0xx |
| Sources | [n] |
| AI used | None, or AI-0xx |
```

## Work log

| Date | Summary |
|---|---|
| 2026-12-15 | Day 1. Listed the hardware on hand and what the task needs. Read the ESP32 and ATmega328P datasheets. Found the 5 V vs 3.3 V logic mismatch, which means level shifting. Compared real hardware against TinkerCAD. Compared wiring options against the parts I own. Chose the Nano and ESP32 on real hardware, with a resistor divider on the Nano TX line. Decisions D-001 and D-002. |
| 2026-12-24 | Day 2. Parts arrived. Chose how the Nano gets a second serial port for the link and set the baud rate. Decision D-003. |
| 2026-12-25 | Day 3. Set up the parser files. Decided which expression forms the parser accepts, the parser method and its limits. Decisions D-004 and D-005. |
| 2026-12-30 | Day 4. Chose the link protocol and the result output format. Wrote and tested the protocol, then the final firmware on both boards. First end to end run works. Decisions D-006 and D-007. |

## Decisions

### D-001 Hardware platform

| Part | Jaycar code | Key facts for this task |
|---|---|---|
| Arduino Nano (clone) | | ATmega328P, 16 MHz, 5 V logic, 2 KB RAM, 32 KB flash. One hardware UART, shared with USB. `double` is 32 bit. [2] [3] |
| Keyestudio ESP32 Core Board | XC3800 | ESP32 WROOM 32 module, dual core 240 MHz, 3.3 V logic, 520 KB SRAM. Three hardware UARTs. `double` is 64 bit. Built in CAN (TWAI) controller. [1] |
| Duinotech DC Voltage Regulator | XC4514 | Adjustable step down module. Not needed while both boards run from USB. |

| Field | Entry |
|---|---|
| Date | 2026-12-15 |
| Problem | Which boards to build the two node demo on |
| Options | A. Nano + ESP32 as on hand (no cost, start today / needs level shifting and SoftwareSerial on the Nano)<br>B. Buy a second ESP32 (same logic level, hardware UART on both ends / costs money, loses the mixed hardware story)<br>C. Simulate in TinkerCAD (no hardware risk / no ESP32 model, no real electrical faults to test) |
| Choice | A |
| Reason | Both boards are on hand, so work starts today. Real hardware gives real electrical faults to test, which the brief values. TinkerCAD has no ESP32 model. Mixed boards also match a real satellite, where subsystems from different vendors talk to each other. |
| How I will check it | Blink sketch on both boards. Print `sizeof(double)` on each and record the output here. Expect 4 on the Nano and 8 on the ESP32.<br>**Result 2026-12-24.** Blink runs on the Nano. Uploads work on both boards. Nano prints `sizeof(double)` = 4, `sizeof(float)` = 4. ESP32 prints `sizeof(double)` = 8, `sizeof(float)` = 4. Sketch saved as `board_setup/check_data_sizes/check_data_sizes.ino`. |
| Status | Accepted |
| Sources | [1] [2] [3] |
| AI used | AI-001 |

### D-002 Logic level shifting

| Field | Entry |
|---|---|
| Date | 2026-12-15 |
| Problem | Nano to ESP32. The Nano drives 5 V. The ESP32 supply pins are rated to 3.6 V absolute maximum, and an input high must stay below VDD + 0.3 V [1, Table 5-1, Table 5-3]. Driving 5 V into the ESP32 breaks its datasheet.<br>ESP32 to Nano. The ATmega328P reads a high above 0.6 × VCC, which is 3.0 V at 5 V [2, Table 32-2]. The ESP32 guarantees only 0.8 × VDD = 2.64 V at full drive current [1, Table 5-3]. The Nano RX pin draws almost no current, so the real level should sit near 3.3 V. Measure it to confirm. |
| Options | A. Direct wire both ways (no parts / 5 V on the ESP32, outside its datasheet)<br>B. 10 kΩ series resistor only (one part / relies on the ESP32 clamp diodes, outside its datasheet)<br>C. Open drain TX on the Nano with the ESP32 internal pull up (no parts / firmware alone protects the ESP32, needs a custom bit banged TX, slow rising edges)<br>D. Run the Nano at 3.3 V (no shifting / the speed grade runs linearly from 10 MHz at 2.7 V to 20 MHz at 4.5 V, so 16 MHz needs about 3.8 V [2, Figure 32-1])<br>E. LM324 as a buffer (on hand / output only reaches VCC − 1.5 V [4], so 1.8 V on 3.3 V or 3.5 V on 5 V)<br>F. Red LED in series (on hand / 1.5 to 2 V drop varies with current, too uncertain)<br>G. Resistor divider from on hand parts, 56 Ω + 47 Ω over 160 Ω (on hand / draws 19 mA from the pin, about half the 40 mA absolute maximum [2, Table 32-1], and the output sags to about 2.55 V under load)<br>H. Resistor divider, 2.2 kΩ over 3.3 kΩ (stays inside both datasheets / parts to buy)<br>I. Level shifter module or a second ESP32 (clean / costs more, covered in D-001) |
| Choice | H. Nano TX → 2.2 kΩ → ESP32 RX2, with 3.3 kΩ to GND. ESP32 TX2 → Nano RX direct. Common ground. |
| Reason | Hardware protects the ESP32 no matter what the code does. Output is 5 V × 3.3 / 5.5 = 3.0 V, above the ESP32 high threshold of 0.75 × 3.3 V = 2.5 V [1, Table 5-3]. A 5.2 V USB rail still gives only 3.1 V. Current is about 0.9 mA. Parts come from the Jaycar RR0680 1% metal film assorted pack [5]. Backup pair is 4.7 kΩ over 6.8 kΩ, which gives 2.96 V. Open drain (C) stays as a stretch goal. |
| How I will check it | Drive Nano TX high with `digitalWrite` and measure the divider output before connecting the ESP32. Expect about 3.0 V. Drive ESP32 TX2 high and measure at Nano RX. Expect close to 3.3 V, above the 3.0 V threshold. Record both readings here.<br>**Result 2026-12-24 (Nano to ESP32 divider).** Nano only, ESP32 not connected. D11 held high. Multimeter readings against GND: Nano 5V pin 5.05 V, D11 5.05 V, divider midpoint 3.01 V. Ratio 3.01 / 5.05 = 0.596, which matches the calculated 3.3 / 5.5 = 0.6. Under the 3.6 V limit and above the 2.5 V threshold.<br>**Result 2026-12-24 (ESP32 to Nano direct wire).** ESP32 only, Nano not connected. GPIO17 held high. Reading against ESP32 GND 3.25 V. The Nano threshold is 0.6 × 5.05 V = 3.03 V, so the margin is 0.22 V. The Nano RX input draws almost no current, so the level should hold once wired.<br>**Result 2026-12-24 (loaded).** Both boards wired and running the echo test. Nano D10 against GND 3.26 V while the line idles. The level holds with the Nano connected. Margin over the 3.03 V threshold is 0.23 V. |
| Status | Accepted. Parts to buy. |
| Sources | [1] [2] [4] [5] |
| AI used | AI-002, AI-003 |

### D-003 Nano serial port and baud rate

| Field | Entry |
|---|---|
| Date | 2026-12-24 |
| Problem | The Nano has one hardware UART, on D0 and D1. The USB chip uses it for uploads and the Serial Monitor, where I type expressions [3]. The link to the ESP32 needs a second serial port on the Nano. The ESP32 needs no choice, because Serial2 on GPIO16 and GPIO17 is free [1]. |
| Options | A. SoftwareSerial (built in, any pins / turns off interrupts while sending, cannot send and receive at the same time [6])<br>B. AltSoftSerial (better timing, sends and receives at the same time / fixed pins D8 and D9, uses Timer1 [7])<br>C. Hardware UART on D0 and D1 for the link (most reliable / must unplug the ESP32 for every upload, Serial Monitor clashes with the link) |
| Choice | A. SoftwareSerial at 9600 baud. Nano D10 = RX, D11 = TX. |
| Reason | Built in and simple. The protocol takes turns. The Nano sends a full frame and then waits for the ACK, so it never needs to send and receive at once. 9600 is the safest speed for SoftwareSerial on a 16 MHz Nano. The Nano reads the whole expression from USB before sending, so typing never overlaps a send. |
| How I will check it | Echo test. Nano sends a fixed string, ESP32 echoes it back. Count errors over a long run and record the count here.<br>**Result 2026-12-24.** Sketches `board_setup/link_echo_nano` and `board_setup/link_echo_esp32`. 1000 messages at 9600 baud, 1 second apart. OK 999, Wrong 1, NoReply 0. The one Wrong is message 1, caused by the Nano reset (see Problems log). The other 999 all matched, which puts the error rate likely below 3 in 1000 (rule of three, 95% confidence). |
| Status | Accepted |
| Sources | [1] [3] [6] [7] |
| AI used | AI-004 |

### D-004 Accepted expression syntax

| Field | Entry |
|---|---|
| Date | 2026-12-25 |
| Problem | The brief lists the operators but not every edge case of how an expression is written. Each edge case needs a clear accept or reject rule before the parser is written. |
| Options | For each case, A. accept or B. reject with an error code.<br>Upper case `SQRT(4)`<br>Spaces between `sqrt` and `(`, as in `sqrt (4)`<br>A leading or trailing decimal point, as in `.5` or `2.`<br>Unary plus, as in `+5`<br>Implied multiplication, as in `2(3)`<br>Spaces between numbers, operators and brackets, as in `2 + 3`<br>Minus right after another operator or minus, as in `2*-3`, `2--3` or `--5` |
| Choice | B for the first five cases. A for spaces and for minus after an operator. `sqrt` must be lower case and touch its bracket. Numbers need digits on both sides of a decimal point, so `0.5` and `2` are fine but `.5` and `2.` are not. Minus is the only unary operator. Multiplication needs `*`. Spaces between numbers, operators and brackets are allowed, as in `2 + 3`. A minus may follow another operator or minus, so `2*-3` = -6, `2--3` = 5 and `--5` = 5. Each minus adds one level of depth, so `MAX_DEPTH` stops a long chain. |
| Reason | The input must match the brief as written. The brief lists `+ - * / sqrt()` and round brackets, and nothing else. A strict grammar has fewer special cases, which means fewer places for bugs and fewer tests to prove. Repeated minus comes free from the grammar rule `factor := '-' factor`, and rejecting it would need extra code. |
| How I will check it | One test per rejected case in `parser/test_parser.cpp`. Each must return an error code, never a number. |
| Status | Accepted |
| Sources | Task brief |
| AI used | AI-005 |

### D-005 Parser method and limits

| Field | Entry |
|---|---|
| Date | 2026-12-25 |
| Problem | The ESP32 needs a way to turn the expression text into a number, with the right precedence, brackets, unary minus and `sqrt`. The parser also needs fixed limits so no input can use unbounded memory or stack. |
| Options | Method<br>A. Recursive descent (one function per grammar rule, unary minus and `sqrt` fit the grammar directly / uses recursion, so it needs a depth limit)<br>B. Shunting yard (converts to postfix with explicit stacks, no recursion / unary minus and `sqrt` need special cases, stacks need fixed sizes)<br>Limits<br>`MAX_INPUT_LEN` and `MAX_DEPTH` |
| Choice | A. Recursive descent. `MAX_INPUT_LEN` = 100 characters. `MAX_DEPTH` = 32 levels, where each bracket and each unary minus is one level. |
| Reason | Method: recursive descent mirrors the grammar rules one to one. Precedence, brackets and `sqrt()` are simple to write and debug, with no dynamic memory. Nesting equals call depth, so capping `MAX_DEPTH` protects the ESP32 stack.<br>Limits: 100 characters is far longer than any real expression and still fits easily in a frame and in RAM on both boards. 32 levels keeps stack use small. A chain of minus signs or nested brackets longer than 32 hits the limit before the stack runs out. |
| How I will check it | Tests at exactly 100 characters (pass) and 101 (ERR_TOO_LONG). Tests at 32 levels (pass) and 33 (ERR_DEPTH), for brackets and for minus signs. On the ESP32, run the deepest input and print the stack high water mark.<br>**Result 2026-12-30 (board).** 32 nested brackets around 1 gave `= 1`. 33 gave `ERR_DEPTH`. <br>**Result 2026-12-30 (ESP32 stack).** A temporary test switch (`STACK_TEST`) in `esp32_evaluator` fed 32 nested brackets around 1 through `handleFrame()` at startup, the same path a real frame takes. It printed `= 1` and a free stack low point of 1644 bytes. The Arduino ESP32 loop task has an 8 KB stack by default, so the deepest allowed input uses about 6.5 KB, including the debug prints, and leaves about 20% spare. Kept `MAX_DEPTH` at 32. The hard depth limit means no input can go deeper than what was measured. |
| Status | Accepted |
| Sources | Task brief |
| AI used | AI-005 |

### D-006 Link protocol

| Field | Entry |
|---|---|
| Date | 2026-12-30 |
| Problem | Raw UART gives no message boundaries and no error detection. The echo test also showed junk on the line after every Nano reset (Problems log). The link needs framing, an error check, and a way to recover from lost or damaged messages. |
| Options | Framing<br>A. Binary frame with sequence number, `[0x02][SEQ][LEN][payload][CRC16]` (SEQ matches each reply to its request)<br>B. Binary frame without SEQ (one byte smaller / a late reply could pass as the current one)<br>C. Text line with checksum, like GPS NMEA (readable / weaker, slower to parse)<br>Error check<br>A. CRC-16 CCITT, 2 bytes (catches every 1 or 2 bit error and every burst up to 16 bits)<br>B. CRC-8, 1 byte (weaker)<br>C. Sum or XOR checksum (misses swapped bytes)<br>Reply<br>A. Result frame is the ACK, NAK on bad CRC (fast retry)<br>B. Result frame is the ACK, no NAK (retry only after timeout)<br>C. Separate ACK then result frame (more traffic and code)<br>Timeout and retries<br>A. 500 ms, 3 retries (about 3 times the worst round trip of about 140 ms)<br>B. 200 ms, 3 retries (close to the worst round trip)<br>C. 1000 ms, 5 retries (a dead link takes 6 s to report) |
| Choice | Framing A. Error check A, the exact variant CRC-16/CCITT-FALSE (poly 0x1021, start 0xFFFF, no reflection, no final XOR) over SEQ, LEN and payload. Several CRCs share the CCITT name with different start values, so the full name matters [8]. Reply A. Timeout and retries A, 500 ms and 3 retries.<br>The first payload byte is a type marker. `E` expression, `R` result, `X` error name, `N` NAK. ASCII letters keep frames readable in debug prints.<br>A frame with LEN over `MAX_PAYLOAD` gets no reply. The Nano times out and retries.<br>If more than `BYTE_TIMEOUT_MS` = 50 ms passes between bytes of one frame, the receiver resets. One byte takes about 1 ms at 9600 baud, so 50 ms only trips when a frame has stalled, such as a pulled wire. |
| Reason | |
| How I will check it | Laptop tests in `link/test_link.cpp`, including the published check value crc16("123456789") = 0x29B1 [8]. Fault tests on the boards: Nano reset mid run, corrupted bytes, a pulled wire, garbage input. Record each result here.<br>**Result 2026-12-30 (laptop).** 24 tests pass in `link/test_link.cpp`. They cover the CRC check value, a frame checked against a CRC from Python's `binascii.crc_hqx`, every payload length from 0 to 120, junk before the start byte, every single bit flip, a bad length, a cut off frame, frames back to back, a good frame after a bad CRC, and the known limit where `0x02` in junk costs one frame. <br>**Result 2026-12-30 (board, ESP32 not answering).** GPIO17 wire unplugged. Nano made 4 attempts, each "no reply in time", then printed "Link failed, no answer from the ESP32". About 2 s in total (4 × 500 ms). <br>**Result 2026-12-30 (board, reset junk).** Sent `2*(4-7)+91 = 85`. Pressed the Nano reset button, which printed the prompt again. The first expression after the reset, `50*13289`, came back right as `664450` on attempt 1. The receiver ignored the junk before the start byte, so the echo test fault from the Problems log no longer happens.<br>**Result 2026-12-30 (board, wire pulled).** Pulled Nano D10 (the reply line from the ESP32) while sending `9*10`, then put it back. Attempt 1 failed with "no reply in time". Attempt 2 came back right as `9*10 = 90`. The ESP32 evaluated the expression twice, which is safe because evaluating has no side effects.<br>**Result 2026-12-30 (board, corrupted byte).** A temporary test switch (`CORRUPT_TEST`) in `nano_sender` flipped one bit of the first expression character on attempt 1 only. Sent `2982+2372`. Attempt 1 failed with "NAK, the ESP32 got a bad CRC". Attempt 2 came back right as `2982+2372 = 5354`. This shows the CRC catches the damage and the NAK triggers an immediate retry. Test switch turned off afterwards.<br>All planned board fault tests done.<br>**Result 2026-12-30 (Nano memory).** `firmware/nano_sender` compile: program 4496 of 30720 bytes (14%). Global variables 784 of 2048 bytes (38%), leaving 1264 bytes for the stack. All big buffers are static and nothing uses dynamic memory, so 784 bytes is close to the real worst case. It matches the estimate of about 539 bytes for the protocol buffers plus about 160 for USB Serial. |
| Status | Accepted |
| Sources | [8] |
| AI used | AI-006 |

### D-007 Result output format

| Field | Entry |
|---|---|
| Date | 2026-12-30 |
| Problem | The ESP32 must turn the double result into text for the reply frame. Full precision shows float noise, such as `0.30000000000000004` for `0.1+0.2`. The brief shows `-6.0` for its example. |
| Options | A. `%.1f` (matches `-6.0` / rounds everything to one decimal, `1/3` prints `0.3`)<br>B. `%f` (fixed 6 decimals, `-6.000000`)<br>C. `%.15g` (15 significant digits, drops trailing zeros / whole numbers print as `-6`, not `-6.0`)<br>D. `%.15g` plus `.0` added to whole numbers (matches the brief and keeps precision / two extra lines of code) |
| Choice | C. `%.15g`. Whole numbers print without `.0`, so the brief's example prints `-6`. |
| Reason | |
| How I will check it | On the board, check `-sqrt(2+4.25*8)` prints `-6`, `0.1+0.2` prints `0.3`, `1/3` prints `0.333333333333333` and `99999999*99999999` prints `9.9999998e+15`.<br>**Result 2026-12-30 (end to end on the boards).** `-sqrt(2+4.25*8) = -6`, `1/ -> ERR_SYNTAX`, `1/0 -> ERR_DIV_ZERO`, empty line `-> ERR_EMPTY`. |
| Status | Accepted |
| Sources | |
| AI used | AI-007 |

## Problems log

| Date | Symptom | Cause | Fix | Evidence |
|---|---|---|---|---|
| 2026-12-15 | No safe divider possible from the resistors on hand | Largest resistor on hand is 160 Ω. A divider from 5 V needs kilohm values to keep pin current low. | Buy the RR0680 assorted pack | Calculation in D-002 option G |
| 2026-12-24 | Nano upload failed with the default processor setting | Clone Nano uses the older bootloader | Tools > Processor > ATmega328P (Old Bootloader). Use this setting for every Nano upload. | Blink uploaded and ran after the change |
| 2026-12-24 | Echo test. The first message after every Nano reset comes back as an empty line and counts as Wrong. All later messages match. | While the Nano resets, D11 floats and the 3.3 kΩ resistor pulls the ESP32 RX line to GND. A UART line idles HIGH, so the ESP32 reads the LOW line as zero bytes. A 0x00 lands at the start of its buffer, and `println` stops at it, so the echo is empty. The ESP32 stays powered through the Nano reset, so the junk stays in its buffer. | Left as is for the echo test. The framing protocol (D-006) ignores every byte before the start byte. | Pressed the Nano reset button several times. Each reset added exactly one Wrong on the next message. Fixed by D-006: after a reset, the first framed expression comes back right on attempt 1. |

## AI use log

| ID | Date | Tool | What I asked | How I used it |
|---|---|---|---|---|
| AI-001 | 2026-12-15 | Claude | Keep a record of my decisions and log each AI use | Formatting and record keeping for this file |
| AI-002 | 2026-12-15 | Claude | List options for level shifting between 5 V and 3.3 V | I checked the options against the datasheets [1] [2] [4] and chose the divider |
| AI-003 | 2026-12-15 | Claude | Find the right resistors at Jaycar | Chose the RR0680 assorted pack [5] |
| AI-004 | 2026-12-24 | Claude | Explain my options for a second serial port on the Nano and what each limit means | Checked the limits against the library docs [6] [7] and chose SoftwareSerial at 9600 |
| AI-005 | 2026-12-25 | Claude | Starter files for the parser and a list of edge cases to decide | Used the starter files as the structure for my parser. Decided each edge case myself. |
| AI-006 | 2026-12-30 | Claude | Options for the link protocol, and starter files for the protocol and final firmware | Chose each part of the protocol myself from the listed options. |
| AI-007 | 2026-12-30 | Claude | Output format options for the result | Chose `%.15g` myself. |
| AI-008 | 2026-12-30 | Claude | Draft a README from my code and decision log | Reviewed and edited the draft |

## References

1. Espressif Systems, *ESP32 Series Datasheet*, v5.3. Section 5 Electrical Characteristics, Table 5-1 Absolute Maximum Ratings, Table 5-3 DC Characteristics. https://documentation.espressif.com/esp32_datasheet_en.pdf
2. Atmel (Microchip), *ATmega328/P Datasheet Complete*, Atmel-42735B, 11/2016. Table 32-1 Absolute Maximum Ratings, Table 32-2 Common DC Characteristics, Figure 32-1 Maximum Frequency vs. VCC. https://cse.unl.edu/~jfalkinburg/cse_courses/2021/236/Atmega328p_full_datasheet.pdf
3. Arduino, *Arduino Nano (A000005) Datasheet*. My board is a clone of this design. https://docs.arduino.cc/resources/datasheets/A000005-datasheet.pdf
4. Texas Instruments, *LM124-N, LM224-N, LM2902-N, LM324-N Datasheet*, SNOSC16D. Output swing 0 V to V+ − 1.5 V. https://www.ti.com/lit/gpn/LM324-N
5. Jaycar, *1/2W 1% Mini Size Metal Film Resistor Pack, 300 Pieces*, RR0680. https://jaycar.com.au/p/RR0680
6. Arduino, *SoftwareSerial Library*, Limitations of This Library. https://docs.arduino.cc/learn/built-in-libraries/software-serial
7. PJRC, *AltSoftSerial Library*. https://www.pjrc.com/teensy/td_libs_AltSoftSerial.html
8. RIOT OS, *CRC16-CCITT checksum variants*, CRC16-CCITT-FALSE parameters and check value. https://api.riot-os.org/group__sys__checksum__crc16__ccitt.html
