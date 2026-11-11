import hashlib
import json
from pathlib import Path
import struct
import tempfile
import unittest
from unittest import mock

import build
import omf


def records(data):
    result = []
    position = 0
    while position < len(data):
        size = struct.unpack_from("<H", data, position + 1)[0]
        end = position + 3 + size
        record = data[position:end]
        if end > len(data) or sum(record) & 0xff:
            raise AssertionError("Invalid OMF record length/checksum")
        result.append((data[position], data[position + 3:end - 1]))
        position = end
    return result


def resource_fixture():
    table = (
        struct.pack("<H", 4)
        + struct.pack("<HHI", 0x8002, 2, 0)
        + struct.pack("<6H", 16, 1, 0x1c30, 0x8065, 0, 0)
        + struct.pack("<6H", 17, 1, 0x1c70, 61, 0, 0)
        + struct.pack("<HHI", 56, 1, 0)
        + struct.pack("<6H", 18, 1, 0x0c30, 0x8066, 0, 0)
        + b"\0\0\x04wave\x05named"
    )
    image = bytearray(304)
    image[:2] = b"MZ"
    struct.pack_into("<I", image, 0x3c, 64)
    image[64:66] = b"NE"
    struct.pack_into("<HH", image, 64 + 0x24, 64, 64 + len(table))
    image[128:128 + len(table)] = table
    image[256:304] = b"A" * 16 + b"B" * 16 + b"C" * 16
    resources = (
        b"\xff\x02\0\xff\x65\0" + struct.pack("<HI", 0x1030, 16) + b"A" * 16
        + b"\xff\x02\0NAMED\0" + struct.pack("<HI", 0x1070, 16) + b"B" * 16
        + b"WAVE\0\xff\x66\0" + struct.pack("<HI", 0x0030, 16) + b"C" * 16
    )
    return bytes(image), resources


class ResourceTests(unittest.TestCase):
    def test_extracts_ordered_numeric_and_named_resources(self):
        original, expected = resource_fixture()
        self.assertEqual(build.extract_resources(original), expected)

    def test_rejects_invalid_headers_and_resource_bounds(self):
        original, _ = resource_fixture()
        invalid = [b"", original[:63], original[:100], original[:200]]
        for offset, replacement in (
            (0, b"XX"), (64, b"PE"), (0x3c, struct.pack("<I", 1000)),
            (64 + 0x24, struct.pack("<H", 0)),
            (64 + 0x26, struct.pack("<H", 1000)),
            (128, struct.pack("<H", 17)),
            (140, struct.pack("<H", 1000)),
            (150, struct.pack("<H", 1000)),
            (176, struct.pack("<H", 1000)),
            (189, b"\xff"),
            (128 + 54, b"\xff\xff"),
        ):
            damaged = bytearray(original)
            damaged[offset:offset + len(replacement)] = replacement
            invalid.append(bytes(damaged))
        for data in invalid:
            with self.subTest(data=data), self.assertRaises(ValueError):
                build.extract_resources(data)

    def test_original_requires_known_size_and_hash(self):
        original, _ = resource_fixture()
        config = {"executable": {"size": len(original), "sha256": build.digest(original)}}
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "DESKADV.EXE"
            with self.assertRaises(FileNotFoundError):
                build.read_original(path, config)
            path.write_bytes(b"wrong original")
            with self.assertRaisesRegex(ValueError, "Original .*Executable mismatch"):
                build.read_original(path, config)
            path.write_bytes(original)
            self.assertEqual(build.read_original(path, config), original)


