# MasterReader from scratch · Module 01

[Project home](../README.md) · [Windows lab](02-windows-lab.md) · [Exercises](02-windows-lab.md#exercises)

**Goal:** explain how a sentence in a text file becomes pixels on a pocket reader. Finish this module by making a three-page preview on Windows. You can do the entire lab without connecting the board.

## What we are building

MasterReader is a USB-powered prototype with an ESP32-C3 Super Mini, a 2-inch 240 × 320 SPI TFT advertised as ST7789V, and three physical buttons. The target enclosure is PETG. Verify the actual module markings before wiring. The prototype embeds a short book during compilation. A new book currently requires regenerating pages, rebuilding and flashing.

| Part | Working assumption | Why it matters |
|---|---|---|
| CPU | Single-core 32-bit RISC-V, up to 160 MHz | The compiler must target ESP32-C3 |
| Internal SRAM | 400 KB nominal, shared with the system | Buffer size matters |
| Flash | Often 4 MB on Super Mini boards, check your unit | Code, partitions and content share space |
| TFT | 240 columns, 320 rows in portrait | Sets page dimensions |
| Wireless | Wi-Fi and Bluetooth LE available | Future features, currently unused |
| Firmware | C with ESP-IDF and FreeRTOS | Controls hardware and input timing |
| Desktop tool | Python with Pillow | Performs layout and font rendering before compilation |

## Course map

Work through each topic by predicting the result, implementing one change, testing it, explaining the result, then documenting and committing it. This chapter covers the foundations and first lab. The remaining modules are the planned course sequence.

| Module | Topic | Practical outcome |
|---|---|---|
| 01 | Embedded systems | Trace a page from TXT to LCD |
| 02 | Electronics | Identify ground, supply, logic levels and switch contacts |
| 03 | Git and GitHub | Review diffs, branch, commit and open a pull request |
| 04 | Python | Read UTF-8 files and split paragraphs |
| 05 | Images | Draw text and pack one-bit rows |
| 06 | C | Use arrays, structures, pointers and bit operations |
| 07 | ESP-IDF | Configure, compile and flash |
| 08 | GPIO | Read buttons with pull-ups and debounce |
| 09 | SPI | Trace clock, data and control lines |
| 10 | Display | Initialize the controller and send RGB565 rows |
| 11 | Reader | Navigate pages and switch themes |
| 12 | FreeRTOS | Understand scheduling and input timing |
| 13 | Storage and networking | Load and transfer books |
| 14 | Power | Measure consumption and plan portable operation |
| 15 | Product design | Measure, model, print and test a PETG enclosure |

**Planned milestones.** V0.1 is the current prototype under test. V0.2 adds dynamic text, V0.3 a library, V0.4 persistent bookmarks, V0.5 Wi-Fi transfers, V0.6 EPUB conversion, V0.7 adjustable appearance, V0.8 battery management, V0.9 the printed enclosure and V1.0 a validated portable reader.

## Lesson 1 · Embedded systems

An embedded system is a computer built into a product to perform a focused job. An air conditioner reads sensors and adjusts cooling. A 3D printer coordinates motion and temperature. A controller scans buttons. A washing machine sequences cycles, a microwave tracks time and a digital thermometer converts a sensor signal into a reading.

For MasterReader, describe the job as input, processing and output. Press Next, check the book boundary, then draw the selected page. The input is electrical, the decision is software and the output is visual.

## Lesson 2 · Inside the microcontroller

The microcontroller unit (MCU) integrates a processor, memory and peripherals. The Super Mini board also gives you connectors and supporting electronics. Identify the chip, USB connector and labeled pins on your own board.

1. **CPU.** A compiler translates C into instructions for the RISC-V processor. In the example below, start at one, add one, then store two. A compiler may simplify the calculation.
2. **SRAM.** Working memory holds changing state, function stacks, task data and temporary buffers. Expect ordinary variables to lose their values after power loss.
3. **Flash.** Nonvolatile storage holds firmware and embedded pages. Future bookmarks need an explicit write to persistent storage. Declaring a variable alone does not save it.
4. **ROM.** Manufacturer-provided routines participate in startup before the bootloader loads the application.
5. **Peripherals.** GPIO handles digital signals. SPI sends display data. I²C is another bus often used for sensors. UART carries serial data. A board can also expose native USB. The actual console depends on configuration.

```c
int page = 1;
page = page + 1;  // now 2
```

**Predict:** if you reset the current reader on page three, which page appears? Page one. The firmware initializes the page index to zero on every boot.

## Lesson 3 · Computer versus microcontroller

| Resource | Example Acer notebook | MasterReader |
|---|---|---|
| CPU architecture | x86-64 | 32-bit RISC-V |
| Working memory | 8 GB | 400 KB nominal SRAM |
| Persistent storage | 256 GB SSD | Board-dependent flash |
| System | Windows or Linux | FreeRTOS under ESP-IDF |
| Main job here | Layout, compilation, preview | Input and display |
| Hardware interface | Usually through adapters | GPIO and peripheral pins |

A full-page image is small on a laptop. On the MCU, even one color buffer takes a substantial share of working memory. We move expensive font processing to the computer and stream a row at a time on the board.

## Lesson 4 · Pixels and bitmaps

In portrait orientation the top-left pixel is (0, 0). The last is (239, 319). Multiply 240 columns by 320 rows to get **76,800 pixels**. A bitmap records which value each pixel has.

Read each row below from left to right. Ones make the letter A. Zeros leave the background visible.

```c
unsigned char letter_A[7][5] = {
    {0,0,1,0,0},
    {0,1,0,1,0},
    {1,0,0,0,1},
    {1,1,1,1,1},
    {1,0,0,0,1},
    {1,0,0,0,1},
    {1,0,0,0,1}
};
```

This teaching array uses 35 bytes because each element is a byte. Packing eight binary pixels into one byte saves space. With one padded byte per row the same letter uses seven bytes. The full display width divides evenly by eight.

## Lesson 5 · Calculate memory before writing code

RGB565 gives red 5 bits, green 6 and blue 5. That yields 32 × 64 × 32 = 65,536 possible colors. A bit has two states. Eight bits make one byte. One KiB is 1,024 bytes.

| Format | Calculation | Bytes per full page |
|---|---|---:|
| RGB888 | 76,800 × 24 ÷ 8 | 230,400 |
| RGB565 | 76,800 × 16 ÷ 8 | 153,600 |
| 8-bit grayscale | 76,800 × 8 ÷ 8 | 76,800 |
| 1-bit monochrome | 76,800 ÷ 8 | 9,600 |

A full RGB565 buffer is 150 KiB, about 37.5% of a nominal 400 KiB budget. Actual free memory is smaller. Monochrome storage saves (1 − 9,600 ÷ 153,600) × 100 = **93.75%** per page. Three pages occupy 28,800 raw bytes. The generated C source is larger because it spells out numbers as text.

### Trace one pixel through the real code

1. Each packed row uses 240 ÷ 8 = 30 bytes.
2. Pixel (9, 2) falls in byte 30 × 2 + floor(9 ÷ 8) = 61, counting from zero.
3. The bit position within that byte is 9 % 8 = 1. The mask is 128 shifted right once, or 64. The most significant bit comes first.
4. The C expression below tests whether that bit is set. Conversion to bool makes any nonzero result true.

```c
bool ink = pages[state.page][30*y+x/8] & (128>>(x%8));
row[x] = (ink == state.dark) ? 0xffff : 0;
```

5. In dark mode an ink pixel becomes white (0xffff) and the background becomes black (0x0000). Switching themes reverses that decision.
6. The row holds 240 unsigned 16-bit values, just **480 bytes**. The firmware reuses that buffer 320 times. Sending a whole page still transfers 153,600 pixel bytes plus controller commands. Storage savings and SPI traffic are different measurements.

## Lesson 6 · Follow a book through the system

```mermaid
flowchart TD
    A[book.txt] --> B[Python and Pillow]
    B --> C[PNG previews]
    B --> D[main/pages.h]
    D --> E[ESP-IDF build]
    F[main.c and reader.h] --> E
    E --> G[USB flash]
    G --> H[ESP32-C3]
    I[Buttons] --> H
    H --> J[SPI display]
```

The PNG is for human inspection. The build consumes the generated header. Changing a PNG has no effect on the device.

### Read prepare.py in execution order

1. Path locates files relative to the current working directory. Start in the folder containing book.txt. textwrap splits long lines. Pillow provides Image, ImageDraw and ImageFont.
2. Load a 16-pixel monospaced font. Windows uses Consolas when available. Other systems need DejaVuSansMono.ttf accessible to Pillow.
3. Divide 220 usable pixels by the measured width of M. Truncating gives a whole number of columns. Ten pixels remain on either side.
4. Read UTF-8 with optional byte-order mark. Split sections at a line containing exactly three hyphens. Wrap each line and preserve empty lines.
5. Slice lines into groups of 14. Reject zero pages or more than 48. This is a prototype limit. Flash partition size still matters.
6. Create a one-bit 240 × 320 image. Draw each line at x = 10, y = 6 + 20 × line index. Draw a separator at y = 289 and the footer at y = 294.
7. Save a PNG, pack pixels with tobytes and assert a length of 9,600 bytes. Write decimal byte values into main/pages.h. Re-run this after editing book.txt.

### Read the firmware in execution order

1. ESP-IDF starts FreeRTOS and calls app_main. The button pins use internal pull-ups. A pressed switch connects its pin to ground, so a low reading means pressed.
2. start_display configures SPI, resets the panel, exits sleep, selects RGB565 and enables the display.
3. draw selects columns 0–239 and rows 0–319. It expands each packed row and sends it to the LCD.
4. The loop asks FreeRTOS to delay for about 20 ms between samples. Three consecutive changed samples confirm a transition. Holding a button produces one action until release. Drawing time and scheduling affect timing.
5. press receives a pointer to the current Reader. Key 0 moves back, 1 toggles the theme and 2 advances. Boundary checks keep indices valid. The firmware redraws after each confirmed press.

## Lesson 7 · Technology reference

| Tool or concept | Purpose here |
|---|---|
| Python and Pillow | Prepare text and rasterize glyphs on the computer |
| C | Express state, masks and device control |
| ESP-IDF | Espressif framework for building, flashing and using peripherals |
| FreeRTOS | Schedules tasks and allows the polling task to sleep |
| Git and GitHub | Track local changes and share their history |
| CMake and GCC | Configure the build and compile for the selected processor |
| SPI and GPIO | Carry display data and control electrical signals |
| UTF-8 | Encode characters such as ã and ç. The font must also contain each glyph |
| Bitmap and RGB565 | Store ink positions compactly and transmit color values |
| Python virtual environment | Keep project dependencies separate |

## Lesson 8 · Explore the repository

| File | What to inspect |
|---|---|
| [main.c](../main/main.c) | Start at app_main, then follow start_display and draw |
| [reader.h](../main/reader.h) | Reader stores page and dark. press changes them through a pointer |
| [prepare.py](../prepare.py) | Desktop conversion pipeline |
| [book.txt](../book.txt) | Editable test input with forced page breaks |
| main/pages.h | Generated constant byte arrays, absent from a fresh clone |
| [Root CMakeLists.txt](../CMakeLists.txt) | Sets minimum CMake version, imports ESP-IDF through IDF_PATH and names MasterReader |
| [Component CMakeLists.txt](../main/CMakeLists.txt) | Registers main.c, local headers and driver dependency |
| [.gitignore](../.gitignore) | Excludes local build outputs and generated pages from normal staging |
| [README.md](../README.md) | Entry point, proposed wiring and hardware checklist |
| [test.c](../test.c) | Desktop assertions for page limits, theme and single-page behavior |

```c
typedef struct { int page; bool dark; } Reader;
Reader state = {.page = 0, .dark = true};
```

The actual initializer omits page. C initializes that remaining field to zero. Page index zero corresponds to the first element of pages. Python numbers the visible footer from one. In test.c, assert checks a condition and stops the test on failure when assertions are enabled.

**Next:** [Run the Windows lab and solve the exercises](02-windows-lab.md).
