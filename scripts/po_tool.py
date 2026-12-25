#!/usr/bin/env python3
"""Inspect and update gettext .po files without editing them by hand.

Only msgstr entries are rewritten (by rename: only msgid); comments, references
and the header (except by header) are kept byte-for-byte. Python 3 (3.6 or later) standard library
only.

Commands:
  stats FILE...                 translated / fuzzy / untranslated counts
  todo FILE [--all]             JSON list of untranslated and fuzzy entries
                                (--all: every entry, to review existing text)
  grep FILE [--id RE] [--str RE]  JSON list of entries whose msgid / msgstr match
  apply FILE CHANGES.json       set msgstr values from a JSON list, clear fuzzy
  check FILE...                 format / punctuation / mnemonic sanity checks
  rename MAP.json FILE...       change msgids after a change of the English texts,
                                keeping the translations. MAP.json is an object
                                {"old text": "new text"}. Entries with a context
                                or a plural, and obsolete ones, are left alone.
                                If the new text exists already, the two entries
                                become one; its own finished translation wins.
  header FIELD VALUE FILE...    set a field of the header, such as Language-Team

  fill FILE...                  translate the untranslated entries which differ from
                                a translated one only in the mnemonic underscore,
                                in %@ for %s, or in "…", "..." or ":" at the end;
                                and write "…"
                                for "..." at the end where the msgid has it

CHANGES.json is a list of objects:
  {"msgid": "Add", "msgctxt": "optional", "msgstr": "Додати"}
  {"msgid": "%d track", "msgstr": ["%d трек", "%d треки", "%d треків"]}
msgstr is a string, or a list for entries with msgid_plural.
"""

import argparse
import json
import re
import subprocess
import sys

WIDTH = 79


# ---------------------------------------------------------------- parsing

_UNESC = {"n": "\n", "t": "\t", '"': '"', "\\": "\\", "r": "\r"}


def unescape(s):
    return re.sub(r"\\(.)", lambda m: _UNESC.get(m.group(1), m.group(0)), s)


def escape(s):
    return (s.replace("\\", "\\\\").replace('"', '\\"')
            .replace("\n", "\\n").replace("\t", "\\t").replace("\r", "\\r"))


class Entry:
    def __init__(self):
        self.head = []      # raw lines before the first msgstr line
        self.tail = []      # raw msgstr lines
        self.ctxt = None
        self.id = ""
        self.plural = None
        self.strs = []      # msgstr / msgstr[n] values
        self.fuzzy = False
        self.cformat = False
        self.refs = []
        self.obsolete = False
        self.changed = False

    @property
    def is_header(self):
        return self.ctxt is None and self.id == ""

    @property
    def translated(self):
        return all(s != "" for s in self.strs) and bool(self.strs)


def _read_quoted(lines, i):
    """Collect a keyword line and its continuation lines; return (value, next_i)."""
    m = re.match(r'^\w+(?:\[\d+\])?\s+"(.*)"\s*$', lines[i])
    val = unescape(m.group(1))
    i += 1
    while i < len(lines) and re.match(r'^"(.*)"\s*$', lines[i]):
        val += unescape(lines[i].strip()[1:-1])
        i += 1
    return val, i


def parse(text):
    """Return (entries, trailing_newline). Entries are blocks split on blank lines."""
    lines = text.split("\n")
    entries = []
    block = []
    for line in lines + [""]:
        if line.strip() == "":
            if block:
                entries.append(_parse_block(block))
                block = []
        else:
            block.append(line)
    return entries


def _parse_block(block):
    e = Entry()
    if all(l.startswith("#~") for l in block if l.strip()):
        e.obsolete = True
        e.head = block
        return e
    i = 0
    while i < len(block):
        l = block[i]
        if l.startswith("msgstr"):
            break
        if l.startswith("#,"):
            flags = [f.strip() for f in l[2:].split(",")]
            e.fuzzy = e.fuzzy or "fuzzy" in flags
            e.cformat = e.cformat or "c-format" in flags
        if l.startswith("#:"):
            e.refs.extend(l[2:].split())
        if l.startswith("msgctxt"):
            e.ctxt, j = _read_quoted(block, i)
            e.head.extend(block[i:j])
            i = j
            continue
        if l.startswith("msgid_plural"):
            e.plural, j = _read_quoted(block, i)
            e.head.extend(block[i:j])
            i = j
            continue
        if l.startswith("msgid"):
            e.id, j = _read_quoted(block, i)
            e.head.extend(block[i:j])
            i = j
            continue
        e.head.append(l)
        i += 1
    e.tail = block[i:]
    k = 0
    while k < len(e.tail):
        if e.tail[k].startswith("msgstr"):
            v, k = _read_quoted(e.tail, k)
            e.strs.append(v)
        else:
            k += 1
    return e


