# Prompt: draw the cocoaui icons as SVG

Give everything below the line to the image-generating model. Do not attach any images: the model must work from the
text alone.

---

You are an icon designer who writes SVG by hand. Draw 17 monochrome UI icons for a music player and save each as one SVG
file in `osx/icons/svg/`. Each icon is described only by what it shows: use your own judgement for the shapes, and make
them look like a well-designed, uniform set. Do not try to reproduce any particular existing artwork.

## Hard rules for every file

1. **File name**: exactly the name given for the icon, e.g. `btnplayTemplate.svg`. Keep the capitalization.
2. **Dimensions**: the root element must be `<svg xmlns="http://www.w3.org/2000/svg" width="W" height="H" viewBox="0 0 W H">`
   with `W` and `H` exactly as given for the icon (they are in points; keep the decimals). One user unit is one point.
   Draw inside this coordinate system. The origin is the top-left corner and y grows downward.
3. **Colour**: black only (`#000`, which is also the default fill). No other colour, no gray, no gradients.
   Anti-aliasing is done by the renderer, so never use gray to fake it.
4. **Background**: transparent. Do not draw a background rectangle.
5. **Not supported by the renderer that displays the PDFs** (it is a small PDF subset reader): never use `opacity`,
   `stroke-opacity`, `<mask>`, gradients, `<pattern>`, `<filter>`, blend modes, shadows, `<text>` (convert any lettering
   to paths), `<image>`, `<style>`/CSS classes. These are silently dropped or drawn wrongly.
6. **Everything else is allowed, use whatever gives the simplest file.** The PDF subset supports and was verified with:
   fills (non-zero and `fill-rule="evenodd"`), strokes with any `stroke-width`, `stroke-linecap` (butt, round, square),
   `stroke-linejoin` (miter, round, bevel), `stroke-miterlimit`, `stroke-dasharray` and `stroke-dashoffset`, fill and
   stroke together on one shape, Bézier curves and arcs, `<clipPath>` (any shape, nested too), `<defs>` with `<use>`,
   `<g>`, `transform` (translate, rotate, scale, matrix, skew), and the basic shapes
   `<path> <rect> (with rx/ry) <circle> <ellipse> <line> <polyline> <polygon>`. Rules of thumb:
   - `transform` is fine (it is applied when converting), but do not scale non-uniformly (different x and y factors) a
     shape that is stroked: the stroke width is then approximated. Non-uniform scale of filled shapes is fine;
   - use strokes for rings, lines, outlines and anything of constant thickness (a stroked circle with `stroke-width`
     is simpler than two filled contours); use `fill-rule="evenodd"` for shapes with holes; use `<use>` or `transform`
     to repeat a shape (keys, columns, teeth, bars) instead of writing it out again;
   - use `<rect>`, `<circle>`, `<ellipse>`, `<line>` when they are shorter than the equivalent `<path>`;
   - no `<title>`, `<desc>`, metadata, comments or editor attributes;
   - round numbers to at most 2 decimals; as few points as possible; use arcs or circles for circles, not many Bézier
     segments. A hand-drawn look is not wanted: geometric, clean shapes.
7. Output the 17 files only (file name plus its complete content each). No explanation is needed.

## Style system: one look for the whole set

The icons are shown at small sizes and tinted by the application, so they must read as one family: the same line
thickness, the same corner treatment, the same amount of empty margin. Use these shared values exactly; do not invent
per-icon values.

| Icon group | Canvas | Line weight `S` (every stroke, every thin bar and gap-defining part) | Corner radius where the icon is rounded (see "Sharp or rounded" below) | Margin to the canvas edge |
|---|---|---|---|---|
| Small icons: `btnBrowse`, `btnduplicate`, `btnKeyboard` | 12 to 26 pt | **1.8** | 0.5 (keyboard keys), 3 (keyboard frame) | 0 for Browse and Keyboard, 4 for Duplicate |
| Transport glyphs: `btnprev`, `btnplay`, `btnpause`, `btnnext`, `btnstop`, `buffering` | 74.47 x 74.65 | solid shapes, no strokes | none: all sharp | glyph sizes in "Transport glyphs" below, centred |
| Toolbar icons: `iconAppearance`, `iconDSP`, `iconGUISettings`, `iconLibrary`, `iconNetwork`, `iconPlayback`, `iconPlugins` | 72 x 72 | **4** | 3 on solid shapes | 2 |
| Toolbar icon `iconSound` | 50 x 50 | **2.8** (the same look as 4 on a 72 canvas, scaled by 50/72) | none: sharp | 1.5 |

