#!/usr/bin/env python3
"""The tests of scripts/portable_postbuild.sh, run by "meson test"."""

import glob
import os
import subprocess
import tempfile
import unittest

SOURCE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# What the script needs from the install tree of the static build, apart from the pixmaps
INSTALLED = ['bin/deadbeef', 'lib/libcurl.so', 'lib/deadbeef/ddb_out_pw.so', 'lib/deadbeef/ddb_dsp_libretro.so',
             'lib/deadbeef/in_sc68.so', 'lib/deadbeef/data68/Replay/a.bin', 'lib/deadbeef/convpresets/a.txt',
             'lib/deadbeef/ui_layouts/a.ddblayout', 'share/icons/hicolor/32x32/apps/deadbeef.png'] + [
             'share/doc/deadbeef/' + name for name in ('ChangeLog', 'help.txt', 'COPYING.GPLv2', 'COPYING.LGPLv2.1',
                                                       'about.txt', 'translators.txt')]


class PortablePostbuildTests(unittest.TestCase):
    def test_all_pixmaps_are_in_the_portable_build(self):
        pixmaps = sorted(os.path.basename(path) for path in glob.glob(os.path.join(SOURCE, 'pixmaps', '*.png')))
        self.assertTrue(pixmaps)
        with tempfile.TemporaryDirectory() as folder:
            os.mkdir(os.path.join(folder, 'build_data'))
            with open(os.path.join(folder, 'build_data', 'VERSION'), 'w') as file:
                file.write('DDB_VERSION=1.0\n')
            root = os.path.join(folder, 'static/x86_64/deadbeef-1.0/opt/deadbeef')
            for name in INSTALLED + ['share/deadbeef/pixmaps/' + name for name in pixmaps]:
                path = os.path.join(root, name)
                os.makedirs(os.path.dirname(path), exist_ok=True)
                open(path, 'w').close()
            os.chmod(os.path.join(root, 'bin/deadbeef'), 0o755)

            result = subprocess.run(['bash', os.path.join(SOURCE, 'scripts/portable_postbuild.sh'), '--debug'], cwd=folder,
                                    env=dict(os.environ, ARCH='x86_64'), stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
            self.assertEqual(result.returncode, 0, result.stdout.decode())
            self.assertEqual(sorted(os.listdir(os.path.join(folder, 'portable/x86_64/deadbeef-1.0/pixmaps'))), pixmaps)


if __name__ == '__main__':
    unittest.main()
