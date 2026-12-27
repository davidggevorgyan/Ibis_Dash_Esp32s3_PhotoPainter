import re
import shutil
import struct
import sys
import tempfile
import unittest
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tests")]
import check_screens  # noqa: E402
import new_layout  # noqa: E402


def rewrite(path, level, first_pixel=0):
    """Recompresses a picture, optionally giving its first pixel another palette colour."""
    data = path.read_bytes()
    start = data.index(b"IDAT")
    end = start + 4 + struct.unpack(">I", data[start - 4:start])[0]
    rows = bytearray(zlib.decompress(data[start + 4:end]))
    rows[1] = first_pixel
    body = b"IDAT" + zlib.compress(bytes(rows), level)
    path.write_bytes(data[:start - 4] + struct.pack(">I", len(body) - 4) + body
                     + struct.pack(">I", zlib.crc32(body)) + data[end + 4:])


class LayoutsTest(unittest.TestCase):
    def test_every_layout_has_a_thumbnail(self):
        logic = (ROOT / "firmware/layout_logic.h").read_text()
        previews = (ROOT / "firmware/layout_previews.h").read_text()
        for ident in re.findall(r'^\s+X\("([^"]+)",', logic, re.M):
            self.assertIn(f'"/preview/{ident}.png"', previews, "run tools/preview.sh")

    def test_changed_missing_and_new_pictures_are_noticed(self):
        with tempfile.TemporaryDirectory() as tmp:
            rendered = Path(tmp)
            self.assertEqual(check_screens.compare(rendered, check_screens.APPROVED), ["no pictures, run tools/preview.sh"])
            shutil.copytree(check_screens.APPROVED, rendered, dirs_exist_ok=True)
            self.assertEqual(check_screens.compare(rendered, check_screens.APPROVED), [])

            shutil.copy(rendered / "filled.png", rendered / "classic.png")
            (rendered / "editorial.png").rename(rendered / "bento.png")
            problems = check_screens.compare(rendered, check_screens.APPROVED)
            self.assertEqual([problem.split(":")[0] for problem in problems], ["bento.png", "editorial.png", "classic.png"])

    def test_only_changed_pixels_count(self):
        with tempfile.TemporaryDirectory() as tmp:
            rendered = Path(tmp) / "rendered"
            shutil.copytree(check_screens.APPROVED, rendered)
            picture = rendered / "classic.png"
            rewrite(picture, level=1)
            self.assertNotEqual(picture.read_bytes(), (check_screens.APPROVED / "classic.png").read_bytes())
            self.assertEqual(check_screens.compare(rendered, check_screens.APPROVED), [])

            rewrite(picture, level=9, first_pixel=1)
            self.assertEqual(check_screens.compare(rendered, check_screens.APPROVED), ["classic.png: 1 pixel changed"])

            data = bytearray(picture.read_bytes())
            data[23] -= 1  # one row less
            picture.write_bytes(data)
            self.assertEqual(check_screens.compare(rendered, check_screens.APPROVED), ["classic.png: size changed"])

    def test_approving_nothing_keeps_the_approved_pictures(self):
        with tempfile.TemporaryDirectory() as tmp:
            rendered, approved = Path(tmp) / "rendered", Path(tmp) / "approved"
            rendered.mkdir()
            shutil.copytree(check_screens.APPROVED, approved)
            with self.assertRaisesRegex(SystemExit, "^no pictures, run tools/preview.sh$"):
                check_screens.approve(rendered, approved)
            self.assertEqual(check_screens.compare(approved, check_screens.APPROVED), [])

    def test_new_layout_adds_a_file_and_one_line(self):
        with tempfile.TemporaryDirectory() as tmp:
            firmware = Path(tmp) / "firmware"
            firmware.mkdir()
            shutil.copy(ROOT / "firmware/layout_logic.h", firmware)
            before = (firmware / "layout_logic.h").read_text()

            new_layout.add(Path(tmp), "scaffoldtest", "Scaffold test")

            after = (firmware / "layout_logic.h").read_text()
            self.assertEqual(after.count("\n"), before.count("\n") + 1)
            self.assertIn(') \\\n  X("scaffoldtest", "Scaffold test", drawScaffoldtest)\n', after)
            self.assertIn("void drawScaffoldtest(", (firmware / "layout_scaffoldtest.cpp").read_text())
            for bad in ("scaffoldtest", "classic", "Bad", "a-b", ""):
                with self.assertRaises(ValueError):
                    new_layout.add(Path(tmp), bad, "Name")


if __name__ == "__main__":
    unittest.main()
