#!/usr/bin/env python3
"""Reads the notes of a LilyPond score, tolerantly: every `name = \\relative c'' {...}` as one part of one movement, with what the player sees beside the
notes: slurs, ornament signs, grace notes, dots, dynamics, fermatas, solo and tutti, the bars' metre and the key. Made for BMdataset (zenodo.org/records/18723290,
CC BY-NC-ND 4.0: only statistics learned from it are kept here, none of its scores). No LilyPond program is needed; it is no full parser of the language.

    parts(text) -> [{name, movement, part, meters: [[quarter, beats, unit]], keys: [[quarter, tonic pitch class, minor]], partial, notes: [Note]}]
A Note is a dict: on, dur (quarters), key (MIDI), step (its staff place, 7 an octave; not for chords), and only where true or present: rest, tie, slur ("(" begins, ")" ends, ")(" both), orn, grace [keys], graceKind,
after [keys], dyn, dot, wedge, tenuto, fermata, solo, tutti, breathe, cadenza, chord [other keys].
"""
import re
from fractions import Fraction as F

STEP = {"c": 0, "d": 2, "e": 4, "f": 5, "g": 7, "a": 9, "b": 11}
ITALIAN = {"do": "c", "re": "d", "mi": "e", "fa": "f", "sol": "g", "la": "a", "si": "b"}
NOTE = re.compile(r"(?P<it>do|re|mi|fa|sol|la|si)(?P<ia>dd|bb|d|b|ss|s|ff|f)?(?![a-zA-Z])|(?P<nl>[a-g])(?P<na>isis|eses|is|es|s)?(?![a-zA-Z])")
DUR = re.compile(r"\s*(\\breve|\\longa|128|64|32|16|8|4|2|1)(\.*)((?:\s*\*\s*\d+(?:/\d+)?)*)")
TOKEN = re.compile(r"""\s+|%\{.*?%\}|%[^\n]*|"(?:[^"\\]|\\.)*"|\\[a-zA-Z]+|\\\\|\\[<>!()\[\]]|<<|>>|[-_^][-.>|+^_!]|[-_^]\d|\d+/\d+|\d+|[a-zA-Z]+|.""", re.S)
ORN = {"trill": "trill", "tr": "trill", "prall": "prall", "prallprall": "prall", "mordent": "mordent", "prallmordent": "mordent", "turn": "turn", "reverseturn": "turn", "startTrillSpan": "trill",
       "trillo": "trill", "pralltriller": "prall", "trpz": "trill"}
DYN = {"ppp", "pp", "p", "mp", "mf", "f", "ff", "fff", "sf", "sfz", "fp", "piano", "forte"}
GRACE = {"grace": "grace", "appoggiatura": "appoggiatura", "acciaccatura": "acciaccatura", "slashedGrace": "acciaccatura"}


def block(text, i):
    """The end of the bracket that opens at i (strings and comments left out)."""
    pairs, depth = {"{": "}", "(": ")"}, 0
    a, b = text[i], pairs[text[i]]
    while i < len(text):
        c = text[i]
        if c == '"':
            j = i + 1
            while j < len(text) and text[j] != '"':
                j += 2 if text[j] == "\\" else 1
            i = j
        elif c == "%" and a == "{":
            j = text.find("%}", i) if text[i:i + 2] == "%{" else text.find("\n", i)
            i = j if j > 0 else len(text)
        elif c == a:
            depth += 1
        elif c == b:
            depth -= 1
            if not depth:
                return i
        i += 1
    return len(text) - 1


