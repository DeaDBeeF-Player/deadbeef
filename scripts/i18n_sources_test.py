#!/usr/bin/env python3
"""The tests of i18n_sources.py, run by "meson test"."""

import os
import sys
import tempfile
import unittest

sys.dont_write_bytecode = True  # no __pycache__ in the source folder
import i18n_sources


class MissingSubmodulesTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = folder.name
        self.write('.gitmodules', '[submodule "external/output"]\n\tpath = external/output\n\turl = output.git\n'
                                  '[submodule "external/library"]\n\tpath = external/library\n\turl = library.git\n')
        self.write('translation/plugins.c', '// external/output/output.c\n// xgettext:no-c-format\n_("Text");\n'
                                            '// plugins/deleted/deleted.c\n// xgettext:no-c-format\n_("Other");\n')

    def write(self, path, text):
        path = os.path.join(self.root, path)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, 'w', encoding='utf-8') as f:
            f.write(text)

    def test_submodule_with_texts_is_empty(self):
        os.makedirs(os.path.join(self.root, 'external/output'))
        self.assertEqual(i18n_sources.missing_submodules(self.root), ['external/output'])

    def test_submodule_with_texts_has_no_folder(self):
        self.assertEqual(i18n_sources.missing_submodules(self.root), ['external/output'])

    def test_only_submodule_without_texts_is_missing(self):
        self.write('external/output/output.c', '')
        self.assertEqual(i18n_sources.missing_submodules(self.root), [])


if __name__ == '__main__':
    unittest.main()