class LinkDeclarationsTests(unittest.TestCase):
    def test_keeper_contains_only_references(self):
        symbols = ["function_%03d" % number for number in range(250)]
        parsed = records(omf.keeper(symbols))
        self.assertEqual(parsed[0], (0x80, omf.name("keeper")))
        self.assertEqual(parsed[-1], (0x8a, b"\0"))
        self.assertTrue(all(kind == 0x8c for kind, _ in parsed[1:-1]))
        self.assertEqual(b"".join(body for _, body in parsed[1:-1]),
                         b"".join(omf.name(symbol) + b"\0" for symbol in symbols))
        self.assertTrue(all(len(body) <= 1000 for _, body in parsed))

    def test_segments_are_empty_and_ordered(self):
        segments = [["AFX_CORE1_TEXT", "CODE"], ["_TEXT", "CODE"]]
        parsed = records(omf.segment_order(segments))
        self.assertEqual([kind for kind, _ in parsed], [0x80, 0x96, 0x98, 0x98, 0x8a])
        self.assertEqual(parsed[2][1], b"\x48\0\0\x02\x03\x01")
        self.assertEqual(parsed[3][1], b"\x48\0\0\x04\x03\x01")

    def test_omf_bounds(self):
        self.assertEqual(omf.index(127), b"\x7f")
        self.assertEqual(omf.index(128), b"\x80\x80")
        with self.assertRaises(ValueError):
            omf.index(32768)
        with self.assertRaises(ValueError):
            omf.name("x" * 256)