### Sharp or rounded: follow the character of each icon

Each icon is either **sharp** (crisp straight edges and pointed, square corners: use `stroke-linejoin="miter"`,
`stroke-linecap="butt"` or `square`, no `rx`, no rounded path corners) or **rounded** (smooth, softened corners and ends:
use `stroke-linejoin="round"`, `stroke-linecap="round"`, `rx`/`ry` or arcs at every corner, including the corners of
solid shapes). Never mix the two in one icon, and never round a sharp icon or sharpen a rounded one.

| Character | Icons |
|---|---|
| **Sharp** | `btnBrowse`, `btnduplicate`, `btnprev`, `btnplay`, `btnpause`, `btnnext`, `btnstop`, `buffering`, `iconSound` (the speaker has square corners, the arcs have pointed ends) |
| **Rounded** | `btnKeyboard`, `iconAppearance` (round head, circle outline and lens; the bust and handle stay flat-cut), `iconDSP`, `iconGUISettings`, `iconLibrary`, `iconNetwork`, `iconPlayback` (the play triangle has softly rounded corners), `iconPlugins` |

(`iconAppearance` is rounded in its circles, head and lens, with the shoulder base and the handle end cut straight: that
is the one deliberate exception, because the bust and the handle are flat-cut shapes.)

Applies to all outline icons of a group:
- Every stroked line, ring, outline, bar and column of an icon uses that group's `S`: a ring, a gear outline, a globe
  line, a handle, a roof and a bar of a sound wave all have the same thickness. Do not use a second, thinner or
  thicker weight in the same icon, except that a solid filled detail (a dot, a head, a play triangle) may be larger.
- Line caps, joins and corners follow the icon's character from the "Sharp or rounded" table: round caps and joins on
  the rounded icons, miter joins and butt or square caps on the sharp icons. Transport glyphs have sharp corners and no
  strokes.
- Gaps between separate parts (for example a lens ring crossing a circle) are `S / 2`.
- Rings and circles: the outer diameter fills the canvas minus the margin (outer edge, not the centre line of the
  stroke).
- All shapes are geometric and symmetric where the subject is symmetric (speaker, gear, bars, columns).
- Centre every glyph on its canvas unless stated.

## Files and canvas sizes

Each icon has its own size; never use one size for all.

| File | width | height |
|---|---|---|
| `btnBrowseTemplate.svg` | 12 | 10 |
| `btnduplicateTemplate.svg` | 26 | 26 |
| `btnKeyboardTemplate.svg` | 24.9414 | 15.4395 |
| `btnnextTemplate.svg` | 74.47022 | 74.65225 |
| `btnpauseTemplate.svg` | 74.47022 | 74.65225 |
| `btnplayTemplate.svg` | 74.47022 | 74.65225 |
| `btnprevTemplate.svg` | 74.47022 | 74.65225 |
| `btnstopTemplate.svg` | 74.47022 | 74.65225 |
| `bufferingTemplate.svg` | 74.47022 | 74.65225 |
| `iconAppearanceTemplate.svg` | 72 | 72.6 |
| `iconDSPTemplate.svg` | 72 | 72 |
| `iconGUISettingsTemplate.svg` | 72 | 72 |
| `iconLibraryTemplate.svg` | 72 | 72 |
| `iconNetworkTemplate.svg` | 72 | 72 |
| `iconPlaybackTemplate.svg` | 72 | 72.00001 |
| `iconPluginsTemplate.svg` | 71.99999 | 71.99999 |
| `iconSoundTemplate.svg` | 50.05757 | 50.2219 |

## What each icon shows

### Small icons

- **`btnBrowseTemplate`**: a solid folder with a small tab at the upper left, filling the canvas.
- **`btnduplicateTemplate`**: "duplicate": two overlapping square outlines, one offset to the lower left of the other;
  the front square hides the part of the back square that it covers.
- **`btnKeyboardTemplate`**: a keyboard from above: a rounded rectangle outline filling the canvas, with solid small
  rounded keys inside: two rows of six, and a third row with a short key, a long space bar and a short key.

### Transport glyphs

