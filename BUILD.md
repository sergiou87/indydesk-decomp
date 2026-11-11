# Building Indiana Jones and His Desktop Adventures

## Requirements

- Python 3.9 or later. Only the standard library is used.
- DOSBox-X or DOSBox.
- A privately obtained original English or Spanish `DESKADV.EXE` with the
  corresponding size and SHA-256 below.
- Microsoft Visual C++ **1.52**, with **MFC 2.52**:
  - CL 8.00c and its C/C++ compiler passes.
  - Microsoft Segmented Executable Linker 5.60.339.
  - IMPLIB and the Win16 resource binder, RC.
  - Win16 SDK headers/import libraries, large-model Windows CRT
    `LLIBCEW.LIB`, and static MFC library `LAFXCW.LIB`.

The compiler root must contain uppercase `BIN/`, `INCLUDE/`, `LIB/`, and `MFC/`
directories. Select the `MSVC/` directory itself, not an enclosing CD directory.
The exact required files and their SHA-256 hashes are recorded in
[scripts/build.json](scripts/build.json). The installation is read, never changed.

**Visual C++ 1.52c is not interchangeable.** Although its compiler reports the
same version, it supplies MFC 2.53 and different headers/libraries. Other Visual
C++ distributions and modern compilers are not supported substitutes.

## One-command build

```sh
python3 scripts/build.py --toolchain /path/to/MSVC
```

Place the original in ignored `original-game/DESKADV.EXE`, or add
`--original /path/to/DESKADV.EXE`. Original files, extracted `.RES` files, and
generated executables must not be committed.

English (`--version en`) is the default. For Spanish:

```sh
python3 scripts/build.py --toolchain /path/to/MSVC \
  --version es --original /path/to/spanish/DESKADV.EXE
```

Without `--original`, Spanish uses ignored `original-game-spa/DESKADV.EXE`.
The selected original must match the selected version; resources from another
release are rejected before compilation.

For an emulator outside `PATH`:

```sh
python3 scripts/build.py --toolchain /path/to/MSVC --dosbox /path/to/dosbox-x
```

On macOS:

```sh
python3 scripts/build.py --toolchain /path/to/MSVC \
  --dosbox /Applications/dosbox-x.app/Contents/MacOS/dosbox-x
```

On Windows:

```bat
py -3 scripts\build.py --toolchain C:\MSVC --dosbox "C:\DOSBox-X\dosbox-x.exe"
```

`MSVC152` and `DOSBOX` environment variables can replace the corresponding
arguments. `--output PATH` selects a different executable destination;
`--timeout SECONDS` changes the ten-minute limit for each DOS phase.
Run `python3 scripts/build.py --help` for options.

The script can be invoked from any working directory. Its default output is
`build/DESKADV.EXE` for English and `build/spanish/DESKADV.EXE` for Spanish,
beside this repository's sources; a relative `--output` path
is resolved against the current working directory. DOS-side inputs are staged
under short names in a fresh `tmp/` subdirectory. Temporary sources, objects,
PCH files, logs, and link products are removed on success, failure, or ordinary
keyboard interruption. An existing output is replaced only by a verified match.
`build/` and `tmp/` are ignored by Git.

## Build steps

1. Verify the original executable's size and SHA-256, extract its Win16 resources,
   and check required toolchain files against their recorded SHA-256 hashes.
2. Compile all 22 C++ translation units from scratch with the historical tools.
3. Generate WinG and WaveMix import libraries from their symbolic `.DEF` files.
4. Combine complete, unchanged application OMF modules in the required order.
   Generate an external-reference-only keeper and zero-length library segment
   declarations; neither contributes executable code or data.
5. Link with the actual Microsoft SDK, CRT, and MFC libraries.
6. Bind the temporarily extracted `DESKADV.RES` using the historical resource binder.
7. Verify the complete executable's size, SHA-256, and byte equality with the
   original, then write local output atomically.

Original application code and data are never used to patch compiler/linker output.
There is no object cache, generated padding,
placeholder code, executable repair, or scoring step.

### Compiler and linker settings

The build uses the large memory model, 386 instructions, Win16 application
conventions, function COMDATs, pooled strings, release optimization, and
one-byte structure packing:

```text
/nologo /c /AL /G3 /GA /Gyf /O2 /Zp /D_WINDOWS /DNDEBUG
```

`SPEECH.CPP` also uses `/Ycafxwin.h /FpSPEECH.PCH`. Its precompiled-header producer
profile affects compiler-generated vtable ordering and is required for identity.
Each unit has an isolated working directory, so its PCH is always fresh.
Compiler options are passed via `CL.RSP` to avoid DOS command-line length limits.

Language-specific per-unit flags are recorded in `scripts/build.json`.
Spanish defines `/D_SPANISH=1` only for the nine units that need it.
English explicitly defines `/D_SPANISH=0` for `MAINFRM.CPP` and `SPEECH.CPP`
to preserve compiler metadata ordering. A global language define changes
unrelated vtable ordering and is not interchangeable.

