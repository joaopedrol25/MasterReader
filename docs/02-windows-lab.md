# MasterReader · First Windows lab

[Foundations](01-foundations.md) · [Project home](../README.md)

**Finish line:** see three 240 × 320 previews and a generated main/pages.h. No ESP32, soldering, administrator access or execution-policy change is required. Run one block at a time in Antigravity's PowerShell terminal.

## 1. Locate the correct folder

If you already cloned the repository, use the existing copy. If starting fresh, follow the clone instructions in the [README](../README.md) first.

```powershell
Get-Location
git rev-parse --show-toplevel
Get-ChildItem
git status --short --branch
git remote -v
```

Look for prepare.py, book.txt and main together. If the parent directory contains a single ereader folder, run `cd .\ereader`. If your folder is named MasterReader, use that name instead. Avoid running git init inside an existing clone.

## 2. Synchronize before editing

If you have unfinished edits, review them with git diff and save them on your own branch before switching. With a clean working tree run these commands.

```powershell
git switch main
git pull --ff-only origin main
git log --oneline -5
```

Git tracks history locally. GitHub hosts the remote copy. origin is the remote alias and main is the branch. pull fetches changes and integrates them. The fast-forward option stops if the histories diverge. If that happens, inspect git status and git log. Keep your local work intact.

## 3. Find or create the virtual environment

```powershell
py --version
Test-Path .\.venv\Scripts\python.exe
```

If the result is True, skip creation. If False, run this once.

```powershell
py -m venv .venv
```

The Windows launcher py starts Python. The -m option runs the venv module. The final argument names the folder. A virtual environment isolates installed packages. Check the interpreter directly.

```powershell
.\.venv\Scripts\python.exe --version
.\.venv\Scripts\python.exe -c "import sys; print(sys.executable)"
```

The printed path should end in .venv\Scripts\python.exe. The initial dot means the current folder. Direct invocation works when PowerShell blocks Activate.ps1. You can keep using it throughout the course. If your editor offers Python: Select Interpreter, select this same executable.

## 4. Install and check Pillow

```powershell
.\.venv\Scripts\python.exe -m pip install Pillow
.\.venv\Scripts\python.exe -m pip show Pillow
.\.venv\Scripts\python.exe -c "from PIL import Image, ImageDraw, ImageFont; print('Pillow OK')"
```

The -m pip form installs into the interpreter you chose. Pillow is the distribution name. PIL is its Python import namespace. Image creates a canvas, ImageDraw adds marks and ImageFont supplies glyphs. Expect Pillow OK.

## 5. Generate and inspect pages

```powershell
.\.venv\Scripts\python.exe prepare.py
Get-Item .\main\pages.h
Start-Process .\preview-1.png
Start-Process .\preview-2.png
Start-Process .\preview-3.png
```

The unmodified sample should report **3 pages generated**. Check MasterReader, Olá, João, ação, coração and café. Confirm the footer progresses from 1/3 to 3/3. Look for clipped letters. The header is text containing decimal numbers, so its file size will exceed 28,800 bytes. The raw image payload is 28,800 bytes.

```powershell
.\.venv\Scripts\python.exe -c "from PIL import Image; im=Image.open('preview-1.png'); print(im.size, im.mode, len(im.tobytes()))"
```

Expected output is `(240, 320) 1 9600`. The middle value is Pillow's one-bit mode. A successful preview validates desktop rendering only.

## 6. Make a controlled change

Start from a clean book.txt. Create a branch once. If the branch already exists, use git switch without -c.

```powershell
git switch -c practice/first-page
```

Open book.txt. Add a short sentence of your own to the first section and save in UTF-8. Leave the lines containing three hyphens in place. Predict whether your new line will fit. Run the converter again and compare the first preview. Then put a line containing only three hyphens before your new sentence and regenerate. A new section starts on a fresh page. Old PNG files can remain after shortening a book. Trust the latest printed count.

```powershell
.\.venv\Scripts\python.exe prepare.py
Start-Process .\preview-1.png
git diff -- book.txt
git status --short
```