All of them are solid and sharp-cornered, centred on the canvas. They are large, bold glyphs: the visible shape (its
bounding box) must have exactly these sizes, so that they fill about half of the canvas width. Do not draw them smaller,
thinner or with hairline parts; every part is a chunky solid shape.

| Icon | Bounding box of the glyph (W x H, pt) |
|---|---|
| `btnplayTemplate` | 31 x 35.5 |
| `btnpauseTemplate` | 31 x 36 |
| `btnstopTemplate` | 36 x 36 |
| `btnprevTemplate` | 58 x 36 |
| `btnnextTemplate` | 58 x 36 |

- **`btnnextTemplate`**: "next track": two right-pointing triangles followed by a vertical bar. The bar is about 14
  pt wide, the two triangles share the remaining width equally (about 22 pt each, touching tip to base).
- **`btnpauseTemplate`**: "pause": two vertical bars of equal width (about 11 pt) with a gap of about 9 pt.
- **`btnplayTemplate`**: "play": one right-pointing triangle.
- **`btnprevTemplate`**: "previous track": the mirror image of next.
- **`btnstopTemplate`**: "stop": one square.
- **`bufferingTemplate`**: "buffering": three squares in a row (an ellipsis), sitting a little below the vertical
  centre of the canvas.

### Toolbar icons (preferences)

- **`iconAppearanceTemplate`**: "appearance": a user avatar (solid head-and-shoulders silhouette) in a circle outline,
  with a magnifying glass overlapping the lower right of the circle.
- **`iconDSPTemplate`**: "audio processing": a sound wave drawn as vertical bars inside a ring. The bars
  have varying heights, like a recorded audio waveform (some short, some long, in an irregular order, not simply
  growing towards the middle). Every bar is centred vertically on the ring's centre, so all bars share the same
  horizontal centre line. Use 7 to 9 bars with round ends and the weight `S`, evenly spaced horizontally, the whole
  group centred in the ring.
- **`iconGUISettingsTemplate`**: "settings": a window with a gear inside. The window is a rounded rectangle outline
  (corner radius 6, filling the canvas width, about 60 pt tall, centred) with no title bar line or any other divider;
  at its upper left there are three small solid dots (radius 2.5, 9 pt apart), like window buttons. In the bottom
  right corner sits a gear outline with 8 evenly spaced trapezoid teeth (one at the top), about 38 pt in outer
  diameter, centred at (50, 50), with a ring (circle outline, radius 5) as its hole. The gear is centred on the window's bottom right corner area so
  that it carves the corner out of the window: the window outline is cut away in a circular shape around the gear,
  leaving a clear gap of `S / 2` between the gear's teeth and the window's outline, and the outline ends there with
  round caps. The gear lies partly inside the window and its outer teeth stay within the canvas margin. It must not
  touch the dots.
- **`iconLibraryTemplate`**: "media library": a classical library or museum building: an outlined pediment roof (a triangle) on four
  solid filled columns (rounded rectangles about 8 pt wide and 30 pt tall, evenly spaced, centred), standing on a
  single base line. The roof and the base use the weight `S`; the columns are filled, not stroked.
- **`iconNetworkTemplate`**: "network": a globe inside a gear. The outer shape is a gear outline with 8 evenly
  spaced trapezoid teeth (one at the top), drawn as one closed line of weight `S`; the teeth are sharp-edged and about
  as wide as the gaps between them, and the gear outline fills the canvas minus the margin. Centred in the gear, with a
  clear gap to it, sits a wireframe globe of about half the gear's outer diameter: a circle, a narrow vertical
  ellipse (the meridian), a straight vertical line and a straight horizontal line (the central meridian and the
  equator), and two gently curved parallels above and below the equator. All globe lines use the same weight `S` as
  the gear. There are no dots or knots.
- **`iconPlaybackTemplate`**: "playback": a play triangle inside a ring.
- **`iconPluginsTemplate`**: "plugins": a jigsaw puzzle piece (a square with a tab on two sides and a matching
  socket on the other two).
- **`iconSoundTemplate`**: "sound": a loudspeaker with three sound-wave arcs growing outward to the right. The speaker
  and the arcs together fill the canvas.

## Final check before answering

For each file: width, height and viewBox match the table, only black is used, no background, no unsupported element,
every line in the icon uses the group's line weight `S`, the corners and line ends are sharp or rounded exactly as the
"Sharp or rounded" table says for that icon, the glyph is centred, and the
file is as short as you can make it.
