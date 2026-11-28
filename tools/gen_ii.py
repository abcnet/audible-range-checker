"""EXPERIMENTAL Nuosu (Standard Yi) strings, written as Yi pinyin and converted to Yi syllables.

EXPERIMENTAL: machine-made by Claude without a dictionary: technical terms are phonetic Chinese loans and grammar
is unchecked. Native speakers: fix the pinyin below, then run
    python tools/gen_ii.py i18n/ii.json

Uncertain terms (mostly phonetic Chinese loans) are followed by their Chinese meaning in
parentheses, e.g. ꀺꇐ(频率), the first time they occur in each string (see GLOSS). Remove an
entry from GLOSS once a native speaker has confirmed or replaced that term.
"""
import json, re, sys, unicodedata

OUT = sys.argv[1]
TOK = re.compile(r"<([^>]*)>")


# Uncertain terms: pinyin -> Chinese meaning shown after the Yi spelling.
GLOSS = {
    "shy yi": "声音", "jie pa": "键盘", "bo fa": "播放", "pi lu": "频率", "jie cha": "检查",
    "kie shy": "开始", "tuo cu": "退出", "yi lie": "音量", "yi lie tie": "音量调整", "vu jie": "文件",
    "zy du bie": "自动改变", "zy du": "自动", "lie su": "连续", "wu shy": "无声", "shu ju": "数据",
    "za yi": "杂音", "xi tuo": "系统", "ba zhu": "帮助", "yo fa": "用法", "sho du": "手动",
    "xie za": "现在", "cuo xi": "重新", "cuo xi shy xie": "重新实现", "de lu": "正确率",
    "de li": "正确答案", "sy ga": "升高", "jie di": "降低", "jie guo qi cu": "清除", "xi xi": "仔细",
    "cuo bo": "重播", "la ba": "喇叭", "e ji": "耳机", "wa che": "完成", "jie ru": "渐入",
    "jie cu": "渐出", "guo bi": "关闭", "shu ru": "输入", "ba cu": "保存", "fa yi": "翻译",
    "lu la qi": "浏览器", "zuo ga": "最高", "yuo zuo zhe": "原作者", "yuo bba": "原版",
    "xie shy": "显示", "yi bo": "一般", "kuo": "岁", "yi xie": "以下",
    "fa xie": "分享", "jie guo": "结果", "tu pie": "图片", "fu zhy": "复制", "yi sha": "以上", "sa ma": "扫码",
    "go jie cha": "听力检查", "ca ko": "仅供参考", "xy ze": "选择", "mi": "名字", "nga": "我", "qie bu": "全部", "da kie": "打开", "duo hxop": "多语言",
    # whole phrases, glossed once instead of word by word
    "cuo xi kie shy": "重新开始", "xie za yi lie": "音量", "shy yi bo fa": "播放声音", "xie za pi lu": "当前频率",
    "jie cha kie shy": "开始检查", "pi lu zy du bie": "自动改变频率", "lie su shy yi": "连续音",
    "wu shy shu ju": "无声数据", "go zuo ga pi lu": "最高可听频率", "go pi lu jie cha": "可听频率检查",
    "cuo xi shy xie": "重新实现",
}
_GLOSS = sorted(((k.split(), v) for k, v in GLOSS.items()), key=lambda kv: -len(kv[0]))


def syl(s):
    return unicodedata.lookup("YI SYLLABLE " + s.upper())


def c(s):
    seen = set()

    def yi(m):
        words, out, i = m.group(1).split(), "", 0
        while i < len(words):
            for key, zh in _GLOSS:
                if words[i:i + len(key)] == key:
                    out += "".join(map(syl, key))
                    if zh not in seen:
                        seen.add(zh)
                        out += "(" + zh + ")"
                    i += len(key)
                    break
            else:
                out += syl(words[i])
                i += 1
        return out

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
  "M_NOISE": "<wu shy shu ju> <bo fa>(<za yi jie cha>)(&N)",
  "M_LANG": "<hxop>(&L)",
  "M_LANG_AUTO": "<zy du>(<xi tuo>)",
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
  "G_AGE": "<yi bo> %d <kuo> <yi xie> <nyi go> .",
  "G_AGEALL": "<yi bo> <qie bu> <kuo> <nyi go> .",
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
  "ST_WRONG": "<ap de>: %d Hz(<de li> %d <cy>) .",
  "ST_CONT": "%d Hz <lie su shy yi> <bo fa> .",
  "ST_NOISE": "<wu shy shu ju> <bo fa>(<za yi go>)…",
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
  "V_HEADPHONES": "<e ji> <mu> .(手机、平板和笔记本电脑的内置扬声器会使高频失真，请使用耳机。)",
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
    "https://web.archive.org/web/2007/http://masudayoshihiro.jp/software/mamimi.php\n"
    "\n"
    "<shy yi> (<de> / <ap de>) <li> <yuo bba cie> <ne> <ji la> , <ba qie> <yuo zuo zhe> <ddi> .\n"
    "<cy li> <ap guo fa> <cuo xi shy xie> <ddi> , <yuo zuo zhe> <guo xi> <ap mu> ."
  ),
  "S_TRANSLATION": "<nuo su hxop> <fa yi>: Claude (Anthropic AI) . <zy be hxop> UI © MASUDA Yoshihiro .",
  "W_MACKEYS": "\n\n[Mac] Page Up = fn+↑, Page Down = fn+↓, Home = fn+←",
  "W_WEBNOTE": "\n\n(Web <ba>: macOS / Windows / iOS <lu la qi> <ne> <mu> .)",
  "B_SHARE": "<fa xie>",
  "T_SHARE": "<jie guo> <tu pie> <fa xie> .",
  "SH_TITLE": "<jie guo> <fa xie>",
  "SH_NICK": "<mi> (<zy du> <xy ze>)",
  "SH_SAVE": "<tu pie> <ba cu>",
  "SH_COPY": "<tu pie> <fu zhy>",
  "SH_COPIED": "<tu pie> <fu zhy> <wa che> .",
  "SH_MYAGE": "<nga> <go> <kuo>",
  "SH_AGE": "%d–%d <kuo>",
  "SH_AGEU": "%d <kuo> <yi xie>",
  "SH_AGEO": "%d <kuo> <yi sha>",
  "SH_SCAN": "<sa ma> <go jie cha>",
  "SH_ASK": "<nyi> <go zuo ga pi lu> ?",
  "SH_NOTE": "<ca ko> .",
  "SH_FILTER": "PNG <tu pie> (*.png)|*.png|",
}

D = {k: (c(v) if isinstance(v, str) else v) for k, v in R.items()}
with open(OUT, "w", encoding="utf-8", newline="\n") as f:
    f.write(json.dumps(D, ensure_ascii=False, indent=2) + "\n")
