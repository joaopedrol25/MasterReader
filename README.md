# MasterReader

## Learn from scratch

1. [Module 01 · Hardware, memory and code walkthrough](docs/01-foundations.md)
2. [Windows lab · Setup, previews, Git, exercises and answers](docs/02-windows-lab.md)


A USB-powered pocket reader for ESP32-C3 Super Mini and a 240 × 320 ST7789V SPI TFT. Prototype 01 tests readability, navigation and wiring before enclosure design. Desktop tests passed. Firmware compilation and bench validation are pending.

## 1. Preview on Windows

Install Git and Python 3 with the Windows launcher. Open PowerShell in a parent directory and use a fresh clone. Leave any existing project folder intact.

```powershell
git clone https://github.com/joaopedrol25/ereader.git MasterReader
cd MasterReader
py -m pip install Pillow
py prepare.py
Start-Process .\preview-1.png
```

Expect three PNG previews and main/pages.h. The first page includes Olá, João and a 1/3 footer. The script uses Consolas on Windows or DejaVu Sans Mono elsewhere. Check that text fits before flashing. Use a UTF-8 book.txt with a line containing only three hyphens to force a page break. Long paragraphs wrap automatically. Run prepare.py again after every edit. Each page occupies 9,600 bytes in flash. The sample limit is 48 pages and the final app must fit its flash partition.

## 2. Build before wiring

Install [ESP-IDF for Windows](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/get-started/windows-setup.html). Select ESP-IDF 5.5.x for this prototype. Open its ESP-IDF PowerShell in the cloned directory after generating pages.

```powershell
idf.py --version
idf.py set-target esp32c3
idf.py build
```

Set the target once. A missing pages.h means the preview step has not completed. Optional desktop tests with GCC from the project root use `gcc -Wall -Werror test.c -o check.exe` followed by `.\check.exe`. Success produces no output. Delete check.exe after testing.

## 3. Wire with USB disconnected

Confirm the actual board model, printed labels and module voltage first. This proposed map assumes a seven-pin GMT020-02 module compatible with 3.3 V power and logic. Stop if markings differ. Use GPIO numbers, independent of physical pin order. Use USB power only for this stage.

| TFT label | ESP32-C3 |
|---|---|
| GND | GND |
| VCC | 3V3 after verifying module rating |
| SCL / SCK | GPIO6 |
| SDA / MOSI | GPIO7 |
| RST / RES | GPIO10 |
| DC | GPIO3 |
| CS | GPIO4 |

SCL and SDA carry SPI clock and data on this module. No MISO connection is needed. Each normally open button connects its GPIO to GND when pressed. Internal pull-ups are enabled. On four-leg switches use contacts that only connect when pressed.

| Button | GPIO |
|---|---|
| Back | 0 |
| Theme | 1 |
| Next | 5 |

Start with just the screen. Unplug USB before adding the buttons. Keep wires short. Do not connect a battery during these tests.

## 4. Flash and verify

Use a USB data cable. Find the board in Device Manager under Ports and replace COM5 with its actual port. Flashing replaces the existing application.

```powershell
idf.py -p COM5 flash monitor
```

Exit monitor with Ctrl+]. Serial output depends on the board console configuration. If native USB shows no logs, check the console channel in menuconfig under Component config → ESP System Settings → Channel for console output and select USB Serial/JTAG for a native USB board. Rebuild and flash.

- [ ] Boot shows page 1/3. Verify accents and all four edges.
- [ ] Back stays on page 1. Next twice reaches 3/3 and another press stays there.
- [ ] Theme reverses foreground and background without changing page.
- [ ] Holding Next advances once. Reset returns to page 1.
- [ ] Record board revision, IDF version, port and any failures in a GitHub issue.

If logs advance but the screen stays blank, disconnect power and verify CS, DC, reset, ground and the actual display controller. A desktop preview cannot validate panel offsets or inversion.

## 5. Make your first change

```powershell
git switch -c test/my-first-book
# Edit book.txt, regenerate previews and inspect them
py prepare.py
git diff -- book.txt
git add book.txt
git commit -m "test: add my first reading sample"
git push -u origin test/my-first-book
```

Open a pull request into main with test results. Keep personal or copyrighted books out of Git. This prototype embeds pages at build time. Runtime TXT loading, bookmarks, EPUB, Wi-Fi and battery operation are future milestones.
