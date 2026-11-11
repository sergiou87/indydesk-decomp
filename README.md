# Indiana Jones and His Desktop Adventures

A **byte-for-byte matching decompilation** of *Indiana Jones and His Desktop
Adventures*, released in 1996 by LucasArts (Lucasfilm Games LLC).

The shared reconstructed C++ sources build the English and Spanish releases of
the original 16-bit Windows executable,
`DESKADV.EXE`, using Microsoft Visual C++ 1.52 and MFC 2.52. This is not a modern
port, a gameplay rewrite, or the original developers' recovered source code.
Source organization and names are reconstructed; original behavior, including
bugs and compiler-sensitive constructs, is preserved.

## Building

Install Python 3.9 or later and DOSBox-X or DOSBox, then provide the required
Visual C++ 1.52 installation and a privately obtained original `DESKADV.EXE`:

```sh
python3 scripts/build.py --toolchain /path/to/MSVC --original /path/to/DESKADV.EXE
```

See [BUILD.md](BUILD.md) for toolchain setup, emulator options, and GitHub Actions.
No Python packages or research repository are required. The original executable
supplies embedded resources only; its size and SHA-256 are verified before use.
Alternatively, put it in ignored `original-game/DESKADV.EXE`.

For Spanish, supply the Spanish original and select its build profile:

```sh
python3 scripts/build.py --toolchain /path/to/MSVC \
  --version es --original /path/to/spanish/DESKADV.EXE
```

English remains the default. Spanish originals can also live in ignored
`original-game-spa/DESKADV.EXE`. Output is written only after size, SHA-256, and
full byte equality with the selected original pass:

| Release | Output | Bytes | SHA-256 |
| --- | --- | ---: | --- |
| English | `build/DESKADV.EXE` | 264,208 | `973e706492bd628aa005c39e485b8af3d4b9513e8da3e924a6d7c1dedc3faba0` |
| Spanish | `build/spanish/DESKADV.EXE` | 264,800 | `b17425e38df7fe9339ed0995fd05eaf84bce70efcb892fc932c39c066851e7a0` |

## Repository contents

- [src/](src/): 22 C++ translation units, shared headers, implementation includes,
  and Windows module/import definitions. Original embedded resources are not included.
- [scripts/](scripts/): standalone build driver, minimal OMF link-declaration
  writer, build configuration, and regression tests.
- [.github/workflows/build.yml](.github/workflows/build.yml): compile and verify
  both releases using private build inputs, without uploading executables.

The historical tools compile and link all game code. Modern Python only stages
files, declares zero-byte linker references and segment order, combines complete
object modules without altering them, and verifies the result. No generated
instructions, object fixups, or executable bytes are patched. There are no
decompilation inventories, placeholders, disassembly listings, progress trackers,
compiler binaries, or bundled game executables.
Embedded resources are extracted into temporary build storage, never committed.
Full executables include original assets and are not published as artifacts or
releases by this repository's workflows.

## Running

Use the rebuilt executable with the data and support files from your own game
installation for the same language, including `DESKTOP.DAW`, the Win16 WinG
runtime, and WaveMix.
These external files are not included. Run it in a compatible Windows environment,
such as Windows 3.1; DOSBox alone does not supply Windows.

## Credits and rights

Indiana Jones and His Desktop Adventures was created by LucasArts. Indiana Jones,
the original game, and its embedded resources remain the property of their
respective rights holders. Microsoft compiler tools, SDK headers, MFC, and runtime
libraries retain their respective rights and are not distributed in this
repository.

This is an unofficial source reconstruction, not a claim of authorship of the
original game or an endorsement by Lucasfilm, LucasArts, Disney, or Microsoft.
