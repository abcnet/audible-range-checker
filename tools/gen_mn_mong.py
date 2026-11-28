"""Generate i18n/mn-Mong.json (traditional Mongolian script, web version only) from a Latin transliteration.

Machine-written and unreviewed: a native reader can correct the transliteration in T below, then run
    python tools/gen_mn_mong.py

Transliteration: a e i o u O(ö) U(ü) n ng b p q g m l s x(š) t d c(č) j(ǰ) y r w f k z h
  _  -> U+202F narrow no-break space (before a case suffix)
  -a / -e at word end -> U+180E Mongolian vowel separator + vowel
  `...` -> copied literally (Latin words, Hz, key names, mnemonics)
"""
import json, os, re

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
MAP = {"a": "ᠠ", "e": "ᠡ", "i": "ᠢ", "o": "ᠣ", "u": "ᠤ", "O": "ᠥ", "U": "ᠦ", "n": "ᠨ", "ng": "ᠩ",
       "b": "ᠪ", "p": "ᠫ", "q": "ᠬ", "g": "ᠭ", "m": "ᠮ", "l": "ᠯ", "s": "ᠰ", "x": "ᠱ", "t": "ᠲ",
       "d": "ᠳ", "c": "ᠴ", "j": "ᠵ", "y": "ᠶ", "r": "ᠷ", "w": "ᠸ", "f": "ᠹ", "k": "ᠺ", "z": "ᠽ", "h": "ᠾ"}


def mong(src):
    out = []
    for i, part in enumerate(re.split(r"`([^`]*)`", src)):
        if i % 2:
            out.append(part)
            continue
        j = 0
        while j < len(part):
            ch, prev = part[j], part[j - 1] if j else ""
            nxt = part[j + 1] if j + 1 < len(part) else ""
            if part.startswith("%ls", j) or part.startswith("%d", j):
                n = 3 if part.startswith("%ls", j) else 2
                out.append(part[j:j + n]); j += n; continue
            if part.startswith("ng", j):
                out.append(MAP["ng"]); j += 2; continue
            if ch == "-" and prev.isascii() and prev.isalpha() and nxt in "ae" and nxt and \
                    not (j + 2 < len(part) and part[j + 2].isalpha()):
                out.append("\u180e"); j += 1; continue
            if ch == "_":
                out.append("\u202f")
            elif ch.isascii() and ch.isalpha():
                if ch not in MAP:
                    raise ValueError(f"unmapped letter {ch!r} in {src!r}")
                out.append(MAP[ch])
            elif ch == "," and prev.isascii() and (prev.isalpha() or prev == ")"):
                out.append("᠂")
            elif ch == "." and prev.isascii() and (prev.isalpha() or prev == ")"):
                out.append("᠃")
            else:
                out.append(ch)
            j += 1
    return "".join(out)


