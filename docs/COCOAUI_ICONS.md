# Process: cocoaui icons as SVG sources, PDFs generated

## Goal

The first 17 vector icons in `plugins/cocoaui/images/*.pdf` become reproducible from simple SVG sources:

1. An AI model draws each icon as SVG from a written description only (it never sees the existing icons).
2. The SVG files live in `osx/icons/svg/`, one per icon, with the original base name and the original dimensions.
3. `osx/icons/icons2pdf.sh` converts them to PDF in `osx/icons/pdf/`.
4. The result is reviewed against the originals and, when accepted, the PDFs replace the ones in `plugins/cocoaui/images/`.

## Files

| File | Purpose |
|---|---|
| `docs/COCOAUI_ICONS.md` | this document: inventory and process |
| `docs/COCOAUI_ICONS_PROMPT.md` | the prompt for the generating model, with a description of every icon |
| `osx/icons/icons2pdf.sh` | SVG to PDF converter (needs `rsvg-convert`: `brew install librsvg`) |
| `osx/icons/check_icons.py` | checks SVGs against the rules, and PDFs with ApeKitten's reader |
| `osx/icons/review_page.py` | makes an HTML page for comparing drafts |
| `osx/icons/svg/` | generated SVG sources (step 2) |
| `osx/icons/pdf/` | generated PDFs (step 3); not kept in git, recreate with the script |

## Inventory: all PDF icons

The first 17, found with `find . -name '*.pdf'` outside `osx/deps` and `external`: exactly 17 icons, all in
`plugins/cocoaui/images/` and all registered in `osx/deadbeef.xcodeproj` (Resources); GTK builds install all of them
(`plugins/cocoaui/meson.build`). The other PDFs in the tree (`plugins/fdk/documentation/*.pdf`, `osx/deps/**`) are
documentation, not icons.

Size is the PDF MediaBox in points; the SVG must use the same `width`, `height` and `viewBox="0 0 W H"`. All icons are
template images (monochrome shapes tinted by AppKit), so the SVGs are black on transparent.

The sizes differ from icon to icon, so each icon is listed with its own size, taken from its own MediaBox (every PDF
has exactly one page). "Shown at" is the size the code sets when it draws the image, where there is one.

| # | SVG file / original PDF | Size (W x H, pt) | What it shows | Used in `plugins/cocoaui` | Shown at |
|---|---|---|---|---|---|
| 1 | `btnBrowseTemplate` | 16 x 16 (first: 12 x 10) | solid rounded folder, a gap between back and front; drawn anew like the icons below | `Utility/BrowseButton.m`, `ConverterWindowController.m` | image size |
| 2 | `btnDuplicateTemplate` | 16 x 16 (first: 26 x 26) | two overlapping rounded squares, the front one solid; drawn anew with the icons below | `Scriptable/ScriptableNodeEditorViewController.m` | segmented control |
| 3 | `btnKeyboardTemplate` | 24.9414 x 15.4395 | keyboard: rounded outline, 3 rows of keys, space bar | `Preferences/PreferencesWindowController.m` | 22 x 22 toolbar |
| 4 | `btnnextTemplate` | 74.47022 x 74.65225 | next track: two triangles and a bar | `MainWindowController.m` | transport button |
| 5 | `btnpauseTemplate` | 74.47022 x 74.65225 | two vertical bars | `MainWindowController.m`, `Playlist/PlaylistViewController.m`, `DesignMode/Widgets/PlaylistBrowser/PlaylistBrowserViewController.m` | transport button, playlist column |
| 6 | `btnplayTemplate` | 74.47022 x 74.65225 | right-pointing triangle | same three files as pause | transport button, playlist column |
| 7 | `btnprevTemplate` | 74.47022 x 74.65225 | previous track: bar and two triangles | `MainWindowController.m` | transport button |
| 8 | `btnstopTemplate` | 74.47022 x 74.65225 | solid square | `MainWindowController.m` | transport button |
| 9 | `bufferingTemplate` | 74.47022 x 74.65225 | three squares in a row (ellipsis) | `Playlist/PlaylistViewController.m` | playlist column |
| 10 | `iconAppearanceTemplate` | 72 x 72.6 | user bust in a circle with a magnifier | installed by GTK builds; no literal reference in the sources | not used at present |
| 11 | `iconDSPTemplate` | 72 x 72 | sound wave bars in a ring | `Preferences/PreferencesWindowController.m` | 22 x 22 toolbar |
| 12 | `iconGUISettingsTemplate` | 72 x 72 | window with three dots and a gear | `Preferences/PreferencesWindowController.m` | 22 x 22 toolbar |
| 13 | `iconLibraryTemplate` | 72 x 72 | library building with columns | `Preferences/PreferencesWindowController.m` | 22 x 22 toolbar |
| 14 | `iconNetworkTemplate` | 72 x 72 | globe inside a gear | `Preferences/PreferencesWindowController.m` | 22 x 22 toolbar |
| 15 | `iconPlaybackTemplate` | 72 x 72.00001 | play triangle in a ring | `Preferences/PreferencesWindowController.m` | 22 x 22 toolbar |
| 16 | `iconPluginsTemplate` | 71.99999 x 71.99999 | jigsaw puzzle piece | `Preferences/PreferencesWindowController.m` | 22 x 22 toolbar |
| 17 | `iconSoundTemplate` | 50.05757 x 50.2219 | loudspeaker with three waves | `Preferences/PreferencesWindowController.m` | 17 x 22 toolbar |

