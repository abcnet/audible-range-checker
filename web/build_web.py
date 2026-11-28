"""Build the single-file web version from template.html + ../i18n/*.json + ../src/sounds/*.wav.

Usage:  python web/build_web.py
Output: AudibleRangeChecker.html (repository root)
"""
import base64
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..")
sys.path.insert(0, os.path.join(ROOT, "tools"))
from gen_strings import FALLBACK, WEB_LANGS  # noqa: E402  (the exe's languages and fallbacks, plus web-only ones)
import share_art  # noqa: E402  (QR code and faces for the share image)


def main():
    data = {}
    for code in WEB_LANGS:
        path = os.path.join(ROOT, "i18n", code + ".json")
        if os.path.exists(path):
            with open(path, encoding="utf-8") as f:
                data[code] = json.load(f)
    en = data["en"]
    langs = [{"code": c, "name": d.get("_name", c), "rtl": bool(d.get("_rtl"))} for c, d in data.items()]
    strings = {k: {c: d[k] for c, d in data.items() if isinstance(d.get(k), str)} for k in en if not k.startswith("_")}
    dump = lambda o: json.dumps(o, ensure_ascii=False, separators=(",", ":")).replace("</", "<\\/")  # noqa: E731
    with open(os.path.join(HERE, "template.html"), encoding="utf-8") as f:
        html = f.read()
    html = html.replace("/*__LANGS__*/", dump(langs)).replace("/*__STRINGS__*/", dump(strings))
    html = html.replace("/*__FALLBACK__*/", dump(FALLBACK))
    art = {"qr": ["".join(map(str, row)) for row in share_art.qr_matrix()], "faces": share_art.FACES}
    html = html.replace("/*__ART__*/", dump(art))
    for name in ("correct", "wrong"):
        with open(os.path.join(ROOT, "src", "sounds", name + ".wav"), "rb") as f:
            html = html.replace(f"/*__SFX_{name}__*/", base64.b64encode(f.read()).decode("ascii"))
    assert "/*__" not in html, "unfilled placeholder"
    dst = os.path.join(ROOT, "AudibleRangeChecker.html")
    with open(dst, "w", encoding="utf-8", newline="\n") as f:
        f.write(html)
    print(f"{len(strings)} strings x {len(langs)} languages -> {os.path.normpath(dst)}")


if __name__ == "__main__":
    main()
