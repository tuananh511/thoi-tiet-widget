"""CHANGELOG quyết định release nào được tạo, nên đọc sai là phát hành sai."""

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from build import version  # noqa: E402
from release_info import read  # noqa: E402

LOG = "# Nhật ký\n\n## 1.2.0 - {}\n\nMới nhất.\n\n### Sửa lỗi\n\n- Một lỗi.\n\n## 1.1.0 - 2026-01-02\n\nCũ.\n"


class Changelog(unittest.TestCase):
    def test_trial_and_final(self):
        self.assertEqual(read("1.2.0", LOG.format("bản thử")), (False, "Mới nhất.\n\n### Sửa lỗi\n\n- Một lỗi."))
        self.assertTrue(read("1.2.0", LOG.format("2027-01-05"))[0])
        self.assertEqual(read("1.1.0", LOG.format("bản thử")), (True, "Cũ."))

    def test_unclear_changelog_stops_the_release(self):
        for ver, state in (("1.3.0", "bản thử"), ("1.2.0", "chưa phát hành"), ("1.2.0", "2027-13-05"), ("1.2", "bản thử")):
            with self.subTest(ver=ver, state=state), self.assertRaises(ValueError):
                read(ver, LOG.format(state))

    def test_this_repo_is_ready(self):
        read(version(), (ROOT / "CHANGELOG.md").read_text(encoding="utf-8"))


if __name__ == "__main__":
    unittest.main()
