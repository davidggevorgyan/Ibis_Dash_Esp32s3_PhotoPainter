import re
import shutil
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import new_layout  # noqa: E402


class LayoutsTest(unittest.TestCase):
    def test_every_layout_has_a_thumbnail(self):
        logic = (ROOT / "firmware/layout_logic.h").read_text()
        previews = (ROOT / "firmware/layout_previews.h").read_text()
        for ident in re.findall(r'^\s+X\("([^"]+)",', logic, re.M):
            self.assertIn(f'"/preview/{ident}.png"', previews, "run tools/preview.sh")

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