Added later, by "Adding new icons":

| SVG file / PDF | Size (pt) | What it shows | Used in |
|---|---|---|---|
| `btnAddTemplate` | 16 x 16 | plus | tab strip, settings, hotkeys, DSP and encoder editor |
| `btnRemoveTemplate` | 16 x 16 | minus | the same, except the tab strip |
| `btnConfigureTemplate` | 16 x 16 | solid gear | DSP and encoder editor |
| `btnPresetsTemplate` | 16 x 16 | list | `Scriptable/ScriptableSelectViewController.m` |
| `btnCancelTemplate` | 16 x 16 | cross in a circle | progress panel of the Converter |
| `btnCollapseTemplate` | 16 x 16 | two solid triangles pressing on a line | media library: the button beside the search field; GTKUI has it as `pixmaps/btnCollapseTemplate.png`, made with `rsvg-convert -w 16 -h 16` |
| `iconWarning` | 16 x 16 | yellow warning triangle, in colour | conflicts of shortcuts in the hotkeys |
| `dragTracksTemplate` | 32 x 32 | card with a music note, another behind it | tracks dragged from a playlist |
| `crSidebarTemplate` | 16 x 16 | window with a list at the left | Linux and Windows only, drawn by ApeKitten: the sidebar button |
| `crSearchTemplate` | 12.5 x 12.5 | magnifying glass | the same: search fields (not with GTK4), search in the Help menu |
| `crClearTemplate` | 13 x 13 | cross cut out of a disc | the same: clears these fields |
| `crEyedropperTemplate` | 16 x 16 | pipette | the same: the color panel |
| `crFolder` | 28 x 28 | folder in shades of grey, ApeKitten gives them the accent colour | the same: folders in the media library |

Those for ApeKitten aren't in the Xcode project, since macOS has its own.

ApeKitten has no system images: an icon without a PDF is shown as a face with crosses for eyes.

Notes on the originals:
- `btnKeyboardTemplate` is drawn in dark gray (about 85 percent black) in the original; the SVG is pure black as required
  for all icons (it is a template image, so the tint is applied by the application).
- The playback/transport PDFs share one oddly sized canvas (74.47022 x 74.65225) with the glyph centred in it; keep the
  canvas, since the code lays the image out by its size.
- The usage column is from grepping the literal names in `plugins/cocoaui`; the on-screen sizes are from
  `toolbarIcon(...)` calls in `PreferencesWindowController.m`. Each SVG keeps its icon's own size from the table, never a
  common size: `iconSoundTemplate` in particular is not square.

## What the PDF reader of ApeKitten supports (limits the SVG features)

On Linux the PDFs are drawn by `external/ApeKitten/ApeKitten/PDF/` (`pdficon.c`, `pdficon_content.c`, replay in
`pdficon_cg.m`), a small subset reader, not a general renderer. I checked it by converting test SVGs with the script's
`rsvg-convert` options and parsing them with `pdficon_parse` (all with 0 ignored constructs unless noted):