def load(path):
    with open(path, encoding="utf-8") as f:
        text = f.read()
    return text, parse(text)


def dump(entries):
    out = []
    for e in entries:
        out.append("\n".join(e.head + e.tail))
    return "\n\n".join(out) + "\n"


def fmt_string(keyword, value):
    """Format like gettext: wrap at WIDTH, break after embedded newlines."""
    one = '%s "%s"' % (keyword, escape(value))
    if len(one) <= WIDTH and "\n" not in value[:-1]:
        return [one]
    segs = re.findall(r"[^\n]*\n|[^\n]+", value)
    lines = []
    for seg in segs:
        words = re.findall(r"\S+\s*|\s+", seg)
        cur = ""
        for w in words:
            if cur and len(escape(cur + w)) + 2 > WIDTH:
                lines.append(cur)
                cur = ""
            cur += w
        if cur:
            lines.append(cur)
    return [keyword + ' ""'] + ['"%s"' % escape(l) for l in lines]


def set_msgstr(e, value):
    vals = value if isinstance(value, list) else [value]
    if e.plural is not None:
        assert isinstance(value, list), "plural entry needs a list msgstr"
        tail = []
        for n, v in enumerate(vals):
            tail += fmt_string("msgstr[%d]" % n, v)
    else:
        assert not isinstance(value, list), "singular entry needs a string msgstr"
        tail = fmt_string("msgstr", vals[0])
    e.tail = tail
    e.strs = vals
    if e.fuzzy:
        head = []
        for l in e.head:
            if l.startswith("#|"):
                continue
            if l.startswith("#,"):
                flags = [f.strip() for f in l[2:].split(",") if f.strip() != "fuzzy"]
                if not flags:
                    continue
                l = "#, " + ", ".join(flags)
            head.append(l)
        e.head = head
        e.fuzzy = False
    e.changed = True


# ---------------------------------------------------------------- commands

def entry_json(e):
    d = {"msgid": e.id}
    if e.ctxt is not None:
        d["msgctxt"] = e.ctxt
    if e.plural is not None:
        d["msgid_plural"] = e.plural
    d["msgstr"] = e.strs if e.plural is not None else (e.strs[0] if e.strs else "")
    if e.fuzzy:
        d["fuzzy"] = True
    if e.refs:
        d["ref"] = e.refs[0]
    return d


def live(entries):
    return [e for e in entries if not e.obsolete and not e.is_header]


def cmd_stats(a):
    for path in a.files:
        _, entries = load(path)
        es = live(entries)
        fz = sum(1 for e in es if e.fuzzy)
        un = sum(1 for e in es if not e.translated)
        print("%s: %d total, %d translated, %d fuzzy, %d untranslated" % (
            path, len(es), len(es) - un - fz, fz, un))


def cmd_todo(a):
    _, entries = load(a.file)
    es = [e for e in live(entries) if a.all or e.fuzzy or not e.translated]
    json.dump([entry_json(e) for e in es], sys.stdout, ensure_ascii=False, indent=1)
    print()


def cmd_grep(a):
    _, entries = load(a.file)
    rid = re.compile(a.id, re.I) if a.id else None
    rst = re.compile(a.str, re.I) if a.str else None
    res = []
    for e in live(entries):
        if rid and not rid.search(e.id + (e.plural or "")):
            continue
        if rst and not any(rst.search(s) for s in e.strs):
            continue
        res.append(entry_json(e))
    json.dump(res, sys.stdout, ensure_ascii=False, indent=1)
    print()


def cmd_apply(a):
    text, entries = load(a.file)
    with open(a.changes, encoding="utf-8") as f:
        changes = json.load(f)
    index = {}
    for e in live(entries):
        index[(e.ctxt, e.id)] = e
    errors = 0
    for c in changes:
        key = (c.get("msgctxt"), c["msgid"])
        e = index.get(key)
        if e is None:
            print("not found: %r" % (key,), file=sys.stderr)
            errors += 1
            continue
        try:
            set_msgstr(e, c["msgstr"])
        except AssertionError as ex:
            print("%r: %s" % (key, ex), file=sys.stderr)
            errors += 1
    if errors:
        print("%d error(s); nothing written" % errors, file=sys.stderr)
        return 1
    n = sum(1 for e in entries if e.changed)
    with open(a.file, "w", encoding="utf-8") as f:
        f.write(dump(entries))
    print("%s: updated %d entries" % (a.file, n))
    return 0


