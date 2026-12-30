#!/usr/bin/env python3
"""Makes an HTML page on which icons can be compared, in light and dark: enlarged, at their real size, at double size and
in a toolbar button. The page is one file without links, so it can be sent or opened anywhere.

    osx/icons/review_page.py OUT.html "Title" SVG[=caption]...

    osx/icons/review_page.py review.html "Browse button" drafts/btnBrowse-*.svg \\
        "osx/icons/svg/btnAddTemplate.svg=plus, for comparison"

The caption is the file name when there is none. Icons larger than 32 points are shown at a height of 22, as in the toolbar of
the settings. Black is shown in the colour of the text, as for a template.
"""
import html
import os
import re
import sys

CSS = '''
:root{color-scheme:light dark;--bg:light-dark(#dfe3e1,#202423);--ink:light-dark(#151918,#e9eeec)}
*{box-sizing:border-box}body{margin:0;padding:32px;background:var(--bg);color:var(--ink);font:16px/1.45 system-ui,sans-serif}
h1{margin:0 0 4px;font-size:28px}h2{margin:8px 0 0;font-size:16px;overflow-wrap:anywhere}p{margin:0 0 20px}
ul{list-style:none;margin:0;padding:0;display:grid;grid-template-columns:repeat(auto-fill,minmax(280px,1fr));gap:24px 16px}
svg{display:block;flex:none}.L{background:#fff;color:#1b1b1b}.D{background:#262626;color:#ececec}
.big,.bar{display:grid;grid-template-columns:1fr 1fr}.big div{height:150px;display:grid;place-items:center}
.row{display:flex;gap:6px;margin:6px 0}.row div{padding:6px;display:grid;place-items:center}
.bar div{display:flex;align-items:center;gap:10px;height:40px;padding:0 10px;font-size:13px}
.bar b{min-width:30px;height:26px;padding:0 4px;border:1px solid #8886;border-radius:5px;display:grid;place-items:center}
'''


def load(path, number):
    """The SVG as part of a page, and its size"""
    with open(path, encoding='utf-8') as f:
        svg = re.sub(r'<\?xml.*?\?>|<!--.*?-->', '', f.read(), flags=re.S).strip()
    root = re.match(r'<svg\b[^>]*>', svg).group(0)
    width, height = (float(re.search(rf'\b{n}="([\d.]+)"', root).group(1)) for n in ('width', 'height'))
    body = svg[len(root):]
    root = re.sub(r'\s(?:width|height)="[^"]*"', '', root)
    if not re.search(r'\sfill="', root):
        root = root[:-1] + ' fill="#000">'   # the default, so that it is replaced below
    svg = re.sub(r'(fill|stroke)="(?:#000|#000000|black)"', r'\1="currentColor"', root + body)
    # ids are shared by the whole page
    svg = re.sub(r'\bid="([^"]+)"', rf'id="i{number}-\1"', svg)
    svg = re.sub(r'(href="|url\()#', rf'\1#i{number}-', svg)
    return svg, width, height


def main():
    if len(sys.argv) < 4:
        print(__doc__.strip())
        return 2
    out, title, *icons = sys.argv[1:]
    items = ''
    for number, icon in enumerate(icons):
        path, _, caption = icon.partition('=')
        svg, width, height = load(path, number)

        real = 1 if max(width, height) <= 32 else 22 / height   # as in the toolbar of the settings

        def at(scale):
            return svg.replace('<svg', f'<svg style="width:{width * scale:g}px;height:{height * scale:g}px"', 1)

        def both(inner):
            return f'<div class="L">{inner}</div><div class="D">{inner}</div>'

        caption = html.escape(caption or os.path.splitext(os.path.basename(path))[0])
        items += (f'<li><div class="big">{both(at(112 / max(width, height)))}</div>'
                  f'<div class="row">{both(at(real))}{both(at(2 * real))}</div>'
                  f'<div class="bar">{both(f"<b>{at(real)}</b>Label")}</div>'
                  f'<h2>{caption}</h2>{width:g} x {height:g}{"" if real == 1 else ", shown at 22"}</li>\n')
    title = html.escape(title)
    with open(out, 'w', encoding='utf-8') as f:
        f.write(f'<!DOCTYPE html><html lang="en"><head><meta charset="utf-8"><title>{title}</title>'
                f'<meta name="viewport" content="width=device-width,initial-scale=1"><style>{CSS}</style></head>'
                f'<body><h1>{title}</h1><p>Enlarged, then at real and double size, and in a button at real size.</p>'
                f'<ul>\n{items}</ul></body></html>\n')
    print(out)
    return 0


if __name__ == '__main__':
    sys.exit(main())
