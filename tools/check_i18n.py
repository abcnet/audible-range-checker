"""Validate i18n/*.json against i18n/en.json.

Checks: same keys, same printf placeholders in the same order, same number of
'&' mnemonics and '|' filter separators, and length limits for button labels.
Usage: python tools/check_i18n.py [lang ...]     (exit code 1 on errors)
"""
import glob
import json
import os
import re
import sys
import unicodedata

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
PH = re.compile(r"%(?:ls|d|%)")

# Max visible characters (without "&" / "(&X)") for labels on fixed-width controls.
# East Asian wide/full-width characters (CJK, Hangul, kana) count as 2.
LIMITS = {
    "B_START": 40, "B_DK": 15, "B_RESET": 22, "B_EXIT": 12,
    "V_PLAY": 28, "V_DONE": 28, "A_REPLAY": 18, "S_OKBTN": 10,
    "W_FREQ": 12, "W_FADE": 30, "W_PREVIEW": 18, "W_CREATE": 30, "W_CLOSE": 14,
    "G_CUR": 30, "G_MANUAL": 36, "G_MAX": 34, "G_RATE": 34, "G_COUNT": 60, "G_CHECK": 60,
    "V_CUR": 18, "ST_READY": 70, "ST_PLAYING": 70, "ST_ASK": 70, "ST_CORRECT": 70,
    "ST_WRONG": 70, "ST_CONT": 70, "ST_NOISE": 70,
}


def width(s):
    s = re.sub(r"\s*\(&.\)", "", s).replace("&", "")
    return sum(2 if unicodedata.east_asian_width(c) in "WF" else 0 if unicodedata.combining(c) else 1 for c in s)


def load(code):
    with open(os.path.join(ROOT, "i18n", code + ".json"), encoding="utf-8") as f:
        return json.load(f)


def check(code, en):
    errs, warns = [], []
    try:
        d = load(code)
    except Exception as e:  # noqa: BLE001
        return [f"cannot parse: {e}"], []
    keys_en = {k for k in en if not k.startswith("_")}
    keys = {k for k in d if not k.startswith("_")}
    for k in sorted(keys_en - keys):
        errs.append(f"missing key {k}")
    for k in sorted(keys - keys_en):
        errs.append(f"unknown key {k}")
    for meta in ("_code", "_name", "_rtl"):
        if meta not in d:
            errs.append(f"missing {meta}")
    if d.get("_code") != code:
        errs.append(f"_code is {d.get('_code')!r}, file is {code!r}")
    for k in sorted(keys & keys_en):
        v, e = d[k], en[k]
        if not isinstance(v, str) or not v.strip():
            errs.append(f"{k}: empty or not a string")
            continue
        if PH.findall(v) != PH.findall(e):
            errs.append(f"{k}: placeholders {PH.findall(v)} != en {PH.findall(e)}")
        if v.count("&") != e.count("&"):
            errs.append(f"{k}: {v.count('&')} '&' mnemonics, en has {e.count('&')}")
        if v.count("|") != e.count("|"):
            errs.append(f"{k}: {v.count('|')} '|' separators, en has {e.count('|')}")
        if k in LIMITS and width(v) > LIMITS[k]:
            warns.append(f"{k}: width {width(v)} > {LIMITS[k]}: {v!r}")
    for must in ("可聴周波数域チェッカ ver 1.010", "Copyright (C) 2006 MASUDA Yoshihiro", "https://web.archive.org/web/2007/http://masudayoshihiro.jp/software/mamimi.php"):
        if must not in d.get("H_ABOUT", ""):
            errs.append(f"H_ABOUT must contain {must!r} verbatim")
    for must in ("Claude", "Anthropic", "MASUDA Yoshihiro"):
        if must not in d.get("S_TRANSLATION", ""):
            errs.append(f"S_TRANSLATION must contain {must!r} verbatim")
    return errs, warns


def main():
    en = load("en")
    codes = sys.argv[1:] or sorted(os.path.basename(p)[:-5] for p in glob.glob(os.path.join(ROOT, "i18n", "*.json")))
    bad = False
    for code in codes:
        errs, warns = check(code, en)
        status = "OK" if not errs else "FAIL"
        print(f"[{status}] {code}  ({len(errs)} errors, {len(warns)} warnings)")
        for m in errs:
            print("   error:", m)
        for m in warns:
            print("   warn: ", m)
        bad |= bool(errs)
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
