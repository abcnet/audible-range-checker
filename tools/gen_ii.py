"""EXPERIMENTAL Nuosu (Standard Yi) strings, written as Yi pinyin and converted to Yi syllables.

Machine-made by Claude without a dictionary: technical terms are phonetic Chinese loans and grammar
is unchecked. Native speakers: fix the pinyin below, then run
    python tools/gen_ii.py i18n/experimental/ii.json

Yi is currently disabled. To re-enable it after review: move the file to i18n/ii.json and add "ii"
to LANGS in tools/gen_strings.py (the exe and web version already have the Yi font settings).
"""
import json, re, sys, unicodedata

OUT = sys.argv[1]
TOK = re.compile(r"<([^>]*)>")


def yi(m):
    return "".join(unicodedata.lookup("YI SYLLABLE " + s.upper()) for s in m.group(1).split())


def c(s):
    s = TOK.sub(yi, s)
    return s.replace(" .", "꓿").replace(" ,", "꓾")


R = {
  "_code": "ii",
  "_name": "ꆈꌠꉙ",
  "_rtl": False,
  "S_APPNAME": "<go pi lu jie cha>",
  "S_OKBTN": "OK",
  "M_FILE": "<vu jie>(&F)",
  "M_MKWAV": "<shy yi> WAVE <vu jie mu>(&S)...",
  "M_EXIT": "<tuo cu>(&X)",
  "M_SOUND": "<shy yi>(&S)",
  "M_VOLUME": "<yi lie>(&V)...",
  "M_AUTO": "<pi lu zy du bie>(&A)",
  "M_CONT": "<xie za pi lu> <lie su shy yi>(&C)",
  "M_NOISE": "<wu shy shu ju> <bo fa>（<za yi jie cha>）(&N)",
  "M_LANG": "<hxop>(&L)",
  "M_LANG_AUTO": "<zy du>（<xi tuo>）",
  "M_HELP": "<ba zhu>(&H)",
  "M_USAGE": "<yo fa>(&U)",
  "M_ABOUT": "<go pi lu jie cha>(&A)...",
  "G_CUR": "<xie za pi lu>",
  "G_MANUAL": "<sho du> <pi lu di>",
  "G_CHECK": "<go jie cha>",
  "B_START": "<jie cha kie shy>",
  "G_COUNT": "<nyi shy yi ke hxe cy go>?",
  "B_DK": "<ap sse>!",
  "G_MAX": "<go zuo ga pi lu>",
  "G_RATE": "<de lu>",
  "B_RESET": "<cuo xi kie shy>(&C)",
  "B_EXIT": "<tuo cu>(&X)",
  "T_SETF": "<pi lu> %d Hz <di> .",
  "T_UP": "<pi lu> %d Hz <sy ga> .\n\n<jie pa>: [%ls]",
  "T_DN": "<pi lu> %d Hz <jie di> .\n\n<jie pa>: [%ls]",
  "T_START": "<xie za pi lu> <jie cha kie shy> .\n\n<jie pa>: [+] , [Enter] <huo> [Space]",
  "T_ANS1": "<shy yi> 1 <cy go> , <a> .\n\n<jie pa>: [1]",
  "T_ANSN": "<shy yi> %d <cy go> , <a> .\n\n<jie pa>: [%d]",
  "T_DK": "<shy yi> <ke hxe cy> <ap sse> , <a> .\n\n<jie pa>: [0] <huo> [-]",
  "T_RESET": "<jie guo qi cu> , <cuo xi kie shy> .\n\n<jie pa>: [Home]",
  "T_EXIT": "%ls <tuo cu> .\n\n<jie pa>: [Esc]",
  "ST_READY": "「<jie cha kie shy>」(Enter / Space / +) <a> .",
  "ST_PLAYING": "%d Hz <bo fa>… <xi xi go> .",
  "ST_ASK": "<ke hxe cy go>? 1-5 <a> (0 = <ap sse>) .",
  "ST_CORRECT": "<de>! %d Hz <nyi go> .",
  "ST_WRONG": "<ap de>: %d Hz（<de li> %d <cy>） .",
  "ST_CONT": "%d Hz <lie su shy yi> <bo fa> .",
  "ST_NOISE": "<wu shy shu ju> <bo fa>（<za yi go>）…",
  "A_TITLE": "<de li>…",
  "A_MSG": "<ap de>! <shy yi> %d <cy> .",
  "A_GRP": "<bo fa> <shy yi>",
  "A_LEGEND": "○: <shy yi> (200 ms), ＿: <wu shy> (200 ms)",
  "A_REPLAY": "<cuo bo>(&R)",
  "V_TITLE": "<la ba yi lie>",
  "V_GRP": "<la ba yi lie tie>",
  "V_INFO": "<go jie cha> <kie shy> <cie> , <la ba> <huo> <e ji> <yi lie tie> .",
  "V_CUR": "<xie za yi lie>",
  "V_WARN": "<yi lie> <ga> <ta mu> .",
  "V_PLAY": "<shy yi bo fa>(&P)",
  "V_DONE": "<wa che>(&E)",
  "W_TITLE": "<shy yi> WAVE <vu jie mu>",
  "W_FREQ": "<pi lu>",
  "W_FADE": "<jie ru> / <jie cu>",
  "W_PREVIEW": "<shy go>(&P)",
  "W_CREATE": "WAVE <vu jie mu>(&C)...",
  "W_CLOSE": "<guo bi>(&X)",
  "W_ERRFREQ": "<pi lu> <cy> WAVE <vu jie mu ap kut> .\n1 ~ 23999 Hz <shu ru> .",
  "W_FILTER": "WAVE <vu jie> (PCM, mono, 16-bit, 48 kHz, 2 s)|*.wav|<qie bu vu jie> (*.*)|*.*|",
  "W_ERROPEN": "<vu jie> <da kie ap kut> .",
  "W_SAVED": "<ba cu>:\n%ls",
  "H_USAGE": (
    "[<yo fa>]\n"
    "1. <shy yi> > <yi lie> <yi lie tie> (<yi lie> <ga> <ta mu>) .\n"
    "2. 「<sho du> <pi lu di>」 <a> <huo> <jie pa> , <pi lu> <xuo> .\n"
    "3. 「<jie cha kie shy>」 <a> . 2.6 s <ne> , <shy yi> (200 ms) 1-5 <cy> <bo fa> .\n"
    "4. <go> <cy> (1-5) <a> . <ap sse> 「<ap sse>!」 <a> .\n"
    "5. <de> <zuo ga pi lu> 「<go zuo ga pi lu>」 <ne> <xie shy> .\n"
    "\n"
    "「<pi lu zy du bie>」: <de> → <pi lu sy ga> ; <ap de> → <ho tuo> , <bu su> <xie> (1000 -> 100 -> 10 Hz) .\n"
    "\n"
    "[<jie pa>]\n"
    "Page Up / Page Down: +/-1000 Hz\n"
    "↑ / ↓: +/-100 Hz\n"
    "→ / ←: +/-10 Hz\n"
    "Enter / Space / +: <jie cha kie shy>\n"
    "1-5: <cy>    0 / -: <ap sse>\n"
    "Home: <cuo xi kie shy>    Esc: <tuo cu>"
  ),
  "H_ABOUT": (
    "%ls  ver %ls (Unicode)\n"
    "\n"
    "<duo hxop> Unicode <cuo xi shy xie> .\n"
    "\n"
    "<yuo bba>: 可聴周波数域チェッカ ver 1.010\n"
    "Copyright (C) 2006 MASUDA Yoshihiro\n"
    "http://masudayoshihiro.jp/\n"
    "\n"
    "<shy yi> (<de> / <ap de>) <li> <yuo bba cie> <ne> <ji la> , <ba qie> <yuo zuo zhe> <ddi> .\n"
    "<cy li> <ap guo fa> <cuo xi shy xie> <ddi> , <yuo zuo zhe> <guo xi> <ap mu> ."
  ),
  "S_TRANSLATION": "<nuo su hxop> <fa yi>: Claude (Anthropic AI) . <zy be hxop> UI © MASUDA Yoshihiro .",
  "W_MACKEYS": "\n\n[Mac] Page Up = fn+↑, Page Down = fn+↓, Home = fn+←",
  "W_WEBNOTE": "\n\n（Web <ba>: macOS / Windows / iOS <lu la qi> <ne> <mu> .）",
}

D = {k: (c(v) if isinstance(v, str) else v) for k, v in R.items()}
with open(OUT, "w", encoding="utf-8", newline="\n") as f:
    f.write(json.dumps(D, ensure_ascii=False, indent=2) + "\n")