Shared sources retain the release-specific tile layout, Spanish `TGEN` reader,
article-gender handling, view storage, and speech message-map ordering.
Spanish's public speed-dialog callback also uses its corresponding symbolic
keeper reference. These distinctions preserve the originals, not modernize them.

The linker uses:

```text
/NOLOGO /MAP /NOD /PACKC:61440 /ALIGN:16 /ONERROR:NOEXE /SEG:1024
```

Library order is:

```text
WING MMSYSTEM WAVEMIX LAFXCW LIBW COMMDLG SHELL LLIBCEW
```

[src/DESKADV.DEF](src/DESKADV.DEF) describes the Windows 3.1 module, segment
attributes, heap, and stack. The symbolic keeper and segment declarations in
[scripts/build.json](scripts/build.json) preserve dead-stripping roots and
library ordering from the matching reconstruction. They are build metadata,
not a claim about the original developers' project files. The small
[scripts/omf.py](scripts/omf.py) writer emits only these zero-byte declarations;
it does not modify compiler-produced objects.

### Embedded resources

The builder extracts a temporary Win16 `DESKADV.RES` input containing the
executable's 101 embedded resources: bitmaps, icons, cursors, menus, dialogs,
string tables, accelerator/version information, and a wave resource. It is
written as a single period-compatible `.RES` file, not rewritten as guessed
`.RC` source. Resource identifiers, flags, contents, and order are preserved.
Only resource memory flags are retained; NE runtime state flags are discarded.
Its size and SHA-256 must match the resource metadata in `scripts/build.json`.
It contains no application machine code. RC binds it directly after linking.
The extracted file is deleted with the temporary build directory.

The original executable is a private build input. External game data, music, and
DLLs are not build inputs. None of these files or embedded resources are distributed here.

## GitHub Actions

[Build and verify](.github/workflows/build.yml) runs on pushes to `main` and can
also be started manually. Its English/Spanish matrix runs regression tests,
builds on Ubuntu with DOSBox under Xvfb, and verifies each complete executable.
The workflow does not run
the game, upload executables as artifacts, or publish releases: those outputs
would redistribute original game assets.

### Compiler archive

Set the repository Actions secret **`MSVC152_ARCHIVE_URL`** to an HTTPS URL
serving a gzip-compressed tar archive without interactive authentication.
A private signed URL is suitable; it must remain valid when workflows run.

The archive must contain these directories directly at its root:

```text
BIN/
INCLUDE/
LIB/
MFC/INCLUDE/
MFC/LIB/
```

Do not wrap them in another `MSVC/` directory. The archive may contain only the
files listed in `scripts/build.json`, or a complete compatible installation.
For a complete installation:

```sh
tar -czf indydesk-msvc152.tar.gz -C /path/to/MSVC BIN INCLUDE LIB MFC
```

Upload and grant access to toolchain files only as permitted by their licenses.
Do not commit the archive or its URL. Actions does not cache or upload the
toolchain or executable.

### Original executables

Set these repository Actions secrets to private HTTPS URLs serving raw
`DESKADV.EXE` files directly, not archives or HTML download pages:

| Release | Secret | Bytes | SHA-256 |
| --- | --- | ---: | --- |
| English | `ORIGINAL_EXE_URL` | 264,208 | `973e706492bd628aa005c39e485b8af3d4b9513e8da3e924a6d7c1dedc3faba0` |
| Spanish | `SPANISH_ORIGINAL_EXE_URL` | 264,800 | `b17425e38df7fe9339ed0995fd05eaf84bce70efcb892fc932c39c066851e7a0` |

Each matrix job downloads its original into temporary storage and rejects any
file that does not match the selected release's size and SHA-256. Keep the
existing English URL unchanged and upload the Spanish EXE separately.

URLs must work without interactive authentication and remain valid when
workflows run. Upload and grant access only as permitted by the applicable rights.
Keep the URL private; do not commit it or print it in CI logs.
The original and extracted resources are not cached or uploaded.

## Regression tests

```sh
python3 -B -m unittest discover -s scripts
```

These use the standard library and require no compiler or emulator. Actual
executable identity is checked separately by every full build.

## Troubleshooting

**Missing toolchain file / SHA-256 mismatch:** select the correct 1.52/MFC 2.52
compiler root and retain the original uppercase directory/file names. The
build intentionally rejects substitutions before compiling.

**Missing original / original mismatch:** supply the supported original
`DESKADV.EXE` via `--original`, or put it in `original-game/` (English) or
`original-game-spa/` (Spanish). Ensure `--version en` or `--version es` matches it.
A modified executable, unsupported release, or download page is not a valid source.

**DOS build failed:** the error includes captured compiler/linker/resource logs
before temporary files are removed. Check the first DOS-side error. A timeout
terminates the emulator and fails the build.

**No display on Linux:** run under Xvfb, as the workflow does:

```sh
xvfb-run --auto-servernum python3 scripts/build.py --toolchain /path/to/MSVC
```

**Executable mismatch:** the output is not published. Verify source changes,
per-unit flags, link metadata, and resource inputs; matching gameplay or named
functions is not sufficient. Expected output must match the selected release's
size and SHA-256 in the original-executables table above.
