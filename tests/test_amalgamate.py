#!/usr/bin/env python3

import importlib.util
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


PROJECT_ROOT = Path(__file__).resolve().parents[1]
SCRIPT_PATH = PROJECT_ROOT / "amalgamate.py"

SPEC = importlib.util.spec_from_file_location("amalgamate", SCRIPT_PATH)
assert SPEC is not None and SPEC.loader is not None
AMALGAMATE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(AMALGAMATE)


class AmalgamateTests(unittest.TestCase):
    def test_canonical_path_resolves_relative_components(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            nested = root / "a" / "b"
            nested.mkdir(parents=True)
            expected = str((root / "a" / "header.h").resolve())
            self.assertEqual(
                AMALGAMATE.canonical_path(str(nested / ".." / "header.h")),
                expected,
            )

    def test_recursive_expansion_deduplication_and_system_includes(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "detail").mkdir()
            (root / "detail" / "value.h").write_text(
                "#pragma once\ninline int value = 7;\n",
                encoding="utf-8",
            )
            (root / "wrapper.h").write_text(
                '#pragma once\n#include "detail/value.h"\n#include <vector>\n',
                encoding="utf-8",
            )
            source = root / "main.cpp"
            source.write_text(
                '#include "wrapper.h"\n#include "detail/value.h"\nint main() {}\n',
                encoding="utf-8",
            )

            output = AMALGAMATE.squash(str(source), set())
            self.assertEqual(output.count("inline int value = 7;"), 1)
            self.assertIn("#include <vector>", output)
            self.assertNotIn("#pragma once", output)
            self.assertNotIn('#include "', output)

    def test_include_cycle_terminates(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "a.h").write_text(
                '#include "b.h"\ninline int a = 1;\n', encoding="utf-8"
            )
            (root / "b.h").write_text(
                '#include "a.h"\ninline int b = 2;\n', encoding="utf-8"
            )
            source = root / "main.cpp"
            source.write_text('#include "a.h"\n', encoding="utf-8")

            output = AMALGAMATE.squash(str(source), set())
            self.assertEqual(output.count("inline int a = 1;"), 1)
            self.assertEqual(output.count("inline int b = 2;"), 1)

    def test_expansion_preserves_line_boundary(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "header.h").write_text("inline int x = 1;", encoding="utf-8")
            source = root / "main.cpp"
            source.write_text(
                '#include "header.h"\ninline int y = 2;\n', encoding="utf-8"
            )

            output = AMALGAMATE.squash(str(source), set())
            self.assertIn("inline int x = 1;\ninline int y = 2;", output)

    def test_missing_include_raises(self):
        with tempfile.TemporaryDirectory() as temporary:
            source = Path(temporary) / "main.cpp"
            source.write_text('#include "missing.h"\n', encoding="utf-8")
            with self.assertRaises(FileNotFoundError):
                AMALGAMATE.squash(str(source), set())

    def test_cli_rejects_identical_input_and_output(self):
        result = subprocess.run(
            [
                sys.executable,
                str(SCRIPT_PATH),
                "--input-file",
                "main.cpp",
                "--output-file",
                "main.cpp",
            ],
            cwd=PROJECT_ROOT,
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertNotEqual(result.returncode, 0)

    def test_checked_in_amalgamation_is_current(self):
        with tempfile.TemporaryDirectory() as temporary:
            generated = Path(temporary) / "cbmain.cpp"
            result = subprocess.run(
                [
                    sys.executable,
                    str(SCRIPT_PATH),
                    "--input-file",
                    "main.cpp",
                    "--output-file",
                    str(generated),
                ],
                cwd=PROJECT_ROOT,
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(
                generated.read_text(encoding="utf-8"),
                (PROJECT_ROOT / "cbmain.cpp").read_text(encoding="utf-8"),
            )


if __name__ == "__main__":
    unittest.main(verbosity=2)
