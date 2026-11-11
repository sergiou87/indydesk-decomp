#!/usr/bin/env python3
"""Rebuild DESKADV.EXE with Visual C++ 1.52 and privately supplied resources."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
import omf

ROOT = Path(__file__).resolve().parents[1]
CONFIG = ROOT / "scripts/build.json"


def digest(data):
    return hashlib.sha256(data).hexdigest()


def load_config(version):
    config = json.loads(CONFIG.read_text())
    versions = config.pop("versions")
    if version not in versions:
        raise ValueError("Unknown executable version: " + version)
    config.update(versions[version])
    for original, replacement in config.pop("keeper_symbol_overrides", {}).items():
        index = config["keeper_symbols"].index(original)
        config["keeper_symbols"][index] = replacement
    return config


def extract_resources(data):
    """Convert the NE resource table to historical Win16 RES records."""
    def require(position, size, end):
        if position < 0 or size < 0 or position + size > end:
            raise ValueError("Invalid NE resource bounds")

    require(0, 64, len(data))
    if data[:2] != b"MZ":
        raise ValueError("Original is not an MZ executable")
    ne = struct.unpack_from("<I", data, 0x3c)[0]
    require(ne, 64, len(data))
    if data[ne:ne + 2] != b"NE":
        raise ValueError("Original is not a Win16 NE executable")
    table_offset, resident_offset = struct.unpack_from("<HH", data, ne + 0x24)
    table, end = ne + table_offset, ne + resident_offset
    if table_offset < 64 or end > len(data) or end <= table:
        raise ValueError("Invalid NE resource table")
    require(table, 2, end)
    shift = struct.unpack_from("<H", data, table)[0]
    if shift > 16:
        raise ValueError("Invalid NE resource alignment")

    def identifier(value):
        if value & 0x8000:
            return b"\xff" + struct.pack("<H", value & 0x7fff)
        position = table + value
        require(position, 1, end)
        size = data[position]
        require(position + 1, size, end)
        name = data[position + 1:position + 1 + size]
        if not name or b"\0" in name:
            raise ValueError("Invalid NE resource identifier")
        return name.upper() + b"\0"

    result = bytearray()
    position = table + 2
    while True:
        require(position, 2, end)
        kind = struct.unpack_from("<H", data, position)[0]
        if not kind:
            return bytes(result)
        require(position, 8, end)
        count = struct.unpack_from("<H", data, position + 2)[0]
        position += 8
        require(position, count * 12, end)
        type_id = identifier(kind)
        for _ in range(count):
            offset, size, flags, name = struct.unpack_from("<4H", data, position)
            position += 12
            offset, size = offset << shift, size << shift
            require(offset, size, len(data))
            # RC input retains MOVEABLE/PURE/PRELOAD/DISCARDABLE, not NE state bits.
            result += type_id + identifier(name) + struct.pack("<HI", flags & 0x1070, size)
            result += data[offset:offset + size]


def read_original(path, config):
    data = path.read_bytes()
    try:
        verify_executable(data, config)
    except ValueError as error:
        raise ValueError("Original %s: %s" % (path, error)) from error
    return data


def dos_path(path):
    text = str(path.resolve())
    if any(char in text for char in '"\r\n'):
        raise ValueError("DOSBox mount paths cannot contain quotes or newlines")
    return '"' + text + '"'


def validate_toolchain(toolchain, config):
    for name, expected in config["toolchain"].items():
        path = toolchain / name
        if not path.is_file():
            raise ValueError("Missing toolchain file: " + str(path))
        if digest(path.read_bytes()) != expected:
            raise ValueError("Wrong toolchain file (SHA-256 mismatch): " + str(path))


def checked(command):
    return [command, "if errorlevel 1 goto fail"]


def run_dos(directory, commands, toolchain, emulator, timeout):
    (directory / "STATUS.TXT").unlink(missing_ok=True)
    batch = [
        "@echo off", "C:", "CD \\",
        r"set PATH=T:\BIN",
        r"set INCLUDE=C:\SRC;T:\INCLUDE;T:\MFC\INCLUDE",
        r"set LIB=C:\;T:\LIB;T:\MFC\LIB",
        "set TMP=C:\\", "set TEMP=C:\\",
        "set CL=", "set LINK=", "set DOSX=",
        *commands, "CD \\", "echo OK>STATUS.TXT", "goto done",
        ":fail", "CD \\", "echo FAIL>STATUS.TXT", ":done", "",
    ]
    (directory / "BUILD.BAT").write_bytes("\r\n".join(batch).encode("ascii"))
    is_x = "dosbox-x" in emulator.name.lower()
    config = [
        "[sdl]", "fullscreen=false", "output=surface", "autolock=false",
        "[dosbox]", "memsize=64",
        "[cpu]", "core=dynamic", "cputype=pentium", "cycles=max",
        "[mixer]", "nosound=true", "[midi]", "mpu401=none",
        "[sblaster]", "sbtype=none",
        "[speaker]", "pcspeaker=false", "tandy=off",
    ]
    if is_x:
        config += [
            "[dos]", "lfn=false", "[config]", "files=255",
        ]
    config += [
        "[autoexec]", "@echo off",
        "mount c " + dos_path(directory),
        "mount t " + dos_path(toolchain) + (" -ro" if is_x else ""),
        "C:", "call BUILD.BAT", "exit", "",
    ]
    conf = directory / "DOSBOX.CNF"
    conf.write_text("\n".join(config), encoding="utf-8")
    command = [str(emulator), "-conf", str(conf), "-noconsole"]
    if is_x:
        command += ["-silent", "-nomenu", "-nopromptfolder", "-fastlaunch"]
    env = dict(os.environ, SDL_AUDIODRIVER="dummy", SDL_MAC_BACKGROUND_APP="1")
    process = subprocess.Popen(
        command, cwd=directory, env=env,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
    )
    try:
        stdout, _ = process.communicate(timeout=timeout)
    except (subprocess.TimeoutExpired, KeyboardInterrupt):
        process.kill()
        process.communicate()
        raise
    status = directory / "STATUS.TXT"
    if (process.returncode or not status.is_file()
            or status.read_text().strip() != "OK"):
        logs = "\n".join(
            str(path.relative_to(directory)) + ":\n" + path.read_text("cp437")
            for path in sorted(directory.rglob("*.LOG"))
        )
        raise RuntimeError(
            "DOS build failed:\n" + logs + "\n"
            + stdout.decode("utf-8", errors="replace")
        )


def stage_sources(directory, config):
    source_dir = directory / "SRC"
    source_dir.mkdir()
    for path in sorted((ROOT / "src").iterdir()):
        if path.is_file() and path.suffix.upper() != ".RES":
            shutil.copyfile(path, source_dir / path.name)
    commands = []
    for number, unit in enumerate(config["units"]):
        folder = "U%03d" % number
        (directory / folder).mkdir()
        stem = Path(unit["source"]).stem
        flags = " ".join(filter(None, (
            config["cflags"], unit["flags"],
            config.get("source_cflags", {}).get(unit["source"], ""),
        )))
        response = flags + " /Fo%s.OBJ C:\\SRC\\%s\r\n" % (stem, unit["source"])
        (directory / folder / "CL.RSP").write_bytes(response.encode("ascii"))
        commands += ["CD \\" + folder]
        commands += checked("CL @CL.RSP > BUILD.LOG")
    return commands


def prepare_link(directory, config):
    # OMF permits complete THEADR..MODEND modules concatenated in link order.
    # No compiler-produced records, fixups or instruction bytes are changed.
    with (directory / "APP.OBJ").open("wb") as output:
        for number, unit in enumerate(config["units"]):
            stem = Path(unit["source"]).stem
            output.write((directory / ("U%03d" % number) / (stem + ".OBJ")).read_bytes())
    (directory / "KEEP.OBJ").write_bytes(omf.keeper(config["keeper_symbols"]))
    (directory / "SEGORDER.OBJ").write_bytes(omf.segment_order(config["segments"]))
    for name in ("DESKADV.DEF", "WING.DEF", "WAVEMIX.DEF"):
        shutil.copyfile(directory / "SRC" / name, directory / name)
    response = [
        "KEEP.OBJ APP.OBJ SEGORDER.OBJ", "DESKADV.EXE",
        "DESKADV.MAP " + config["linkflags"],
        config["libraries"], "DESKADV.DEF;", "",
    ]
    (directory / "DESKADV.LNK").write_bytes("\r\n".join(response).encode("ascii"))
    commands = []
    for name in ("WING", "WAVEMIX"):
        commands += checked("IMPLIB /NOLOGO %s.LIB %s.DEF > %s.LOG" % (name, name, name))
    commands += checked("LINK @DESKADV.LNK > LINK.LOG")
    commands += checked("RC DESKADV.RES DESKADV.EXE > RC.LOG")
    return commands


def verify_executable(data, config):
    expected = config["executable"]
    actual = digest(data)
    if len(data) != expected["size"] or actual != expected["sha256"]:
        raise ValueError(
            "Executable mismatch: %d bytes, SHA-256 %s; expected %d bytes, %s"
            % (len(data), actual, expected["size"], expected["sha256"])
        )


def build(toolchain, emulator, output=None, timeout=600, original=None, version="en"):
    config = load_config(version)
    output = output or ROOT / config["output"]
    original_data = read_original(original or ROOT / config["original"], config)
    resources = extract_resources(original_data)
    expected_resources = config["resources"]
    if (len(resources) != expected_resources["size"]
            or digest(resources) != expected_resources["sha256"]):
        raise ValueError("Extracted Win16 resources mismatch")
    validate_toolchain(toolchain, config)
    scratch = ROOT / "tmp"
    scratch.mkdir(exist_ok=True)
    try:
        with tempfile.TemporaryDirectory(prefix="build-", dir=scratch) as temporary:
            directory = Path(temporary)
            (directory / "DESKADV.RES").write_bytes(resources)
            print("Compiling %d C++ translation units..." % len(config["units"]), flush=True)
            run_dos(directory, stage_sources(directory, config), toolchain, emulator, timeout)
            print("Linking and binding Win16 resources...", flush=True)
            run_dos(directory, prepare_link(directory, config), toolchain, emulator, timeout)
            data = (directory / config["executable"]["name"]).read_bytes()
            verify_executable(data, config)
            if data != original_data:
                raise ValueError("Rebuilt executable differs from original")
            output.parent.mkdir(parents=True, exist_ok=True)
            # Publish only a verified file; preserve an existing output on failure.
            stream = tempfile.NamedTemporaryFile(prefix=".deskadv-", dir=output.parent,
                                                  delete=False)
            staged = Path(stream.name)
            try:
                with stream:
                    stream.write(data)
                    stream.flush()
                staged.replace(output)
            finally:
                staged.unlink(missing_ok=True)
            print("Verified %s (%d bytes)\nSHA-256: %s" % (output, len(data), digest(data)))
    finally:
        try:
            scratch.rmdir()
        except OSError:
            # Other builds or user files may still occupy the scratch parent.
            pass


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--toolchain", default=os.environ.get("MSVC152"),
                        help="Visual C++ 1.52 root containing BIN, INCLUDE, LIB and MFC")
    parser.add_argument("--dosbox", default=os.environ.get("DOSBOX"),
                        help="DOSBox-X or DOSBox executable")
    parser.add_argument("--version", choices=("en", "es"), default="en",
                        help="Release to build (default: en)")
    parser.add_argument("--output", type=Path,
                        help="Destination (default: build/DESKADV.EXE or build/spanish/DESKADV.EXE)")
    parser.add_argument("--original", type=Path,
                        help="Original EXE (default: original-game/ or original-game-spa/DESKADV.EXE)")
    parser.add_argument("--timeout", type=int, default=600,
                        help="Maximum seconds per DOS compilation/link phase (default: 600)")
    args = parser.parse_args()
    if not args.toolchain:
        parser.error("provide --toolchain PATH or set MSVC152")
    if args.timeout <= 0:
        parser.error("--timeout must be positive")
    executable = args.dosbox or shutil.which("dosbox-x") or shutil.which("dosbox")
    if not executable:
        parser.error("install DOSBox-X/DOSBox or provide --dosbox PATH")
    emulator = Path(shutil.which(executable) or executable).resolve()
    if not emulator.is_file():
        parser.error("DOSBox executable not found: " + str(emulator))
    try:
        build(Path(args.toolchain).resolve(), emulator,
              args.output.resolve() if args.output else None, args.timeout,
              args.original.resolve() if args.original else None, args.version)
    except (OSError, ValueError, RuntimeError, subprocess.TimeoutExpired) as error:
        print("Build failed: " + str(error), file=sys.stderr)
        return 1
    except KeyboardInterrupt:
        print("Build interrupted.", file=sys.stderr)
        return 130
    return 0


if __name__ == "__main__":
    sys.exit(main())
