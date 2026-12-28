#!/usr/bin/env python3
"""The tests of symbol_versions.py, run by "meson test"."""

import os
import sys
import tempfile
import unittest

sys.dont_write_bytecode = True  # no __pycache__ in the source folder
import symbol_versions

HEADER = """
Symbol table '.dynsym' contains 9 entries:
   Num:    Value          Size Type    Bind   Vis      Ndx Name
     0: 0000000000000000     0 NOTYPE  LOCAL  DEFAULT  UND
"""

LIBSTDCXX = symbol_versions.parse_symbols(HEADER + """\
     1: 0000000000000000     0 OBJECT  GLOBAL DEFAULT  ABS GLIBCXX_3.4
     2: 00000000000a0000    64 FUNC    WEAK   DEFAULT   13 _ZNSsC1Ev@@GLIBCXX_3.4
     3: 00000000000a0100    64 FUNC    WEAK   DEFAULT   13 stream_default@@GLIBCXX_3.4.26
     4: 00000000000a0200    64 FUNC    WEAK   DEFAULT   13 stream_mode@@GLIBCXX_3.4.21
     5: 00000000000a0300    64 FUNC    GLOBAL DEFAULT   13 twice@GLIBCXX_3.4.11
     6: 00000000000a0400    64 FUNC    GLOBAL DEFAULT   13 twice@@GLIBCXX_3.4.30
     7: 00000000000a0500    64 FUNC    GLOBAL DEFAULT   13 __cxa_new@@CXXABI_1.3.13
     8: 0000000000000000     0 FUNC    GLOBAL DEFAULT  UND memcpy@GLIBC_2.17 (3)
""")

MAXIMUM = {'GLIBC': (2, 17), 'GLIBCXX': (3, 4, 22), 'CXXABI': (1, 3, 10)}


class SymbolVersionsTests(unittest.TestCase):
    def newer(self, lines, with_reference=True):
        reference = symbol_versions.symbol_versions([LIBSTDCXX] if with_reference else [])
        return symbol_versions.newer_symbols(symbol_versions.parse_symbols(HEADER + lines), reference, MAXIMUM)

    def test_symbol_with_a_version(self):
        self.assertEqual(self.newer("""\
     1: 0000000000000000     0 FUNC    GLOBAL DEFAULT  UND old@GLIBC_2.2.5 (2)
     2: 0000000000000000     0 FUNC    GLOBAL DEFAULT  UND same@GLIBC_2.17 (2)
     3: 0000000000000000     0 FUNC    GLOBAL DEFAULT  UND new@GLIBC_2.28 (4)
     4: 0000000000000000     0 FUNC    WEAK   DEFAULT  UND _ZNSt3pmr@GLIBCXX_3.4.28 (5)
"""), [('_ZNSt3pmr', 'GLIBCXX_3.4.28'), ('new', 'GLIBC_2.28')])

    def test_symbol_without_a_version_is_looked_up(self):
        lines = """\
     1: 0000000000000000     0 NOTYPE  GLOBAL DEFAULT  UND stream_default
     2: 0000000000000000     0 NOTYPE  GLOBAL DEFAULT  UND stream_mode
     3: 0000000000000000     0 NOTYPE  GLOBAL DEFAULT  UND __cxa_new
     4: 0000000000000000     0 NOTYPE  GLOBAL DEFAULT  UND gtk_main
"""
        self.assertEqual(self.newer(lines), [('__cxa_new', 'CXXABI_1.3.13'), ('stream_default', 'GLIBCXX_3.4.26')])
        self.assertEqual(self.newer(lines, with_reference=False), [])

    def test_symbol_without_a_version_can_be_weak_or_have_an_older_version_too(self):
        self.assertEqual(self.newer("""\
     1: 0000000000000000     0 NOTYPE  WEAK   DEFAULT  UND stream_default
     2: 0000000000000000     0 NOTYPE  GLOBAL DEFAULT  UND twice
"""), [])

    def test_symbol_which_the_binary_has_itself(self):
        self.assertEqual(self.newer("""\
     1: 0000000000001000    20 FUNC    WEAK   DEFAULT   12 stream_default
     2: 0000000000001100    20 FUNC    GLOBAL DEFAULT   12 mine@@GLIBC_2.40
"""), [])

    def test_symbol_with_more_columns(self):
        self.assertEqual(self.newer("""\
     1: 0000000000000000     0 FUNC    GLOBAL DEFAULT [VARIANT_PCS]  UND new@GLIBC_2.28 (4)
     2: 0000000000000000     0 NOTYPE  GLOBAL DEFAULT [<other>: 88]  UND stream_default
"""), [('new', 'GLIBC_2.28'), ('stream_default', 'GLIBCXX_3.4.26')])

    def test_versions_are_numbers(self):
        self.assertEqual(symbol_versions.parse_version('GLIBCXX_3.4.9'), ('GLIBCXX', (3, 4, 9)))
        self.assertLess(symbol_versions.parse_version('GLIBCXX_3.4.9'), symbol_versions.parse_version('GLIBCXX_3.4.21'))
        for text in (None, '', 'CXXABI_TM_1', 'GLIBC_PRIVATE', 'libasound.so.2'):
            self.assertIsNone(symbol_versions.parse_version(text))

    def test_find_binaries(self):
        with tempfile.TemporaryDirectory() as folder:
            for name in ('player', 'plugin.so', 'libcurl.so.4.7.0', 'plugin.sox', 'notes.so.txt'):
                open(os.path.join(folder, name), 'w').close()
            os.symlink('libcurl.so.4.7.0', os.path.join(folder, 'libcurl.so'))
            player = os.path.join(folder, 'player')
            self.assertEqual(symbol_versions.find_binaries([player, folder]),
                             [os.path.join(folder, name) for name in ('libcurl.so.4.7.0', 'player', 'plugin.so')])


if __name__ == '__main__':
    unittest.main()