T = dict(
    S_APPNAME="sonosugdaqu dabtamji_yin qUriy-e_yi xalgagci",
    S_OKBTN="bolun-a",
    M_FILE="fayil`(&F)`",
    M_MKWAV="ayalgu_yi `WAVE` fayil bolgan qadagalaqu`(&S)...`",
    M_EXIT="garqu`(&X)`",
    M_SOUND="dagun`(&S)`",
    M_VOLUME="dagun_u qemjiy-e`(&V)...`",
    M_AUTO="dabtamji_yi Ober_iyen OgerecileqU`(&A)`",
    M_CONT="odo_yin dabtamji_bar tasural Ugei ayalgu toglagulqu`(&C)`",
    M_NOISE="cimege Ugei OgUgdel toglagulqu (xuugiyan xalgaqu)`(&N)`",
    M_LANG="qele`(&L)`",
    M_LANG_AUTO="Ober_iyen (sistem_Un daguu)",
    M_HELP="tusalamji`(&H)`",
    M_USAGE="qeregleqU arga`(&H)`",
    M_ABOUT="program_un tuqai`(&A)...`",
    G_CUR="odo_yin dabtamji",
    G_MANUAL="dabtamji_yi gar_iyar toqiragulqu",
    G_CHECK="sonosqul_un xalgalta",
    B_START="xalgalta eqileqU",
    G_COUNT="qedUn doqiy-a sonosugsan be?",
    B_DK="medeqU Ugei!",
    G_MAX="sonosugdaqu degedU dabtamji",
    G_RATE="jOb qarigulta",
    G_AGE="yerUngqei_ber %d nasun_aca dour-a sonosugdana",
    G_AGEALL="yerUngqei_ber bUqU nasun_du sonosugdana",
    B_RESET="daqin eqileqU`(&R)`",
    B_EXIT="garqu`(&X)`",
    T_SETF="dabtamji_yi %d `Hz` bolgaqu.",
    T_UP="dabtamji_yi %d `Hz` nemegUlqU.\n\ntobcilagur: [%ls]",
    T_DN="dabtamji_yi %d `Hz` bagasqaqu.\n\ntobcilagur: [%ls]",
    T_START="UjegUlUgsen dabtamji_bar xalgalta eqileqU.\n\ntobcilagur: [+], [`Enter`] esebel [`Space`]",
    T_ANS1="doqiy-a gagca udag-a dagugarbal egUni darun-a uu.\n\ntobcilagur: [1]",
    T_ANSN="doqiy-a %d udag-a dagugarbal egUni darun-a uu.\n\ntobcilagur: [%d]",
    T_DK="qedUn udag-a dagugarugsan_i medeqU Ugei bol egUni darun-a uu.\n\ntobcilagur: [0] esebel [-]",
    T_RESET="Ur-e dUng_i arilgaju eqin baidal_dur bucaqu.\n\ntobcilagur: [`Home`]",
    T_EXIT="«%ls» program_aca garqu.\n\ntobcilagur: [`Esc`]",
    ST_READY="eqileqU_yin tula «xalgalta eqileqU» (`Enter` / `Space` / +) darun-a uu.",
    ST_PLAYING="%d `Hz` toglagulju bayin-a`...` angqarultai sonosorai.",
    ST_ASK="qedUn udag-a dagugarba? 1-5 darun-a uu (0 = medeqU Ugei).",
    ST_CORRECT="jOb! ta %d `Hz` sonosuju cidan-a.",
    ST_WRONG="%d `Hz` deger-e burugu (jOb qarigulta: %d).",
    ST_CONT="%d `Hz` tasural Ugei ayalgu toglagulju bayin-a.",
    ST_NOISE="cimege Ugei OgUgdel toglagulju bayin-a (xuugiyan sonosorai)`...`",
    A_TITLE="jOb qarigulta ni`...`",
    A_MSG="qaramsaltai! doqiy-a %d udag-a dagugarugsan.",
    A_GRP="saya toglagulugsan qeb mayig",
    A_LEGEND="○: ayalgu (200 `ms`), ＿: cimege Ugei (200 `ms`)",
    A_REPLAY="daqin toglagulqu`(&R)`",
    V_TITLE="cangg-a yarigur_un dagun_u qemjiy-e",
    V_GRP="cangg-a yarigur_un dagun_u qemjiy-e_yi toqiragulqu",
    V_INFO="sonosqul_un xalgalta_yin emUn-e cangg-a yarigur esebel ciqibci_degen toqiragulun dagun_u qemjiy-e_yi toqiragulun-a uu.",
    V_CUR="dagun_u qemjiy-e",
    V_WARN="dagun_u qemjiy-e_yi qetUrqei OndUr bolgaqu Ugei bayiqu_yi angqarun-a uu.",
    V_HEADPHONES="gar utasu, tablet, jOgebUri kompiyutir_un dotorqi cangg-a yarigur OndUr dabtamji_yi gajagudagulun-a. "
                 "itegeltei Ur-e dUng olqu_yin tula ciqibci qereglegerei.",
    V_PLAY="jixiy-e dagun toglagulqu`(&P)`",
    V_DONE="bolba`(&D)`",
    W_TITLE="ayalgu_yi `WAVE` fayil bolgan qadagalaqu",
    W_FREQ="dabtamji",
    W_FADE="agajim_iyar OsqU / baguraqu",
    W_PREVIEW="sonosuju UjeqU`(&P)`",
    W_CREATE="`WAVE` fayil UiledqU`(&C)...`",
    W_CLOSE="qagaqu`(&C)`",
    W_ERRFREQ="ene dabtamji_bar `WAVE` fayil UiledqU bolomji Ugei.\n1_ece 23999 `Hz` qUrtel-e utq-a orugulun-a uu.",
    W_FILTER="`WAVE` fayil (`PCM`, mono, 16 bit, 48 `kHz`, 2 `s`)`|*.wav|`bUqU fayil `(*.*)|*.*|`",
    W_ERROPEN="fayil_i biciqU_ber negejU cidagsan Ugei.",
    W_SAVED="qadagalaba:\n%ls",
    H_USAGE="[qeregleqU arga]\n"
            "1. eqileged dagun > dagun_u qemjiy-e_ber dagun_u qemjiy-e_yi toqiragulun-a uu (qetUrqei cangg-a bolgaju bolqu Ugei).\n"
            "2. «dabtamji_yi gar_iyar toqiragulqu» qeseg_Un tobcilagur esebel darugul_aca xalgaqu dabtamji_ban songgon-a uu.\n"
            "3. «xalgalta eqileqU»_yi darun-a uu. 2.6 `s` orcim_un dotor-a bogoni doqiy-a (200 `ms`) durabar 1_ece 5 udag-a dagugaran-a.\n"
            "4. sonosugsan doqiy-a_ban tog-a_yi (1-5) darun-a uu, esebel medeqU Ugei bol «medeqU Ugei!»_yi darun-a uu.\n"
            "5. jOb qarigulugsan qamug_un OndUr dabtamji «sonosugdaqu degedU dabtamji» qeseg_tUr qaragdan-a.\n\n"
            "«dabtamji_yi Ober_iyen OgerecileqU» asagaltai Ude jOb qarigulbal dabtamji Osun-e; burugu qarigulbal dabtamji bucaju "
            "alqum bagasun-a (1000 -> 500 -> 250 -> … -> 10 `Hz`).\n\n"
            "[tobcilagurud]\n`Page Up / Page Down`: +/-1000 `Hz`\n↑ / ↓: +/-100 `Hz`\n→ / ←: +/-10 `Hz`\n"
            "`Enter / Space` / +: xalgalta eqileqU\n1-5: qarigulta    0 / -: medeqU Ugei\n`Home`: daqin eqileqU    `Esc`: garqu",
    H_ABOUT="%ls  `ver` %ls (`Unicode`)\n\nolan qele_tei `Unicode` daqin qeregjigUlUlte.\n\n"
            "eqe qubilburi: `可聴周波数域チェッカ ver 1.010\nCopyright (C) 2006 MASUDA Yoshihiro\nhttps://web.archive.org/web/2007/http://masudayoshihiro.jp/software/mamimi.php`\n\n"
            "dagun_u effekt_i (jOb / burugu) eqe program_aca abugsan bOged joqiyagci_yin erke ni eqe joqiyagci_dur qamiyarun-a.\n"
            "ene bol eqe joqiyagci_tai qolbog-a Ugei, alban busu daqin qeregjigUlUlte bolai.",
    S_TRANSLATION="monggol orcigulg-a_yi `Claude` (`Anthropic`_un qimel oyun uqagan) qigsen. yapon UsUg © `MASUDA Yoshihiro`.",
    W_MACKEYS="\n\n[`Mac`] `Page Up = fn+`↑, `Page Down = fn+`↓, `Home = fn+`←",
    W_WEBNOTE="\n\n(sUljiy-e_yin qubilburi: `macOS`, `Windows`, `iOS`_un qOtUci_dUr ajillan-a)",
    # share dialog; uncertain words carry a Chinese gloss in plain brackets (full-width ones turn the wrong way in iOS Safari)
    B_SHARE="qubiyaldaqu",
    T_SHARE="Ur-e dUng_Un jiruq_i qubiyaldaqu_yin tulada Uiledkene `(生成结果图片)`.",
    SH_TITLE="Ur-e dUng_iyen qubiyaldaqu `(分享结果)`",
    SH_NICK="qoc-a nere `(昵称, 可选)`",
    SH_SAVE="jiruq qadagalaqu `(保存图片)`",
    SH_COPY="jiruq quulaqu `(复制图片)`",
    SH_COPIED="jiruq_i quulaba `(已复制)`.",
    SH_MYAGE="minu sonosqul_un nasu `(听力年龄)`",
    SH_AGE="%d–%d nasu",
    SH_AGEU="%d nasun_aca dour-a",
    SH_AGEO="%d ba tegUnece degegsi nasu",
    SH_SCAN="unsigulju sonosqul_iyen xalga `(扫码测听力)`",
    SH_ASK="ta yamar ondUr dagun sonosdag be? `(能听到多高?)`",
    SH_NOTE="jObqen lablaga, emnelge_yin onusi bisi `(仅供参考, 非医学诊断)`.",
    SH_FILTER="`PNG` jiruq `(*.png)|*.png|`",
)

en = json.load(open(os.path.join(ROOT, "i18n", "en.json"), encoding="utf-8"))
out = {"_code": "mn-Mong", "_name": mong("monggol bicig"), "_rtl": False,
       "_web_only": "Traditional Mongolian is vertical; the exe's Win32 controls cannot lay it out, so it is web-only."}
for k in en:
    if not k.startswith("_"):
        out[k] = mong(T.pop(k))
assert not T, list(T)
with open(os.path.join(ROOT, "i18n", "mn-Mong.json"), "w", encoding="utf-8", newline="\n") as f:
    json.dump(out, f, ensure_ascii=False, indent=2)
print(f"{len(en) - 3} strings -> {os.path.normpath(os.path.join(ROOT, 'i18n', 'mn-Mong.json'))}")
