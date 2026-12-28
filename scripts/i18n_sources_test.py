#!/usr/bin/env python3
"""The tests of i18n_sources.py, run by "meson test"."""

import os
import subprocess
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


def has_perl_modules():
    try:
        return subprocess.run(['perl', '-MFile::Find::Rule', '-MHTML::Entities', '-e', '1'],
                              stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode == 0
    except OSError:
        return False


@unittest.skipUnless(has_perl_modules(), 'needs perl with File::Find::Rule and HTML::Entities')
class PluginTextsTests(unittest.TestCase):
    def test_settings_after_pointer_to_action(self):
        with tempfile.TemporaryDirectory() as root:
            with open(os.path.join(root, 'plugin.c'), 'w', encoding='utf-8') as f:
                f.write('static DB_plugin_action_t action = { .title = "Menu/Action",\n'
                        '                                     .name = "action",\n'
                        '};\n'
                        'static DB_plugin_action_t *\n'
                        'get_actions (DB_playItem_t *it) {\n'
                        '    DB_plugin_action_t *other = other_get_actions ();\n'
                        '    return other;\n'
                        '}\n'
                        'static const char settings_dlg[] =\n'
                        '    "property \\"Setting\\" checkbox plugin.setting 0;\\n";\n'
                        'static DB_misc_t plugin = {\n'
                        '    .plugin.configdialog = settings_dlg,\n'
                        '};\n')
            subprocess.run(['perl', os.path.join(i18n_sources.ROOT, 'tools/localize/localize.pl'), '--c-source',
                            '--output', 'texts.c'], cwd=root, stdout=subprocess.DEVNULL, check=True)
            with open(os.path.join(root, 'texts.c'), encoding='utf-8') as f:
                texts = [line.strip() for line in f if line.startswith('_(')]
        self.assertEqual(texts, ['_("Menu");', '_("Action");', '_("Setting");'])


if __name__ == '__main__':
    unittest.main()