| SVG feature | Result in the PDF reader |
|---|---|
| fills, `evenodd`, curves, arcs, rect/circle/ellipse/rounded rect | supported |
| strokes: width, round/square caps, round/bevel joins, miter limit, dashes | supported (dash array up to 8 entries) |
| fill and stroke on one shape, `fill-opacity` | supported (alpha is kept) |
| `transform` (rotate, scale, translate), `<use>`/`<defs>`/`<g>` | supported (the matrix is applied to the points) |
| non-uniform scale of a stroked shape | approximated (stroke width is the mean scale) |
| `<clipPath>` (also nested) | supported |
| element `opacity` (group alpha) | alpha is lost: avoid |
| `<mask>` | ignored, drawn wrongly: avoid |
| gradients, patterns, filters | ignored, nothing drawn: avoid |
| `<text>` | no geometry (no font reader): convert to paths |
| `<image>` | ignored |
| PDF 1.5+ object streams / xref streams (default `rsvg-convert -f pdf`) | the file is rejected ("no page"): the script must use `pdf1.4` |

So the prompt allows strokes, transforms, clip paths, `<use>`, dashes and all basic shapes, and forbids only what is in
the "avoid" rows. The acceptance test for a converted PDF is: `pdficon_parse` succeeds, `ignored_text`,
`ignored_operators` and `ignored_resources` are all 0 and, for a template, `is_monochrome_black` is 1.
`osx/icons/check_icons.py NAME...` does this.

## Process of the first 17 icons

How the existing PDFs were redrawn from SVG. For new icons, or to replace a drawing, see "Adding new icons".

1. **Generate.** Run an AI model with the prompt in `docs/COCOAUI_ICONS_PROMPT.md` (everything below its `---` line).
   Do not attach the original icons or PDFs: the model works from the descriptions only. Save its output as
   `osx/icons/svg/<name>.svg`, one file per icon.
2. **Check the rules** for every SVG (also automatable with `grep`/`xmllint`):
   - the file name equals the original base name;
   - `width`, `height` and `viewBox` equal the sizes in the table;
   - only black, no background, none of the "avoid" features of the table above (`opacity`, `<mask>`, gradients,
     `<text>`, `<image>`, `<style>`);
   - the file is small (a few hundred bytes to about 2 KB).
3. **Convert.** `osx/icons/icons2pdf.sh` (all icons) or `osx/icons/icons2pdf.sh btnplayTemplate` (some). The script
   uses 72 dpi so that one SVG user unit is one PDF point; the resulting MediaBox matches the original size. Check with
   `sips -g pixelWidth -g pixelHeight osx/icons/pdf/<name>.pdf`.
4. **Review.** Render the new PDFs next to the originals (for example `sips -s format png`) at a large size and at 16 to
   24 pt, compare shape, proportions, stroke weight and centring. Re-run step 1 for the icons that are off, adding a
   correction to that icon's description in the prompt (never a picture).
5. **Adopt.** When accepted, copy the PDFs from `osx/icons/pdf/` over `plugins/cocoaui/images/`, build, and check the
   preferences toolbar, the transport buttons and the playlist play-state column in the running app. This step changes
   shipped resources, so it needs the maintainer's go-ahead and is not part of generating the SVGs.

## Adding new icons

For a new icon, one which replaces an icon of the system or a drawing in code, or a new drawing of an existing one. First
used in December 2026 for the icons "Added later".

Drafts, prompts and review pages stay outside of this repository, in `../deadbeef-attachments/designs/icons/`. They are
kept, also the rejected ones: a later round often starts from one of them.

### 1. Find out what is needed

- Search the code for every place where the icon is shown, and note the size, the background, whether a row can be
  selected there, and which icons are next to it.
- Decide for each platform where the image comes from:

| Case | macOS | Linux and Windows | Name |
|---|---|---|---|
| Our icon everywhere | our PDF | our PDF | `btn...Template`, `icon...Template` |
| macOS keeps its own icon, or AppKit draws it | the system's | our PDF, used by ApeKitten | `cr...Template` |

- A name of the system (such as `NSAddTemplate`) works for ApeKitten, but macOS ignores such a file. So use names of our
  own.
- A name which ends in "Template" is tinted: dark mode, selection. An icon with its own colours has a name without it.
- No SF Symbols, Apple fonts or copies of them, not even as a starting point: their licence doesn't allow it on other
  systems.
- ApeKitten has no system images. An icon without a PDF appears as a face with crosses for eyes, so that it's noticed.

### 2. Describe

Agree with the maintainer on a text for each icon: what it shows, canvas and glyph size, line weight, sharp or rounded,
margin, name. The style of the set: canvas 16 x 16, lines 1.5, rounded, margin 1.5.

- The page size of the PDF is the size of the icon in points.
- If it is drawn in several sizes, one PDF is enough: let the glyph fill the canvas, without a margin.
- To get the size of an icon of macOS right, measure it in a screenshot. Only the size, not the shape.