def cmd_header(a):
    rc = 0
    for path in a.files:
        _, entries = load(path)
        e = next((e for e in entries if e.is_header and not e.obsolete), None)
        lines = e.strs[0].split("\n") if e is not None and e.strs else []
        at = [i for i, l in enumerate(lines) if l.startswith(a.field + ": ")]
        if len(at) != 1:
            print("%s: no field %s in the header" % (path, a.field), file=sys.stderr)
            rc = 1
            continue
        old = lines[at[0]]
        lines[at[0]] = "%s: %s" % (a.field, a.value)
        if lines[at[0]] != old:
            set_msgstr(e, "\n".join(lines))
            with open(path, "w", encoding="utf-8") as f:
                f.write(dump(entries))
        print("%s: %s" % (path, lines[at[0]]))
    return rc


def set_msgid(e, value):
    start = next(i for i, l in enumerate(e.head) if re.match(r"msgid\s", l))
    end = _read_quoted(e.head, start)[1]
    e.head[start:end] = fmt_string("msgid", value)
    e.id = value
    e.changed = True


def merge_comments(e, other):
    """Add the references and comments of other, which e does not have, to e."""
    refs = []
    comments = []
    for l in other.head:
        if l.startswith("#:"):
            if any(r not in e.refs for r in l[2:].split()):
                refs.append(l)
        elif re.match(r"#([. ]|$)", l) and l not in e.head:
            comments.append(l)
    # the order in an entry: comments, references, flags, texts
    pos = next(i for i, l in enumerate(e.head) if not re.match(r"#([.: ]|$)", l))
    e.head[pos:pos] = refs
    pos = next(i for i, l in enumerate(e.head) if not re.match(r"#([. ]|$)", l))
    e.head[pos:pos] = comments
    e.refs.extend(other.refs)
    e.changed = True


def cmd_rename(a):
    with open(a.map, encoding="utf-8") as f:
        names = json.load(f)
    for path in a.files:
        _, entries = load(path)
        index = {e.id: e for e in live(entries) if e.ctxt is None and e.plural is None}
        renamed = merged = 0
        for old, new in names.items():
            e = index.get(old)
            if e is None or old == new:
                continue
            del index[old]
            renamed += 1
            other = index.get(new)
            if other is not None:
                merged += 1
                if (other.translated and not other.fuzzy) or not e.translated:
                    e, other = other, e
                merge_comments(e, other)
                entries.remove(other)
            if e.id != new:
                set_msgid(e, new)
            index[new] = e
        if renamed:
            with open(path, "w", encoding="utf-8") as f:
                f.write(dump(entries))
        print("%s: renamed %d of %d texts, %d merged with existing entries" % (
            path, renamed, len(names), merged))


_END = re.compile(r"(\s*(?:\.\.\.|…+|:|：))$")
_MNEMONIC = re.compile(r"_(?=\w)")


def _plain(s):
    """The text without its mnemonic and its "…" or ":"."""
    s = re.sub(r"\s*\(_\w\)", "", s)    # "ファイル(_F)"
    return _END.sub("", _MNEMONIC.sub("", s))


def _fill_key(s):
    # one underscore before a letter is a mnemonic; more are a name, such as in a title formatting script
    s = s.replace("%@", "%s")
    return _plain(s) if len(_MNEMONIC.findall(s)) <= 1 and "%_" not in s else s


def cmd_fill(a):
    for path in a.files:
        _, entries = load(path)
        es = [e for e in live(entries) if e.ctxt is None and e.plural is None]
        done = [e for e in es if e.translated and not e.fuzzy]
        # how the language writes a colon at the end: ":", " :" or "："
        colons = [m.group(1) for m in (_END.search(e.strs[0]) for e in done if e.id.endswith(":")) if m]
        colons = [c for c in colons if c.strip() in (":", "：")]
        colon = max(sorted(set(colons)), key=colons.count) if colons else ":"
        sources = {}
        for e in done:
            sources.setdefault(_fill_key(e.id), e)
        filled = 0
        for e in es:
            if e.translated or _MNEMONIC.search(e.id):
                continue
            source = sources.get(_fill_key(e.id))
            if source is None:
                continue
            end = "…" if e.id.endswith(("…", "...")) else colon if e.id.endswith(":") else ""
            text = _plain(source.strs[0]) + end
            if "%@" in e.id:
                text = text.replace("%s", "%@")
            elif "%@" in source.id:
                text = text.replace("%@", "%s")
            set_msgstr(e, text)
            filled += 1
        dots = 0
        for e in done:
            if e.id.endswith("…") and e.strs[0].endswith("..."):
                set_msgstr(e, e.strs[0][:-3].rstrip() + "…")
                dots += 1
        if filled or dots:
            with open(path, "w", encoding="utf-8") as f:
                f.write(dump(entries))
        print("%s: filled %d, changed the ellipsis of %d" % (path, filled, dots))


