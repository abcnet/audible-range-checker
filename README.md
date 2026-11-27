# Audible Frequency Range Checker

Find the highest frequency you can still hear. This is a Unicode, multilingual remake of the Japanese freeware **可聴周波数域チェッカ** ("Audible Frequency Range Checker") ver 1.010 by MASUDA Yoshihiro (2006). It ships in two versions that behave the same:

- a native **Windows** program (`AudibleRangeChecker.exe`, a single file that needs no installation; download it from [Releases](https://github.com/abcnet/audible-range-checker/releases))
- a single-file **web version** (`AudibleRangeChecker.html`) that runs offline in any modern browser on **macOS, iOS / iPadOS, Windows, Linux and Android**

**▶ Run the web version online: <https://abcnet.github.io/audible-range-checker/>**, or download `AudibleRangeChecker.html` and open it locally.

![Windows version](docs/screenshot-windows.png)

The original program stored its Japanese text in Shift-JIS, so it showed garbled text (mojibake) on any system whose non-Unicode code page isn't Japanese, including Windows set to "Beta: Use Unicode UTF-8". This version is Unicode throughout and works the same under any system locale.

## Features

- **Hearing check:** a short 200 ms tone sounds 1–5 times at random positions in a fixed 2.6 s window, and you answer how many times you heard it. Because the window length is fixed, its duration gives nothing away.
- **Click-free tones:** every tone fades in and out over 10 ms. Without this, the click at the start and end of a tone can be heard even when the tone itself cannot.
- **Auto-change frequency:** a correct answer raises the frequency. A wrong answer steps back and makes the step smaller (1000 → 100 → 10 Hz). Highest audible frequency and accuracy are tracked.
- **Manual frequency:** buttons and keys for 8 kHz, 16 kHz, ±1 kHz, ±100 Hz and ±10 Hz.
- **Correct / wrong sound effects:** taken unchanged from the original program (see [Copyright](#copyright-and-license)).
- **Pattern display:** after a wrong answer it shows the pattern that was played (○ tone, ＿ silence), with a replay button.
- **Speaker volume:** a calibration dialog with a sample tone, plus a continuous-tone mode and a "silent data" mode for checking for hiss or noise.
- **Save a tone as a WAVE file:** 48 kHz, mono, 16-bit, 2 s, with optional fade in / out.
- **71 languages:** switched automatically from the system or browser language, or by hand from the *Language* menu (the web version also has a 🌐 selector). The 10 right-to-left languages (ئۇيغۇرچە, قازاق ٴتىلى (توتە جازۋ), قىرعىزچا (اراب جازۇۇسۇ), العربية, עברית, فارسی, دری, پښتو, کوردیی ناوەندی, اردو) use a fully mirrored layout.

| Code | Language | Code | Language | Code | Language |
|---|---|---|---|---|---|
| `en` | English | `hu` | Magyar | `my` | မြန်မာ |
| `zh-Hans` | 简体中文 | `ro` | Română | `id` | Bahasa Indonesia |
| `zh-Hant` | 繁體中文 | `el` | Ελληνικά | `ms` | Bahasa Melayu |
| `ja` | 日本語 | `ru` | Русский | `fil` | Filipino |
| `ko` | 한국어 | `uk` | Українська | `hi` | हिन्दी |
| `de` | Deutsch | `bg` | Български | `mr` | मराठी |
| `fr` | Français | `tr` | Türkçe | `ne` | नेपाली |
| `es` | Español | `az` | Azərbaycanca | `pa` | ਪੰਜਾਬੀ |
| `ca` | Català | `kmr` | Kurmancî | `gu` | ગુજરાતી |
| `pt` | Português (Brasil) | `ka` | ქართული | `bn` | বাংলা |
| `pt-PT` | Português (Portugal) | `hy` | Հայերեն | `as` | অসমীয়া |
| `it` | Italiano | `sw` | Kiswahili | `ta` | தமிழ் |
| `nl` | Nederlands | `ha` | Hausa | `te` | తెలుగు |
| `sv` | Svenska | `am` | አማርኛ | `kn` | ಕನ್ನಡ |
| `nb` | Norsk bokmål | `mn` | Монгол | `ml` | മലയാളം |
| `da` | Dansk | `bo` | བོད་ཡིག | `si` | සිංහල |
| `fi` | Suomi | `ug` | ئۇيغۇرچە (RTL) | `ar` | العربية (RTL) |
| `et` | Eesti | `kk` | Қазақ тілі (кирилл) | `he` | עברית (RTL) |
| `lv` | Latviešu | `kk-Arab` | قازاق ٴتىلى (توتە جازۋ) (RTL) | `fa` | فارسی (RTL) |
| `lt` | Lietuvių | `ky-Arab` | قىرعىزچا (اراب جازۇۇسۇ) (RTL) | `fa-AF` | دری (RTL) |
| `pl` | Polski | `uz` | Oʻzbekcha | `ps` | پښتو (RTL) |
| `cs` | Čeština | `vi` | Tiếng Việt | `ckb` | کوردیی ناوەندی (RTL) |
| `sk` | Slovenčina | `th` | ไทย | `ur` | اردو (RTL) |
| `hr` | Hrvatski | `km` | ខ្មែរ |  |  |

**Yi (Nuosu) is not included:** a draft exists in `i18n/experimental/ii.json`, but it was machine-written without a dictionary (technical terms are phonetic Chinese loans) and is not good enough to ship. Its source is the pinyin in `tools/gen_ii.py`; a native Nuosu speaker who corrects it can re-enable it as described there.

Traditional (vertical) Mongolian script is not supported yet: Win32 controls cannot lay out vertical text, so it would need a custom-drawn UI.

## Usage

1. Adjust the volume first (*Sound → Volume*). **Start low.** High-frequency tones at high volume can damage your hearing and your speakers.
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
