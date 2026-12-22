<p align="center">
  <img src="docs/masm-lite.png" alt="MASM Lite, a Windows editor for x86 assembly" width="100%">
</p>

# MASM Lite

A native Windows editor for writing and running **32-bit x86 assembly** with Microsoft MASM and Irvine32. The editor opens with a sample program and displays build messages and program output in the same window.

[**Download for Windows x64**](https://github.com/Haider-Abbas-Official/MASM-Lite/releases/latest) · [Toolchain setup](#toolchain-setup) · [Build from source](#build-from-source)

## Quick start

1. Download **MASM-Lite-Windows-x64.zip** from Releases and extract it into a writable folder.
2. Launch **MASM Lite.exe**. You can edit and save assembly files immediately.
3. Set up the local toolchain to assemble and run code. Press **F5** to run the sample, which prints **30**.

| Feature | What it does |
| --- | --- |
| Syntax highlighting | Colors common instructions, registers, directives, Irvine calls, strings, and comments. |
| Assemble, link, and run | Runs the current editor text, including unsaved edits, with **F5**. Press **Esc** to stop a running program. |
| Output and input | Shows assembler messages and program output. Click the console to enter input, or use **Run-ASM.cmd** for a full Windows console. |
| Practice files | Try a counter loop, an input-and-output example, and a toolchain diagnostic. |

### Examples

| File | Expected result |
| --- | --- |
| [Sample.asm](Sample.asm) | Adds 10 and 20 and prints **30**. |
| [Loop.asm](Examples/Loop.asm) | Adds the integers from 1 through 5 and prints **15**. |
| [Input.asm](Examples/Input.asm) | Doubles a number. Enter **21** for **+42**. |

## Toolchain setup

The Windows download contains the editor and examples. Assembling and linking require a locally obtained Microsoft MASM and Irvine32 toolchain under the **tools/** folder beside the executable.

1. Review the applicable terms and obtain the matching archives specified in [packages.json](packages.json) from the original providers. [Microsoft Visual Studio 2022 redistribution information](https://learn.microsoft.com/visualstudio/releases/2022/redistribution) · [Kip Irvine's setup guide](https://asmirvine.com/gettingStartedVS2022/)
2. Put the archives in a **packs/** directory beside **stage.py**. Run **py stage.py** from that folder with Python 3.9 or newer. The script checks the archive hashes and extracts the required files into **tools/**.
3. Run **Check-Offline.cmd** to test the setup. The diagnostic prints **30** and intentionally returns **30** as its process exit code.

The editor also works with an existing compatible **tools/** folder that you are licensed to use. Use one editor instance per folder because instances share the temporary **Build/** directory.

## Build from source

Use GNU Make, an x86-64 Windows target toolchain from MinGW-w64, Python 3.9+, and Pillow. From an MSYS2 MinGW64 shell or a Linux cross-compilation environment, run the following in the repository root.

```sh
python3 -m pip install Pillow
make
```

If the toolchain commands use unprefixed names, run **make WINCC=gcc WINDRES=windres PYTHON=python**. The build generates the icon and creates **MASM Lite.exe**. Run **make test** with a native C compiler to check syntax recognition and scrollbar math.

| Source | Contents |
| --- | --- |
| [studio.c](studio.c) | Win32 editor, file operations, build commands, and console |
| [paint.h](paint.h) and [syntax.h](syntax.h) | Editor layout, colors, and token recognition |
| [rails.h](rails.h) and [railmath.h](railmath.h) | Scrollbar controls and geometry |
| [app.rc](app.rc) and [icon.py](icon.py) | Windows version information and application icon |

Built by [Haider Abbas](https://github.com/Haider-Abbas-Official).
