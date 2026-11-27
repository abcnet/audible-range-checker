# Audible Frequency Range Checker

Find the highest frequency you can still hear. This is a Unicode, multilingual remake of the Japanese freeware **可聴周波数域チェッカ** ("Audible Frequency Range Checker") ver 1.010 by MASUDA Yoshihiro (2006). It ships in two versions that behave the same:

- a native **Windows** program (`AudibleRangeChecker.exe`, a single file that needs no installation; download it from [Releases](https://github.com/abcnet/audible-range-checker/releases))
- a single-file **web version** (`AudibleRangeChecker.html`) that runs offline in any modern browser on **macOS, iOS / iPadOS, Windows, Linux and Android**

**▶ Run the web version online: <https://abcnet.github.io/audible-range-checker/>**, or download `AudibleRangeChecker.html` and open it locally.

![Windows version](docs/screenshot-windows.png)

The original program stored its Japanese text in Shift-JIS, so it showed garbled text (mojibake) on any system whose non-Unicode code page isn't Japanese, including Windows set to "Beta: Use Unicode UTF-8". This version is Unicode throughout and works the same under any system locale.

## Features

- **Hearing check:** a short 200 ms tone sounds 1–5 times at random positions in a fixed 2.6 s window, and you answer how many times you heard it. Because the window length is fixed, its duration gives nothing away. Each check is played as **one continuous clip** with 1 s of silence before and after the tone window, so the audio output is already running steadily when the first tone starts (the web version also keeps the output stream alive between checks), avoiding start-up pops on phones.
- **Click-free tones:** every tone fades in and out over 40 ms. Abrupt starts and stops produce clicks or low "thumps" (especially on small phone speakers) that can be heard even when the tone itself cannot.
- **Auto-change frequency:** a correct answer raises the frequency. A wrong answer steps back and makes the step smaller (1000 → 100 → 10 Hz). Highest audible frequency and accuracy are tracked.
- **Manual frequency:** buttons and keys for 8 kHz, 16 kHz, ±1 kHz, ±100 Hz and ±10 Hz.
- **Correct / wrong sound effects:** taken unchanged from the original program (see [Copyright](#copyright-and-license)).
- **Pattern display:** after a wrong answer it shows the pattern that was played (○ tone, ＿ silence), with a replay button.
- **Speaker volume:** a calibration dialog with a sample tone, plus a continuous-tone mode and a "silent data" mode for checking for hiss or noise.
- **Save a tone as a WAVE file:** 48 kHz, mono, 16-bit, 2 s, with optional fade in / out.
- **72 languages:** switched automatically from the system or browser language, or by hand from the *Language* menu (the web version also has a 🌐 selector). The 10 right-to-left languages (ئۇيغۇرچە, قازاق ٴتىلى (توتە جازۋ), قىرعىزچا (اراب جازۇۇسۇ), العربية, עברית, فارسی, دری, پښتو, کوردیی ناوەندی, اردو) use a fully mirrored layout.

| Code | Language | Code | Language | Code | Language |
|---|---|---|---|---|---|
| `en` | English | `hu` | Magyar | `km` | ខ្មែរ |
| `zh-Hans` | 简体中文 | `ro` | Română | `my` | မြန်မာ |
| `zh-Hant` | 繁體中文 | `el` | Ελληνικά | `id` | Bahasa Indonesia |
| `ja` | 日本語 | `ru` | Русский | `ms` | Bahasa Melayu |
| `ko` | 한국어 | `uk` | Українська | `fil` | Filipino |
| `de` | Deutsch | `bg` | Български | `hi` | हिन्दी |
| `fr` | Français | `tr` | Türkçe | `mr` | मराठी |
| `es` | Español | `az` | Azərbaycanca | `ne` | नेपाली |
| `ca` | Català | `kmr` | Kurmancî | `pa` | ਪੰਜਾਬੀ |
| `pt` | Português (Brasil) | `ka` | ქართული | `gu` | ગુજરાતી |
| `pt-PT` | Português (Portugal) | `hy` | Հայերեն | `bn` | বাংলা |
| `it` | Italiano | `sw` | Kiswahili | `as` | অসমীয়া |
| `nl` | Nederlands | `ha` | Hausa | `ta` | தமிழ் |
| `sv` | Svenska | `am` | አማርኛ | `te` | తెలుగు |
| `nb` | Norsk bokmål | `mn` | Монгол | `kn` | ಕನ್ನಡ |
| `da` | Dansk | `bo` | བོད་ཡིག | `ml` | മലയാളം |
| `fi` | Suomi | `ii` | ꆈꌠꉙ ⚠️ experimental | `si` | සිංහල |
| `et` | Eesti | `ug` | ئۇيغۇرچە (RTL) | `ar` | العربية (RTL) |
| `lv` | Latviešu | `kk` | Қазақ тілі (кирилл) | `he` | עברית (RTL) |
| `lt` | Lietuvių | `kk-Arab` | قازاق ٴتىلى (توتە جازۋ) (RTL) | `fa` | فارسی (RTL) |
| `pl` | Polski | `ky-Arab` | قىرعىزچا (اراب جازۇۇسۇ) (RTL) | `fa-AF` | دری (RTL) |
| `cs` | Čeština | `uz` | Oʻzbekcha | `ps` | پښتو (RTL) |
| `sk` | Slovenčina | `vi` | Tiếng Việt | `ckb` | کوردیی ناوەندی (RTL) |
| `hr` | Hrvatski | `th` | ไทย | `ur` | اردو (RTL) |

⚠️ **Yi (`ii`) is experimental:** it was machine-written without a dictionary, so uncertain terms (mostly phonetic Chinese loans) are followed by their Chinese meaning in parentheses, e.g. ꀺꇐ（频率）. A native Nuosu speaker can correct the pinyin in `tools/gen_ii.py` and regenerate `i18n/ii.json`.

Traditional (vertical) Mongolian script is not supported yet: Win32 controls cannot lay out vertical text, so it would need a custom-drawn UI.

## Usage

1. Adjust the volume first (*Sound → Volume*). **Start low.** High-frequency tones at high volume can damage your hearing and your speakers.
   **Use headphones**: the built-in speakers of phones, tablets and laptops distort high frequencies, which can make you "hear" tones that you actually cannot (results above about 15 kHz are unreliable on them).
2. Choose a frequency, then press **Start check** (or Enter / Space / +).
3. Press the number of tones you heard (1–5), or **Don't know!** (0 / -).

| Key | Action |
|---|---|
| Page Up / Page Down | ±1000 Hz |
| ↑ / ↓ | ±100 Hz |
| → / ← | ±10 Hz |
| Enter / Space / + | Start check |
| 1–5 | Answer |
| 0 / - | Don't know |
| Home | Start over |
| Esc | Exit (Windows) / stop sound (web) |

On a Mac keyboard use fn+↑ for Page Up, fn+↓ for Page Down and fn+← for Home.

The result depends heavily on your speakers or headphones, sound card and volume, so treat it as a rough reference. **This is not a medical device.**

The highest testable frequency is just under half the audio device's sample rate: 23 990 Hz at 48 kHz. In the browser, a device running at 44.1 kHz tops out at about 22 040 Hz.

### Settings

- **Windows:** stored in `HKEY_CURRENT_USER\Software\AudibleRangeChecker` (language, volume, auto-change).
- **Web:** stored in the browser's `localStorage`.

## Building

Both versions are built from the same text and sounds:

```
i18n/*.json          UI strings, one file per language (single source for both versions)
src/sounds/*.wav     correct / wrong sound effects
src/                 Windows version (C++17, Win32 API, no other dependencies)
web/template.html    web version (HTML + JavaScript, Web Audio)
tools/               string validator and code generator
```

Requirements: **Python 3** and, for the Windows version, **MinGW-w64** (g++ and windres on `PATH`).

```bat
:: Windows version -> AudibleRangeChecker.exe
src\build.bat

:: Web version -> AudibleRangeChecker.html
python web\build_web.py
```

`build.bat` first runs `tools/check_i18n.py` (validates every language file), then `tools/gen_strings.py` (generates `src/strings_gen.h`), then compiles.

### Adding or fixing a language

1. Copy `i18n/en.json` to `i18n/<code>.json` and translate every value. Set `_code`, `_name` (the language's own name for itself) and `_rtl`.
2. Keep `printf` placeholders (`%d`, `%ls`, `%%`) **in the same order**, the same number of `&` mnemonics, and the credit lines in `H_ABOUT`. Update `S_TRANSLATION` (the translator credit shown in About).
3. Add the code to `LANGS` in `tools/gen_strings.py`.
4. Run `python tools/check_i18n.py <code>` until it reports `OK`, then rebuild both versions.

## Copyright and license

**Original software:** 可聴周波数域チェッカ ver 1.010, Copyright (C) 2006 MASUDA Yoshihiro — <http://masudayoshihiro.jp/>. This project is an **unofficial** reimplementation. It is not affiliated with or endorsed by the original author, and it contains none of the original program code.

**Sound effects:** `src/sounds/correct.wav` and `src/sounds/wrong.wav`, also embedded in both builds, were extracted unchanged from the original program. **Their copyright belongs to the original author, MASUDA Yoshihiro.** They are **not** covered by this project's license; see [NOTICE](NOTICE). If you are the author and want them removed, please open an issue and they will be replaced.

**Translations:**

- **Japanese** (`i18n/ja.json`): based on the original program's UI text. **Copyright belongs to the original author, MASUDA Yoshihiro.** It is not covered by this project's license.
- **All other languages:** translated by **Claude** (Anthropic's AI). Except for the Japanese, they have not been reviewed by native speakers, so corrections are very welcome (edit `i18n/<code>.json` and open a pull request). The About box shows the same credit in every language.

**Everything else** (source code, translations other than Japanese, icon and documentation) is released under the [MIT License](LICENSE).