### 3. Draw and review, in rounds

1. Write `prompt-N.md`: the texts, the place where the icon is shown, and "the hard rules of
   `docs/COCOAUI_ICONS_PROMPT.md` apply". Ask for about five variants which differ clearly in idea or construction, each
   good enough to ship.
2. A fresh agent draws them into `drafts-N/`, from the text alone. It must not see the present icons, those of any system,
   or pictures of them. The same agent can go on in later rounds.
3. Check: `osx/icons/check_icons.py ../deadbeef-attachments/designs/icons/drafts-N/*.svg`
4. Make the page, with the present icon and its neighbours for comparison, and show it to the maintainer:

   ```sh
   D=../deadbeef-attachments/designs/icons
   osx/icons/review_page.py $D/review-N.html "Browse button" $D/drafts-N/*.svg \
       "osx/icons/svg/btnAddTemplate.svg=plus, for comparison"
   ```

5. The maintainer picks one, or asks for the next round: other ideas, or one variant as the baseline with a single
   change ("the cut a little higher"). Small changes need only two or three variants, with the baseline beside them. Correct
   the text, never by a picture. Each round has its own number; nothing is overwritten.

Look at the real size first. What is good when enlarged can be a blot at 16 points: put straight edges on whole or half
points, and leave gaps of at least 1.

### 4. Make the PDF

1. Save the approved SVG as `osx/icons/svg/NAME.svg`, and its final text in `docs/COCOAUI_ICONS_PROMPT.md`, "Icons added
   later".
2. `osx/icons/icons2pdf.sh NAME...`, then `osx/icons/check_icons.py NAME...`. Give the names: without them all PDFs are
   made again, and each run gives different bytes for the same picture.
3. Copy the PDF from `osx/icons/pdf/` to `plugins/cocoaui/images/`. Meson installs every PDF there, but notices a new file
   only after `meson setup --reconfigure BUILD`.
4. If macOS shows it too, add it to `osx/deadbeef.xcodeproj` (four entries, as for `btnAddTemplate.pdf`). Not the `cr...`
   icons.
5. Add it to the inventory above.

If only the case of a name changes, rename through another name (`git mv a tmp`, `git mv tmp A`): the disks of Macs ignore
the case. Check with `git ls-files`.

### 5. Use it

In CocoaUI: `[NSImage imageNamed:@"NAME"]`. AppKit tints a template only in controls. Where the image is drawn or dragged
by itself, use `-imageTintedWithColor:appearance:` (`Utility/NSImage+Additions.h`), or it is black in dark mode.

In ApeKitten, for what it draws itself (its repository has no names or plans of this project in texts and commits):

1. Add the name as `CR_ICON_...` in `AppKit/backend/_crb_image.h`.
2. Draw it with `_CRDrawIcon`, which makes it sharp at every scale, or use `+imageNamed:` for a control.
3. Copy the PDF to `tests/data/icons/`, add it to the table in its `docs/ARCHITECTURE.md`, "Icons of the program", and write
   a test which fails without the change.

An icon in shades of grey can get the accent colour at run time, as `crFolder` does (`_CRBuiltinImages.m`): `#808080`
becomes the accent colour, lighter greys are mixed with white, darker ones with black. It is drawn again when the theme
changes.

### 6. Test

- macOS: a build with Xcode, since only that shows warnings and missing resources. Linux: GTK3 and GTK4. Windows: a real
  one, not Wine.
- Each place from step 1, in light and dark, and in a selected row if there can be one.
- GTK4 draws the icons in search fields itself.
- ApeKitten's tests, compared with a run of the unchanged version in the same setup, since some tests fail there anyway.
- Send the maintainer screenshots.

### 7. Finish

Commit after the maintainer's go-ahead: ApeKitten first, then here the icons, the code and the submodule. ApeKitten is also
pushed first, or `master` points to a commit which nobody has.

## Status

Of the first 17 icons:

- [x] Inventory of the PDF icons
- [x] Prompt written (`COCOAUI_ICONS_PROMPT.md`)
- [x] `icons2pdf.sh` written and tested with a sample SVG (12 x 10 SVG gives a 12 x 10 pt PDF)
- [x] SVG icons generated (all 17, second round with the style-system prompt)
- [x] Icons reviewed against the originals (visual comparison; see the notes in the conversation)
- [x] PDFs copied over `plugins/cocoaui/images` (the originals are in git history)
- [x] Built and checked in the running app (toolbar, transport buttons, playlist column)