_SPEC = re.compile(r"%(?:\d+\$)?[-+ #0]*(?:\d+|\*)?(?:\.(?:\d+|\*))?(?:hh|h|ll|l|z|j|t|L)?[diouxXeEfFgGaAcspn@]|%%")


# What the program reads, and which stays in English: the fields of title formatting and the options of the command line
_NAMES = re.compile(r"%[^\W\d]\w{2,}%|(?<![\w-])--[a-z][a-z-]+")


def _specs(s):
    return sorted(m for m in _SPEC.findall(s) if m != "%%")


def _ending(s):
    # full-width CJK colon counts as a colon
    m = re.search(r"(\.\.\.|…|[:.!?：]|\s+)$", s)
    e = m.group(1) if m else ""
    return ":" if e == "：" else e


def check_entry(e, problems):
    pairs = []
    if e.plural is not None:
        for n, s in enumerate(e.strs):
            pairs.append(("msgstr[%d]" % n, e.id if n == 0 else e.plural, s))
    elif e.strs:
        pairs.append(("msgstr", e.id, e.strs[0]))
    for name, src, dst in pairs:
        if not dst:
            continue
        if e.cformat and _specs(src) != _specs(dst):
            problems.append((e, name, "format specifiers differ: %s vs %s" % (_specs(src), _specs(dst))))
        if set(_NAMES.findall(src)) != set(_NAMES.findall(dst)):
            problems.append((e, name, "names of fields or options differ: %s vs %s" % (
                sorted(set(_NAMES.findall(src))), sorted(set(_NAMES.findall(dst))))))
        if src.endswith("\n") != dst.endswith("\n"):
            problems.append((e, name, "trailing newline differs"))
        if src.lstrip() != src and src[: len(src) - len(src.lstrip())] != dst[: len(dst) - len(dst.lstrip())]:
            problems.append((e, name, "leading whitespace differs"))
        if _ending(src) in (":", "...") and _ending(dst) != _ending(src):
            problems.append((e, name, "trailing %r missing/changed" % _ending(src)))
        if "…" in dst and "…" not in src:
            problems.append((e, name, "uses '…' where source uses '...'"))
        if src.count("_") == 1 and dst.count("_") != 1 and re.search(r"_[A-Za-z]", src):
            problems.append((e, name, "mnemonic underscore missing"))
        if len(re.findall(r"<[^>]+>", src)) != len(re.findall(r"<[^>]+>", dst)):
            problems.append((e, name, "markup tags differ"))


def cmd_check(a):
    rc = 0
    for path in a.files:
        _, entries = load(path)
        problems = []
        for e in live(entries):
            check_entry(e, problems)
        for e, name, msg in problems:
            print("%s: %s: %r: %s" % (path, name, e.id, msg))
        if problems:
            rc = 1
        r = subprocess.run(["msgfmt", "-c", "--check-format", "-o", "/dev/null", path],
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE, universal_newlines=True)
        if r.returncode != 0:
            print(r.stderr.strip())
            rc = 1
        if rc == 0:
            print("%s: ok" % path)
    return rc


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="cmd")
    sub.required = True     # not an argument of add_subparsers in Python 3.6
    s = sub.add_parser("stats"); s.add_argument("files", nargs="+"); s.set_defaults(fn=cmd_stats)
    s = sub.add_parser("todo"); s.add_argument("file"); s.add_argument("--all", action="store_true"); s.set_defaults(fn=cmd_todo)
    s = sub.add_parser("grep"); s.add_argument("file"); s.add_argument("--id"); s.add_argument("--str"); s.set_defaults(fn=cmd_grep)
    s = sub.add_parser("apply"); s.add_argument("file"); s.add_argument("changes"); s.set_defaults(fn=cmd_apply)
    s = sub.add_parser("check"); s.add_argument("files", nargs="+"); s.set_defaults(fn=cmd_check)
    s = sub.add_parser("rename"); s.add_argument("map"); s.add_argument("files", nargs="+"); s.set_defaults(fn=cmd_rename)
    s = sub.add_parser("header"); s.add_argument("field"); s.add_argument("value"); s.add_argument("files", nargs="+"); s.set_defaults(fn=cmd_header)
    s = sub.add_parser("fill");s.add_argument("files", nargs="+"); s.set_defaults(fn=cmd_fill)
    a = p.parse_args()
    sys.exit(a.fn(a) or 0)


if __name__ == "__main__":
    main()