class BuildTests(unittest.TestCase):


    def test_version_metadata_and_isolated_paths(self):
        english = build.load_config("en")
        spanish = build.load_config("es")
        self.assertEqual(english["executable"]["sha256"],
                         "973e706492bd628aa005c39e485b8af3d4b9513e8da3e924a6d7c1dedc3faba0")
        self.assertEqual(spanish["executable"], {
            "name": "DESKADV.EXE", "size": 264800,
            "sha256": "b17425e38df7fe9339ed0995fd05eaf84bce70efcb892fc932c39c066851e7a0",
        })
        self.assertEqual(spanish["resources"], {
            "size": 32574,
            "sha256": "8ca4871685f63d7f82ebd5d3f189300e403b65a4e1009443fa0d38f1b80f8f45",
        })
        self.assertNotEqual(english["original"], spanish["original"])
        self.assertNotEqual(english["output"], spanish["output"])
        self.assertEqual(english["units"], spanish["units"])
        self.assertIn("?OnHScroll@CSpeedDlg@@RECXIIPEVCScrollBar@@@Z",
                      english["keeper_symbols"])
        self.assertIn("?OnHScroll@CSpeedDlg@@RECXIIPEVCScrollBar@@@Z",
                      spanish["keeper_symbols"])
        self.assertNotIn("?OnHScroll@CSpeedDlg@@JECXIIPEVCScrollBar@@@Z",
                         spanish["keeper_symbols"])
        self.assertNotIn("?OnHScroll@CSpeedDlg@@JECXIIPEVCScrollBar@@@Z",
                         english["keeper_symbols"])
        self.assertEqual(english["keeper_symbols"], spanish["keeper_symbols"])
        with self.assertRaisesRegex(ValueError, "Unknown executable version"):
            build.load_config("unknown")

    def test_per_unit_language_flags_and_pch_response_files(self):
        for version in ("en", "es"):
            with self.subTest(version=version), tempfile.TemporaryDirectory() as folder:
                root = Path(folder)
                config = build.load_config(version)
                commands = build.stage_sources(root, config)
                self.assertEqual(commands.count("CL @CL.RSP > BUILD.LOG"), 22)
                self.assertFalse(list((root / "SRC").glob("*.RES")))
                for number, unit in enumerate(config["units"]):
                    response = (root / ("U%03d" % number) / "CL.RSP").read_text()
                    self.assertIn(config["cflags"], response)
                    self.assertIn("C:\\SRC\\" + unit["source"], response)
                    expected = config["source_cflags"].get(unit["source"])
                    if expected:
                        self.assertIn(expected, response)
                    else:
                        self.assertNotIn("_SPANISH", response)
                    if unit["source"] == "SPEECH.CPP":
                        self.assertIn("/Ycafxwin.h /FpSPEECH.PCH", response)
                self.assertNotIn("_SPANISH", config["cflags"])

    def test_toolchain_validation(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            expected = {"toolchain": {"CL.EXE": hashlib.sha256(b"compiler").hexdigest()}}
            with self.assertRaisesRegex(ValueError, "Missing toolchain file"):
                build.validate_toolchain(root, expected)
            (root / "CL.EXE").write_bytes(b"wrong compiler")
            with self.assertRaisesRegex(ValueError, "SHA-256 mismatch"):
                build.validate_toolchain(root, expected)
            (root / "CL.EXE").write_bytes(b"compiler")
            build.validate_toolchain(root, expected)

    def test_hash_and_size_both_required(self):
        config = {"executable": {"size": 3, "sha256": build.digest(b"exe")}}
        build.verify_executable(b"exe", config)
        with self.assertRaisesRegex(ValueError, "Executable mismatch"):
            build.verify_executable(b"bad", config)
        config["executable"]["size"] = 4
        with self.assertRaisesRegex(ValueError, "Executable mismatch"):
            build.verify_executable(b"exe", config)

    def test_mount_path_validation(self):
        with self.assertRaises(ValueError):
            build.dos_path(Path('bad"path'))
        with self.assertRaises(ValueError):
            build.dos_path(Path("bad\npath"))

    def test_link_does_not_change_application_objects(self):
        config = json.loads(build.CONFIG.read_text())
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / "SRC").mkdir()
            for name in ("DESKADV.DEF", "WING.DEF", "WAVEMIX.DEF"):
                (root / "SRC" / name).write_bytes(b"input")
            (root / "DESKADV.RES").write_bytes(b"extracted resources")
            objects = []
            for number, unit in enumerate(config["units"]):
                subdir = root / ("U%03d" % number)
                subdir.mkdir()
                data = b"unaltered-object-" + bytes([number])
                (subdir / (Path(unit["source"]).stem + ".OBJ")).write_bytes(data)
                objects.append(data)
            commands = build.prepare_link(root, config)
            self.assertEqual((root / "APP.OBJ").read_bytes(), b"".join(objects))
            self.assertIn("LINK @DESKADV.LNK > LINK.LOG", commands)
            self.assertIn("RC DESKADV.RES DESKADV.EXE > RC.LOG", commands)
            self.assertEqual((root / "DESKADV.RES").read_bytes(), b"extracted resources")
            records((root / "KEEP.OBJ").read_bytes())
            records((root / "SEGORDER.OBJ").read_bytes())

    def test_failed_build_preserves_output_and_cleans_scratch(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            original, resources = resource_fixture()
            config = root / "build.json"
            config.write_text(json.dumps({
                "versions": {"en": {"original": "original.exe"}},
                "units": [], "resources": {
                    "size": len(resources), "sha256": build.digest(resources),
                },
            }))
            output = root / "build/DESKADV.EXE"
            output.parent.mkdir()
            output.write_bytes(b"existing verified file")
            with mock.patch.object(build, "ROOT", root), \
                    mock.patch.object(build, "CONFIG", config), \
                    mock.patch.object(build, "read_original", return_value=original), \
                    mock.patch.object(build, "validate_toolchain"), \
                    mock.patch.object(build, "stage_sources", return_value=[]), \
                    mock.patch.object(build, "run_dos", side_effect=RuntimeError("compile failed")):
                with self.assertRaisesRegex(RuntimeError, "compile failed"):
                    build.build(root, Path("dosbox"), output)
            self.assertEqual(output.read_bytes(), b"existing verified file")
            self.assertFalse((root / "tmp").exists())

    def test_link_phase_cannot_reuse_compile_status(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / "STATUS.TXT").write_text("OK")
            process = mock.Mock(returncode=0)
            process.communicate.return_value = (b"emulator failed to execute batch", None)
            with mock.patch.object(build.subprocess, "Popen", return_value=process):
                with self.assertRaisesRegex(RuntimeError, "DOS build failed"):
                    build.run_dos(root, [], root, Path("dosbox"), 1)
            self.assertFalse((root / "STATUS.TXT").exists())

    def test_publication_requires_match_and_cleans_scratch(self):
        original, resources = resource_fixture()
        for data in (original, b"bad"):
            with self.subTest(data=data), tempfile.TemporaryDirectory() as folder:
                root = Path(folder)
                config = root / "build.json"
                config.write_text(json.dumps({
                    "versions": {"en": {"original": "original.exe"}},
                    "units": [], "executable": {
                        "name": "DESKADV.EXE", "size": len(original),
                        "sha256": build.digest(original),
                    },
                    "resources": {"size": len(resources), "sha256": build.digest(resources)},
                }))
                source = root / "original.exe"
                source.write_bytes(original)
                output = root / "build/DESKADV.EXE"
                output.parent.mkdir()
                output.write_bytes(b"old")

                def emulate(directory, *_args):
                    self.assertEqual((directory / "DESKADV.RES").read_bytes(), resources)
                    (directory / "DESKADV.EXE").write_bytes(data)

                with mock.patch.object(build, "ROOT", root), \
                        mock.patch.object(build, "CONFIG", config), \
                        mock.patch.object(build, "validate_toolchain"), \
                        mock.patch.object(build, "stage_sources", return_value=[]), \
                        mock.patch.object(build, "prepare_link", return_value=[]), \
                        mock.patch.object(build, "run_dos", side_effect=emulate):
                    if data == original:
                        build.build(root, Path("dosbox"), output, original=source)
                        self.assertEqual(output.read_bytes(), original)
                    else:
                        with self.assertRaisesRegex(ValueError, "Executable mismatch"):
                            build.build(root, Path("dosbox"), output, original=source)
                        self.assertEqual(output.read_bytes(), b"old")
                self.assertFalse((root / "tmp").exists())
                self.assertEqual(list(output.parent.iterdir()), [output])

    def test_bad_original_fails_before_compiling(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            path = root / "DESKADV.EXE"
            path.write_bytes(b"wrong original")
            with mock.patch.object(build, "ROOT", root), \
                    mock.patch.object(build, "run_dos") as run:
                with self.assertRaisesRegex(ValueError, "Original .*Executable mismatch"):
                    build.build(root, Path("dosbox"), root / "output.exe", original=path)
            run.assert_not_called()
            self.assertFalse((root / "tmp").exists())

    def test_wrong_language_original_is_rejected_before_compiling(self):
        original, resources = resource_fixture()
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            source = root / "original.exe"
            source.write_bytes(original)
            config = root / "build.json"
            config.write_text(json.dumps({
                "executable": {"size": len(original), "sha256": build.digest(original)},
                "resources": {"size": len(resources), "sha256": build.digest(resources)},
                "versions": {
                    "en": {"original": "original.exe"},
                    "es": {"original": "spanish.exe", "executable": {
                        "size": len(original), "sha256": build.digest(b"other release"),
                    }},
                },
            }))
            with mock.patch.object(build, "ROOT", root), \
                    mock.patch.object(build, "CONFIG", config), \
                    mock.patch.object(build, "run_dos") as run:
                with self.assertRaisesRegex(ValueError, "Original .*Executable mismatch"):
                    build.build(root, Path("dosbox"), root / "output.exe",
                                original=source, version="es")
            run.assert_not_called()
            self.assertFalse((root / "tmp").exists())

    def test_timeout_terminates_emulator(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            process = mock.Mock()
            process.communicate.side_effect = [
                build.subprocess.TimeoutExpired("dosbox", 1), (b"", None),
            ]
            with mock.patch.object(build.subprocess, "Popen", return_value=process):
                with self.assertRaises(build.subprocess.TimeoutExpired):
                    build.run_dos(root, [], root, Path("dosbox"), 1)
            process.kill.assert_called_once_with()
            self.assertEqual(process.communicate.call_count, 2)

    def test_all_cpp_files_are_built_once(self):
        config = json.loads(build.CONFIG.read_text())
        sources = [unit["source"] for unit in config["units"]]
        self.assertEqual(len(sources), 22)
        self.assertEqual(len(sources), len(set(sources)))
        self.assertEqual(set(sources), {path.name for path in (build.ROOT / "src").glob("*.CPP")})
        self.assertEqual(config["units"][-2],
                         {"source": "SPEECH.CPP", "flags": "/Ycafxwin.h /FpSPEECH.PCH"})


if __name__ == "__main__":
    unittest.main()
