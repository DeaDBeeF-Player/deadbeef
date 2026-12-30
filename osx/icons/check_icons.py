#!/usr/bin/env python3
"""Checks icons against the rules in docs/COCOAUI_ICONS.md: the SVG, and its PDF with the PDF reader of ApeKitten.

    osx/icons/check_icons.py NAME...          icons of osx/icons/svg, and their PDFs in osx/icons/pdf if there are any
    osx/icons/check_icons.py path/to/x.svg    a draft anywhere (only the SVG)

Icons whose names end in "Template" must be black only. Needs a C compiler and zlib for the PDFs. Exit status 1 when
something is wrong.
"""
import os
import re
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET

HERE = os.path.relpath(os.path.dirname(os.path.abspath(__file__)))
READER = os.path.join(HERE, '../../external/ApeKitten/ApeKitten/PDF')
ELEMENTS = {'svg', 'g', 'defs', 'use', 'clipPath', 'path', 'rect', 'circle', 'ellipse', 'line', 'polyline', 'polygon'}
BLACK = {'#000', '#000000', 'black', 'none'}

CHECKER = r'''
#include "pdficon.h"
#include <stdio.h>
int main(int argc, char **argv) {
    static uint8_t data[1 << 20];
    for (int i = 1; i < argc; i++) {
        FILE *f = fopen(argv[i], "rb");
        size_t size = f ? fread(data, 1, sizeof data, f) : 0;
        if (f) fclose(f);
        pdficon_t *icon = NULL;
        int status = pdficon_parse(data, size, &icon);
        if (!icon) printf("%d 0 0 0 0 0 0\n", status ? status : -1);
        else printf("%d %u %u %u %d %g %g\n", status, icon->ignored_text, icon->ignored_operators,
                    icon->ignored_resources, icon->is_monochrome_black, icon->width, icon->height);
    }
    return 0;
}
'''


def check_svg(path):
    """The problems of the file, and its size"""
    template = os.path.splitext(os.path.basename(path))[0].endswith('Template')
    problems = []
    root = ET.parse(path).getroot()
    size = root.get('width', ''), root.get('height', '')
    if not all(re.fullmatch(r'[\d.]+', v) for v in size):
        return ['width and height must be plain numbers'], None
    size = tuple(map(float, size))
    box = [float(v) for v in re.split(r'[ ,]+', root.get('viewBox', '').strip()) if v]
    if box != [0, 0, *size]:
        problems.append('the viewBox is not "0 0 width height"')
    for element in root.iter():
        tag = element.tag.split('}')[-1] if isinstance(element.tag, str) else 'comment'
        if tag not in ELEMENTS:
            problems.append(f'<{tag}> is not allowed')
        for name in ('opacity', 'style', 'class', 'mask', 'filter'):
            if element.get(name) is not None:
                problems.append(f'{name}="..." is not allowed (<{tag}>)')
        for name in ('fill', 'stroke'):
            color = element.get(name)
            if template and color is not None and color.lower() not in BLACK:
                problems.append(f'{name}="{color}": a template is black only')
    return problems, size


def check_pdfs(icons):
    """{path: problems}; icons: {path of the PDF: size of the SVG}"""
    with tempfile.TemporaryDirectory() as folder:
        source, program = os.path.join(folder, 'check.c'), os.path.join(folder, 'check')
        with open(source, 'w') as f:
            f.write(CHECKER)
        parts = [os.path.join(READER, n) for n in sorted(os.listdir(READER)) if n.endswith('.c')]
        subprocess.run([os.environ.get('CC', 'cc'), '-I', READER, source, *parts, '-lz', '-lm', '-o', program], check=True)
        lines = subprocess.run([program, *icons], check=True, capture_output=True, text=True).stdout.splitlines()
    result = {}
    for (path, size), line in zip(icons.items(), lines):
        status, text, operators, resources, black, width, height = map(float, line.split())
        problems = []
        if status:
            problems.append(f'the reader refuses it (status {status:g})')
        else:
            if text or operators or resources:
                problems.append(f'ignored: {text:g} texts, {operators:g} operators, {resources:g} resources')
            if path.endswith('Template.pdf') and not black:
                problems.append('a template is black only')
            if size and (abs(width - size[0]) > 0.01 or abs(height - size[1]) > 0.01):
                problems.append(f'the page is {width:g} x {height:g}')
        result[path] = problems
    return result


def main():
    if len(sys.argv) < 2 or sys.argv[1] in ('-h', '--help'):
        print(__doc__.strip())
        return 2
    found, pdfs = {}, {}
    for name in sys.argv[1:]:
        draft = os.sep in name or os.path.exists(name)
        path = name if draft else os.path.join(HERE, 'svg', re.sub(r'\.svg$', '', name) + '.svg')
        if not os.path.exists(path):
            found[path] = ['there is no such file']
            continue
        found[path], size = check_svg(path)
        pdf = os.path.join(HERE, 'pdf', os.path.basename(path)[:-4] + '.pdf')
        if not draft and os.path.exists(pdf):
            pdfs[pdf] = size
    if pdfs:
        found.update(check_pdfs(pdfs))
    for path, problems in found.items():
        print(f'{os.path.normpath(path)}: {"ok" if not problems else "; ".join(problems)}')
    return 1 if any(found.values()) else 0


if __name__ == '__main__':
    sys.exit(main())
