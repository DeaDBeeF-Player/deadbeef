---
name: translate
description: Translate or update a DeaDBeeF UI language (po/<lang>.po) consistently with a per-language terminology file, using scripts/po_tool.py instead of editing .po files by hand. Use when adding a language, refreshing translations after new strings, or fixing terminology in an existing translation.
---

# Translating DeaDBeeF

The UI strings live in `po/<lang>.po` (gettext). The English source terms are in
`docs/translation/terminology/en.md`; each language has `docs/translation/terminology/<lang>.md`
(see `uk.md` as the reference example).

**Never edit `.po` files directly** (no Edit/Write, no sed/python one-liners on them). Use `scripts/po_tool.py`,
which only rewrites `msgstr` blocks and keeps comments, references, headers and wrapping intact.

## Workflow

1. **Terminology first.** If `docs/translation/terminology/<lang>.md` does not exist, create it:
   - Copy the sections, terms and order from `en.md`; add a translation column and notes. Follow the layout of `uk.md`.
   - Base the choices on the terms the language's `po/<lang>.po` already uses most consistently, on the
     conventions of that language's major software (GNOME / KDE / Microsoft glossaries), and on correct
     native usage. Pick one translation per English term and write which variants to avoid.
   - Add a short "Style rules" section (formality, punctuation, capitalization, gender/case agreement,
     what is not translated).
   - If the existing translation is inconsistent, the terminology file decides, not the old text.
2. **Find what to change.**
   - `scripts/po_tool.py stats po/<lang>.po`
   - `scripts/po_tool.py todo po/<lang>.po` lists untranslated and fuzzy entries as JSON (`--all` lists everything).
   - `scripts/po_tool.py grep po/<lang>.po --str 'regex'` finds entries whose translation uses an old/avoided term;
     `--id 'regex'` searches the English text.
3. **Write the changes** to a JSON file outside the repo (the session scratchpad), then apply:
   ```json
   [{"msgid": "Add", "msgstr": "..."},
    {"msgid": "%d track", "msgstr": ["...", "...", "..."]}]
   ```
   `scripts/po_tool.py apply po/<lang>.po changes.json`
   - `msgid` (and `msgctxt` if present) must match the source exactly; the script reports any entry it cannot find
     and writes nothing in that case.
   - Plural entries take a list with one string per plural form of the language.
   - Applying a change clears the `fuzzy` flag.
4. **Keep the source's mechanics**: format specifiers (`%s`, `%d`, ...), `\n` and leading/trailing whitespace,
   mnemonic underscores (`_File`), markup (`<b>`), trailing `:` and `...` (three dots), keyboard-shortcut
   letters, and CLI option names/alignment in `--help` strings.
5. **Verify**: `scripts/po_tool.py check po/<lang>.po` (also runs `msgfmt -c --check-format`) and
   `scripts/po_tool.py stats po/<lang>.po`. Warnings for entries you did not touch are pre-existing; fix only what
   you changed unless asked. Then `grep` the old, avoided terms again to make sure none remain in the strings
   you were responsible for.
6. **Do not** edit `po/deadbeef.pot`, other languages' files, or the `msgid`s. If a source string is wrong or
   ambiguous, report it instead of working around it.

## Quality bar

- Translate the meaning for a UI, not word by word: short labels for buttons and menu items, complete natural
  sentences for messages.
- The same English word means the same thing everywhere; when a word has two senses in the UI
  (e.g. remove vs. delete, select vs. selection), the terminology file says which is which.
- Only translate when confident in the language. Leave unsure strings untranslated and list them in the report.
- Product and format names (DeaDBeeF, DSP, ReplayGain, ID3v2, FLAC, URL) are not translated.
- When a term is added or changed in `en.md`, update every `<lang>.md`.
