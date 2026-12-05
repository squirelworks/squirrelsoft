"""Smoke-test MSI generation on Windows with CPython 3.12 and msilib."""

from pathlib import Path, PureWindowsPath
import subprocess
import sys
from tempfile import TemporaryDirectory
import unittest

try:
    import msilib
except ImportError:
    msilib = None


@unittest.skipUnless(sys.platform == "win32" and msilib, "requires Windows msilib")
class MakeMsiTest(unittest.TestCase):
    def test_preserves_staged_subdirectories(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            stage = root / "stage"
            paths = ("demo.exe", "data/StationCode.csv", "data/nested/shared.txt", "extras/shared.txt")
            for name in paths:
                file = stage / name
                file.parent.mkdir(parents=True, exist_ok=True)
                file.write_text(name, encoding="utf-8")
            package = root / "test.msi"
            subprocess.run(
                [sys.executable, str(Path(__file__).with_name("make_msi.py")),
                 str(stage), "Squirrel Test", "1.2.3", str(package)],
                check=True,
            )
            db = msilib.OpenDatabase(str(package), msilib.MSIDBOPEN_READONLY)
            try:
                self.check_tables(db, paths)
            finally:
                # Release the Windows database handle before removing the fixture.
                del db

    def check_tables(self, db, paths):
        def rows(table, columns):
            view = db.OpenView(f"SELECT {', '.join(columns)} FROM {table}")
            try:
                view.Execute(None)
                while record := view.Fetch():
                    yield tuple(record.GetString(i + 1) for i in range(len(columns)))
            finally:
                view.Close()

        dirs = {key: (parent, name.split("|")[-1]) for key, parent, name
                in rows("Directory", ("Directory", "Directory_Parent", "DefaultDir"))}
        components = {key: (directory, keyfile) for key, directory, keyfile
                      in rows("Component", ("Component", "Directory_", "KeyPath"))}

        def relative(directory):
            if directory == "INSTALLDIR":
                return PureWindowsPath()
            parent, name = dirs[directory]
            return relative(parent) / name

        files = []
        for key, component, name in rows("File", ("File", "Component_", "FileName")):
            directory, keyfile = components[component]
            self.assertEqual(key, keyfile)
            files.append(relative(directory) / name.split("|")[-1])
        self.assertCountEqual(files, map(PureWindowsPath, paths))
        self.assertEqual(list(rows("Media", ("Cabinet", "LastSequence"))), [("#data", "4")])


if __name__ == "__main__":
    unittest.main()