class Reader:
    def __init__(self, text, reference, relative=True):
        self.s, self.i, self.at, self.dur = text, 0, F(0), F(1)
        self.ref, self.relative = reference, relative
        self.scale, self.notes, self.meters, self.keys, self.partial = F(1), [], [], [], None
        self.pending, self.free, self.bad, self.shift = {}, False, 0, 0

    def skip(self):
        while self.i < len(self.s):
            if self.s[self.i].isspace():
                self.i += 1
            elif self.s[self.i] == "%":
                j = self.s.find("%}", self.i) + 2 if self.s[self.i:self.i + 2] == "%{" else self.s.find("\n", self.i) + 1
                self.i = j if j > 1 else len(self.s)
            else:
                break

    def word(self):
        self.skip()
        m = TOKEN.match(self.s, self.i)
        if not m:
            return ""
        self.i = m.end()
        return m.group()

    def argument(self):
        """Passes over one argument of a command: a block, a scheme expression, a string, a word or a number."""
        self.skip()
        if self.i >= len(self.s):
            return ""
        a, c = self.i, self.s[self.i]
        if c == "{":
            self.i = block(self.s, self.i) + 1
        elif c == "#":
            self.i += 1
            while self.i < len(self.s) and self.s[self.i] in "'`#":
                self.i += 1
            if self.i < len(self.s) and self.s[self.i] == "(":
                self.i = block(self.s, self.i) + 1
            else:
                m = re.compile(r'"[^"]*"|[^\s{}()]+').match(self.s, self.i)
                self.i = m.end() if m else self.i + 1
        else:
            self.word()
        return self.s[a:self.i]

    def markup(self):
        """A markup: commands with their arguments up to its block, string or word."""
        while True:
            self.skip()
            m = re.compile(r"\\[a-zA-Z-]+").match(self.s, self.i)
            if m:
                name, self.i = m.group(), m.end()
                if name in ("\\fontsize", "\\hspace", "\\vspace", "\\raise", "\\lower", "\\halign", "\\general-align", "\\abs-fontsize", "\\with-color", "\\pad-markup", "\\rotate", "\\magnify", "\\translate", "\\override", "\\musicglyph", "\\with-url", "\\char", "\\scale"):
                    self.argument()
                    if name in ("\\musicglyph", "\\vspace", "\\hspace", "\\char"):
                        self.skip()
                        if not re.compile(r'[\\{"#]').match(self.s, self.i):
                            return ""
                        if name != "\\vspace" or not re.compile(r'["{]').match(self.s, self.i):
                            return ""
                continue
            return self.argument()

    def pitch(self, m):
        if m.group("it"):
            letter, acc = ITALIAN[m.group("it")], {None: 0, "d": 1, "dd": 2, "b": -1, "bb": -2, "s": 1, "ss": 2, "f": -1, "ff": -2}[m.group("ia")]
        else:
            letter, acc = m.group("nl"), {None: 0, "is": 1, "isis": 2, "es": -1, "eses": -2, "s": -1}[m.group("na")]
            if m.group("na") == "s" and letter not in "ea":
                return None
        o = re.compile(r"[',]*").match(self.s, self.i)
        self.i = o.end()
        up = o.group().count("'") - o.group().count(",")
        d = "cdefgab".index(letter)
        if self.relative:
            r = self.ref  # (a step number: 7 * octave + letter)
            o = r - r % 7
            step = min((o + d + k for k in (-7, 0, 7)), key=lambda x: abs(x - r)) + 7 * up
            self.ref = step
        else:
            step = 7 * (4 + up - 1) + d
        self.step = step
        m = re.compile(r"\s*[?!]+").match(self.s, self.i)
        if m:
            self.i = m.end()
        m = re.compile(r"\s*=[',]*").match(self.s, self.i)
        if m:
            self.i = m.end()
        return 12 * (step // 7 + 1) + STEP["cdefgab"[step % 7]] + acc + self.shift

    def duration(self):
        m = DUR.match(self.s, self.i)
        if m:
            self.i = m.end()
            v = {"\\breve": F(8), "\\longa": F(16)}.get(m.group(1)) or F(4, int(m.group(1)))
            v = v * (2 - F(1, 2 ** len(m.group(2))))
            self.dur, once = v, v
            for k in re.findall(r"\d+(?:/\d+)?", m.group(3)):
                once *= F(k)
            self.mult = once / v
            return once * self.scale
        return self.dur * self.scale

    def add(self, note):
        note.update(on=self.at, **self.pending)
        self.pending = {}
        if self.free:
            note["cadenza"] = True
        self.notes.append(note)
        self.at += note["dur"]

    def last(self):
        return self.notes[-1] if self.notes else {}

    def mark(self, name):
        """A sign on the note before it. False: not a sign."""
        n = self.last()
        if name in ORN:
            n.setdefault("orn", ORN[name])
        elif name in DYN:
            n["dyn"] = {"piano": "p", "forte": "f"}.get(name, name)
        elif name in ("staccato",):
            n["dot"] = True
        elif name in ("staccatissimo", "upl"):
            n["wedge"] = True
        elif name == "tenuto":
            n["tenuto"] = True
        elif name in ("fermata", "fermopz", "shortfermata", "longfermata"):
            n["fermata"] = True
        elif name in ("solo", "soli"):
            n["solo"] = True
        elif name in ("tu", "tutti"):
            n["tutti"] = True
        elif name == "breathe":
            n["breathe"] = True
        else:
            return False
        return True

    def inner(self, body):
        """Reads a block in place, as part of this stream."""
        keep, self.s, self.i = (self.s, self.i), body, 0
        self.music()
        self.s, self.i = keep

    def body(self):
        """The music argument that follows: a block's inside, or None where it is a single note."""
        self.skip()
        if self.s[self.i:self.i + 9] == "\\relative":
            self.i += 9
            self.skip()
            if self.s[self.i:self.i + 1] != "{":
                m = NOTE.match(self.s, self.i)
                if m:
                    self.i = m.end()
                    self.relative = False
                    self.pitch(m)
                    self.relative = True
            self.skip()
        if self.s[self.i:self.i + 1] == "{":
            e = block(self.s, self.i)
            b = self.s[self.i + 1:e]
            self.i = e + 1
            return b
        return None

    def single(self):
        """One note read as music (the argument of a command without braces)."""
        n = len(self.notes)
        while len(self.notes) == n and self.i < len(self.s):
            self.one()

    def grace(self, kind):
        at, dur, scale, pend = self.at, self.dur, self.scale, self.pending
        have, self.notes, self.pending = self.notes, [], {}
        b = self.body()
        if b is None:
            self.single()
        else:
            self.inner(b)
        got, self.notes = self.notes, have
        self.at, self.dur, self.scale, self.pending = at, dur, scale, pend
        return [n["key"] for n in got if not n.get("rest")], [float(n["dur"]) for n in got if not n.get("rest")]

    def music(self):
        while self.i < len(self.s):
            self.one()

    def one(self):
        self.skip()
        if self.i >= len(self.s):
            return
        s, i = self.s, self.i
        m = NOTE.match(s, i)
        if m:
            self.i = m.end()
            key = self.pitch(m)
            if key is None:
                self.bad += 1
                return
            step = self.step
            self.add(dict(key=key, step=step, dur=self.duration()))
            return
        c = s[i]
        if c in "rRs" and not re.compile(r"[a-zA-Z]{2}").match(s, i):
            self.i += 1
            self.add(dict(rest=True, dur=self.duration()))
            return
        if s[i:i + 2] == "<<":
            self.i += 2
            depth, j = 1, self.i
            while j < len(s) and depth:
                if s[j:j + 2] in ("<<", ">>"):
                    depth += 1 if s[j] == "<" else -1
                    j += 2
                elif s[j] == '"':
                    j = s.find('"', j + 1) + 1 or len(s)
                else:
                    j += 1
            inside, self.i = s[self.i:j - 2], j
            # The first voice counts.
            k = re.compile(r"\s*(?:\\new\s+Voice\s*(?:=\s*\S+\s*)?|\\voiceOne\s*)*\{").match(inside)
            if k:
                e = block(inside, k.end() - 1)
                ref = self.ref
                self.inner(inside[k.end():e])
                if "\\\\" not in inside:
                    ref = self.ref
            return
        if c == "<" and s[i + 1:i + 2] != "<":
            j = s.find(">", i)
            keep, self.s, self.i = s, s[:j], i + 1
            keys, first = [], None
            while True:
                self.skip()
                m = NOTE.match(self.s, self.i)
                if m:
                    self.i = m.end()
                    k = self.pitch(m)
                    if k is not None:
                        keys.append(k)
                    if first is None:
                        first = self.ref
                elif self.i < len(self.s):
                    self.word()
                else:
                    break
            self.s, self.i = keep, j + 1
            if keys:
                self.ref = first
                self.add(dict(key=max(keys), chord=sorted(keys)[:-1], dur=self.duration()))
            return
        w = self.word()
        n = self.last()
        if w == "(":
            n["slur"] = ")(" if n.get("slur") == ")" else "("
        elif w == ")":
            n["slur"] = ")(" if n.get("slur") == "(" else ")"
        elif w == "~":
            n["tie"] = True
        elif w in ("-.", "_.", "^."):
            n["dot"] = True
        elif w in ("-|", "_|", "^|", "-!", "_!", "^!"):
            n["wedge"] = True
        elif w in ("--", "_-", "^-"):
            n["tenuto"] = True
        elif w in ("->",):
            n["accent"] = True
        elif w == "#":
            self.i -= 1
            self.argument()
        elif w == "{":
            self.i -= 1
            b = self.body()
            self.inner(b)
        elif w[0] == "\\" and len(w) > 1:
            self.command(w[1:])

    def command(self, c):
        if c in GRACE:
            keys, durs = self.grace(c)
            if keys:
                self.pending = dict(self.pending, grace=self.pending.get("grace", []) + keys, graceKind=GRACE[c], graceDur=durs)
        elif c == "afterGrace":
            self.skip()
            m = re.compile(r"\d+/\d+").match(self.s, self.i)
            if m:
                self.i = m.end()
            b = self.body()
            self.single() if b is None else self.inner(b)
            n = self.last()
            keys, _ = self.grace(c)
            n["after"] = keys
        elif c in ("tuplet", "times"):
            a = F(self.word() or "1")
            m = DUR.match(self.s, self.i)
            if m and c == "tuplet":
                self.i = m.end()
            keep, self.scale = self.scale, self.scale * (1 / a if c == "tuplet" else a)
            b = self.body()
            self.single() if b is None else self.inner(b)
            self.scale = keep
        elif c == "repeat":
            kind, count = self.word(), self.word()
            if kind == '"':
                pass
            b = self.body()
            if b is None:
                return self.single()
            times = int(count) if count.isdigit() and kind in ("unfold", "percent", "tremolo") else 1
            for _ in range(min(times, 64)):
                self.inner(b)
        elif c == "alternative":
            b = self.body()
            if b is not None:
                self.inner(b)
        elif c == "transpose":
            a = []
            for _ in range(2):
                self.skip()
                m = NOTE.match(self.s, self.i)
                if not m:
                    return
                self.i = m.end()
                keep, self.relative = self.relative, False
                a.append(self.pitch(m))
                self.relative = keep
            keep, self.shift = self.shift, self.shift + a[1] - a[0]
            b = self.body()
            if b is not None:
                self.inner(b)
            self.shift = keep
        elif c == "key":
            self.skip()
            m = NOTE.match(self.s, self.i)
            if m:
                self.i = m.end()
                keep = self.ref, self.relative
                self.relative = False
                k = self.pitch(m)
                self.ref, self.relative = keep
                mode = self.word()
                self.keys.append([self.at, k % 12, "minor" in mode])
        elif c == "time":
            self.skip()
            if self.s[self.i:self.i + 1] == "#":
                self.argument()
            a = self.word()
            if "/" in a:
                x, y = a.split("/")
                self.meters.append([self.at, int(x), int(y)])
        elif c == "partial":
            keep = self.dur
            self.partial = [self.at, self.duration()]
            self.dur = keep
        elif c == "cadenzaOn":
            self.free = True
        elif c == "cadenzaOff":
            self.free = False
        elif c == "markup":
            self.markup()
        elif c in ("set", "override", "revert", "unset", "tweak", "hide", "omit"):
            if c in ("hide", "omit", "unset", "revert"):
                self.argument()
                self.skip()
                m = re.compile(r"[.\s]*(#'[\w-]+|\.[\w-]+)+").match(self.s, self.i)
                self.i = m.end() if m else self.i
            else:
                m = re.compile(r"\s*[A-Za-z.]+(?:\s*\.\s*[\w-]+|\s+#'(?:\([^)]*\)|[\w-]+))*\s*=?\s*").match(self.s, self.i)
                self.i = m.end() if m else self.i
                self.skip()
                self.markup() if self.s[self.i:self.i + 7] == "\\markup" else self.argument()
        elif c in ("clef", "bar", "language", "mark", "change", "tupletSpan", "stopStaff", "tempo", "new", "context", "with", "incipit", "mm", "lyricsto", "addlyrics", "lyricmode", "include", "ottava"):
            if c == "change":
                self.word(), self.word(), self.word()
            elif c == "tempo":
                m = re.compile(r'\s*(?:"[^"]*"|\\markup)?\s*(?:\d+\.*\s*=\s*\d+(?:\s*-\s*\d+)?)?').match(self.s, self.i)
                self.i = m.end()
                if m.group().strip().endswith("\\markup"):
                    self.markup()
            elif c == "tupletSpan":
                m = DUR.match(self.s, self.i)
                self.i = m.end() if m else self.i
            elif c in ("new", "context"):
                m = re.compile(r'\s*\w+(?:\s*=\s*(?:"[^"]*"|\w+))?').match(self.s, self.i)
                self.i = m.end() if m else self.i
            elif c != "stopStaff":
                self.markup()
        elif c == "relative":
            self.i -= 9
            b = self.body()
            if b is not None:
                self.inner(b)
        else:
            self.mark(c)


ROMAN = re.compile(r"^(M{0,1}X{0,3}(?:IX|IV|V?I{0,3}))(.*)$")


def parts(text):
    text = re.sub(r"%\{.*?%\}", " ", text, flags=re.S)
    out, forms = [], {}
    for m in re.finditer(r"^[ \t]*([A-Za-z]+)[ \t]*=[ \t]*(?:\\relative\s*([a-z]+[',]*)?\s*)?(\{)", text, re.M):
        name, ref, i = m.group(1), m.group(2), m.start(3)
        body = text[i + 1:block(text, i)]
        r = Reader(body, 28)
        if ref:
            t = Reader(ref, 0, False)
            n = NOTE.match(ref)
            if n:
                t.i = n.end()
                t.pitch(n)
                letter = ITALIAN.get(n.group("it")) or n.group("nl")
                r.ref = 7 * (3 + ref.count("'") - ref.count(",")) + "cdefgab".index(letter)
        x = re.match(r"^(X{0,3}(?:IX|IV|V?I{0,3}))([a-z].*)$", name)
        where, part = (x.group(1), x.group(2)) if x else ("", name)
        if "\\relative" in m.group(0):
            try:
                r.music()
            except (RecursionError, ValueError, IndexError, ZeroDivisionError):
                continue
            form = forms.get(where + "global") or forms.get("global") or {}
            out.append(dict(name=name, movement=where, part=re.sub(r"n$", "", part), notes=r.notes, bad=r.bad, length=r.at,
                            meters=r.meters or form.get("meters") or [], keys=r.keys or form.get("keys") or [], partial=r.partial or form.get("partial")))
        elif "global" in name.lower():
            try:
                r.music()
            except (RecursionError, ValueError, IndexError, ZeroDivisionError):
                continue
            forms[name] = dict(meters=r.meters, keys=r.keys, partial=r.partial)
    return [p for p in out if any("key" in n for n in p["notes"])]
