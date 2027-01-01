#!/usr/bin/env python3
"""The desktop has to recognize the SVG files of the application icon, run by "meson test"."""

import os
import unittest

ICONS = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'icons')


class AppIconTests(unittest.TestCase):
    def test_svg_rootElementIsInTheFirst256Bytes(self):
        # The MIME database finds "<svg" only there. Otherwise the file is XML to it, and GTK shows a broken image.
        for name in ('scalable/deadbeef.svg', 'deadbeef-small.svg'):
            with self.subTest(name), open(os.path.join(ICONS, name), 'rb') as f:
                self.assertIn(b'<svg', f.read(256))


if __name__ == '__main__':
    unittest.main()