## 7. Run desktop tests if GCC is installed

Use a desktop compiler here. The ESP32 cross-compiler produces code for the board.

```powershell
gcc --version
gcc -std=c11 -Wall -Wextra -Werror test.c -o "$env:TEMP\MasterReader-check.exe"
```

Only after compilation succeeds, run the executable.

```powershell
& "$env:TEMP\MasterReader-check.exe"
$LASTEXITCODE
```

Expect exit code 0 and no assertion message. The tests cover both boundaries, the theme and a one-page case. They do not exercise SPI, button wiring or the physical display.

## 8. Document your first change

Use original sample text that you are comfortable sharing. Keep personal books, virtual environments and generated files out of commits. If .venv appears in git status, add a line containing .venv/ to the root .gitignore before staging anything. Stage only the intended practice file.

```powershell
git add -- book.txt
git diff --cached
git commit -m "test: add a reading sample for page layout"
git push -u origin practice/first-page
```

add stages the file. diff --cached shows the exact staged change. commit records a local snapshot. push publishes the branch and -u sets its upstream. Open a pull request into main if you want the example merged. Describe the change, expected page count, actual result, font and any clipping. A useful report distinguishes desktop tests from hardware tests.

## 9. Diagnose common failures

| Symptom | Check |
|---|---|
| Activate.ps1 blocked | Use the explicit interpreter path in step 3 |
| Python executable missing | Verify the current directory and repeat Test-Path |
| No module named PIL | Run step 4 with the same interpreter used in step 5 |
| Editor underlines PIL but import succeeds | Select the .venv interpreter in the editor |
| Cannot open resource | Check for Consolas in Windows Fonts or supply an accessible DejaVuSansMono.ttf |
| book.txt missing | Move to the repository root and repeat step 1 |
| main/pages.h missing | Run prepare.py successfully before compiling |
| Wrong number of pages | Review book.txt, font metrics and the latest console output |
| GCC unavailable | Finish the Python lab first. The optional C test needs a desktop GCC installation |

## Exercises

1. Define an embedded system and give three everyday examples.
2. Why does resetting MasterReader lose the current page while the book survives?
3. Why use Python on the computer and C on the ESP32? Name one cost of that design.
4. Compute bytes per 240 × 320 page for 24, 16, 8 and 1 bit per pixel. Show the formula.
5. Exactly 2 MiB are available for raw page data. Each page takes 9,600 bytes. How many whole pages fit and how many bytes remain? Use 1 MiB = 1,048,576 bytes.
6. Explain main.c, reader.h, prepare.py, pages.h, CMakeLists.txt and .gitignore in one sentence each.
7. What problem does a virtual environment solve? Why can you use it without activation?

<details>
<summary>Check your answers after trying all seven</summary>

1. A computer integrated into a product for a focused job. Examples include a thermostat, printer and game controller.
2. Current page state lives in volatile memory and is initialized at startup. The embedded book remains in flash.
3. Python handles fonts and layout on the computer. C handles GPIO, SPI and navigation. Replacing an embedded book requires another build and flash.
4. Width × height × bits per pixel ÷ 8 gives 230,400, 153,600, 76,800 and 9,600 bytes respectively.
5. 2,097,152 divided by 9,600 gives **218 pages and 4,352 bytes left**. This theoretical budget ignores overhead. The current converter enforces a separate 48-page limit.
6. main.c controls hardware. reader.h defines reader state and actions. prepare.py prepares pages. pages.h stores generated data. CMakeLists.txt describes build configuration. .gitignore excludes matching untracked paths from ordinary staging.
7. Each project gets its own installed packages. Activation adjusts shell lookup. Calling the environment's executable directly selects it explicitly.

</details>

## Completion checklist

- [ ] Explain where the 9,600-byte value comes from.
- [ ] Generate all three original previews and inspect accents.
- [ ] Change a sentence, regenerate and inspect the diff.
- [ ] Record whether the desktop C test ran.
- [ ] Explain which parts still require a hardware test.

Continue with the [build and wiring checklist](../README.md). Verify the actual display markings before connecting power.
