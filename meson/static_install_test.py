#!/usr/bin/env python3
"""The tests of static_install.py, run by "meson test"."""

import os
import sys
import tempfile
import unittest

sys.dont_write_bytecode = True  # no __pycache__ in the source folder
import static_install

COMMON = ['libBlocksRuntime.so', 'libdispatch.so', 'libcurl.so', 'libcurl.so.4', 'libcurl.so.4.8.0', 'libmbedtls.so',
          'libmbedtls.so.23', 'libmbedx509.so', 'libmbedx509.so.9']
OLD_CRYPTO = ['libmbedcrypto.so', 'libmbedcrypto.so.2', 'libmbedcrypto.so.2.7.19']
NEW_CRYPTO = ['libtfpsacrypto.so', 'libtfpsacrypto.so.2', 'libtfpsacrypto.so.1.1.2']


class StaticInstallTests(unittest.TestCase):
    def find(self, names):
        with tempfile.TemporaryDirectory() as folder:
            for name in names:
                open(os.path.join(folder, name), 'w').close()
            return sorted(os.path.basename(path) for path in static_install.find_libraries(folder))

    def test_libraries_of_mbedtls_4(self):
        found = self.find(COMMON + NEW_CRYPTO + OLD_CRYPTO + ['libasound.so.2', 'libmbedtls.a'])
        self.assertEqual(found, sorted(COMMON + NEW_CRYPTO))

    def test_libraries_of_mbedtls_2(self):
        self.assertEqual(self.find(COMMON + OLD_CRYPTO), sorted(COMMON + OLD_CRYPTO))

    def test_missing_library_is_an_error(self):
        for missing in (COMMON, [name for name in COMMON if 'curl' not in name] + NEW_CRYPTO):
            with self.assertRaises(SystemExit):
                self.find(missing)

    def test_copy_keeps_symlinks(self):
        with tempfile.TemporaryDirectory() as source, tempfile.TemporaryDirectory() as destination:
            for name in COMMON + NEW_CRYPTO:
                if name != 'libcurl.so':
                    open(os.path.join(source, name), 'w').close()
            os.symlink('libcurl.so.4.8.0', os.path.join(source, 'libcurl.so'))
            static_install.copy_libraries(source, destination)
            static_install.copy_libraries(source, destination) # an installation over an older one
            self.assertEqual(os.readlink(os.path.join(destination, 'libcurl.so')), 'libcurl.so.4.8.0')
            self.assertEqual(sorted(os.listdir(destination)), sorted(COMMON + NEW_CRYPTO))


if __name__ == '__main__':
    unittest.main()
