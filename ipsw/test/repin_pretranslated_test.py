"""//ipsw:repin_pretranslated on a copy of the real pins."""

import ast
import hashlib
import os
import shutil
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from ipsw import repin_pretranslated

KIND = '24B119'


def pins(text: str) -> dict:
    """Return IPSWS of a pins.bzl."""
    return ast.literal_eval(text.partition('IPSWS = ')[2])


class RepinTest(unittest.TestCase):
    """A workspace holding pins.bzl and the pinned files, and a translation beside it."""

    def setUp(self) -> None:
        """Copy the real pins."""
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.workspace = Path(temporary.name) / 'workspace'
        self.out = Path(temporary.name) / 'out'
        self.pinned = self.workspace / 'ipsw/pretranslated' / KIND
        self.pinned.mkdir(parents=True)
        self.out.mkdir()
        self.pins = self.workspace / 'ipsw/pins.bzl'
        shutil.copyfile('ipsw/pins.bzl', self.pins)
        self.names = sorted(pins(self.pins.read_text())[KIND]['derived']['pretranslated'])
        for name in self.names:
            (self.pinned / name).write_bytes(name.encode())
            (self.out / name).write_bytes(name.encode())

    def run_tool(self) -> None:
        """Run the tool on every translated file."""
        with mock.patch.dict(os.environ, {'BUILD_WORKSPACE_DIRECTORY': str(self.workspace)}):
            repin_pretranslated.main(['--kind', KIND, *(str(self.out / name) for name in self.names)])

    def test_only_the_changed_files_are_pinned_again(self) -> None:
        """Every other pin of every kind stays."""
        before = pins(self.pins.read_text())
        data = b'new trust module'
        (self.out / 'system_cryptex.trustcache').write_bytes(data)
        self.run_tool()
        before[KIND]['derived']['pretranslated']['system_cryptex.trustcache'] = hashlib.sha256(data).hexdigest()
        self.assertEqual(pins(self.pins.read_text()), before)
        self.assertEqual((self.pinned / 'system_cryptex.trustcache').read_bytes(), data)

    def test_the_same_translation_changes_nothing(self) -> None:
        """No file is written."""
        before = self.pins.read_text()
        self.run_tool()
        self.assertEqual(self.pins.read_text(), before)

    def test_a_new_os_translation_is_refused_before_anything_is_written(self) -> None:
        """Its update list would name the old files."""
        before = self.pins.read_text()
        (self.out / 'os.trustcache').write_bytes(b'new')
        (self.out / 'system_cryptex.trustcache').write_bytes(b'new')
        with self.assertRaises(SystemExit):
            self.run_tool()
        self.assertEqual(self.pins.read_text(), before)
        self.assertEqual((self.pinned / 'system_cryptex.trustcache').read_bytes(), b'system_cryptex.trustcache')


if __name__ == '__main__':
    unittest.main()
