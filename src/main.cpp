// Audible Frequency Range Checker - Unicode, multilingual (see i18n/*.json)
// Unofficial reimplementation of "可聴周波数域チェッカ ver 1.010" (C) 2006 MASUDA Yoshihiro.
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define _USE_MATH_DEFINES
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <mmsystem.h>
#include <gdiplus.h>
#define __STRSAFE__NO_INLINE
#include <strsafe.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <random>
#include <string>
#include <vector>
#include "resource.h"
#include "strings_gen.h"  // generated from i18n/*.json by tools/gen_strings.py
#include "share_gen.h"    // QR code and faces for the share image, generated from tools/share_art.py

#define APP_VERSION L"2.1"

// ---------------------------------------------------------------- strings
static int g_lang = 0;           // index into g_langs
static int g_langSetting = -1;   // -1 = automatic, otherwise index into g_langs
static inline const wchar_t* T(int id) { return g_str[id][g_lang]; }
static inline bool IsRtl() { return g_langs[g_lang].rtl; }
static int LangIndex(const wchar_t* code) {
    for (int i = 0; i < LANG_COUNT; i++)
        if (_wcsicmp(g_langs[i].code, code) == 0) return i;
    return -1;
}
static bool g_inInit = false;

// ---------------------------------------------------------------- state
static const int SR = 48000;
static const int FMIN = 10, FMAX = 23990, START_FREQ = 8000;
static const int SLOTS = 13, SLOT_MS = 200;
// Each check is ONE continuous clip: LEAD_MS of silence, the tone window, TAIL_MS of silence,
// so the output is already running steadily before the first tone and after the last one.
static const int LEAD_MS = 1000, TAIL_MS = 1000;
static const UINT_PTR TIMER_PLAY = 1, TIMER_NOISE = 2;
static const UINT WM_APP_STARTUP = WM_APP + 1;

static HINSTANCE g_hInst;
static HWND g_hMain, g_hTip;
static HFONT g_fUI, g_fBig, g_fMid;
static HICON g_iconBig, g_iconSmall;

static int g_freq = START_FREQ;
// Auto-change: climb in 1000 Hz steps (before anything is heard, go down in 1000 Hz steps). Once a
// frequency has failed above a correct one, bisect between the two (rounded to 10 Hz) until they are
// 10 Hz apart; then the failed one is retested. The pair comes from this round's answers each time, so
// changing the frequency by hand keeps what is already known (no 1000 Hz drop below a correct answer).
static int g_good = -1, g_ceil = INT_MAX;  // correct frequency, lowest failed frequency above it
static std::vector<int> g_oks, g_fails;    // frequencies answered rightly / wrongly this round
static void ResetSteps() { g_good = -1; g_ceil = INT_MAX; }
static void UpdateSteps(int f, bool ok) {
    if (ok) {
        g_good = f;
        g_ceil = INT_MAX;
        for (int x : g_fails) if (x > f) g_ceil = std::min(g_ceil, x);
    } else {
        g_ceil = f;
        g_good = -1;
        for (int x : g_oks) if (x < f) g_good = std::max(g_good, x);
    }
}
static int NextFreq(int f) {
    int n;
    if (g_good < 0) n = f - 1000;
    else if (g_ceil == INT_MAX) n = g_good + 1000;
    else {
        int half = (int)lround((g_ceil - g_good) / 20.0) * 10;
        n = (half >= 10 && g_good + half < g_ceil) ? g_good + half : g_ceil;
    }
    return std::max(FMIN, std::min(FMAX, n));
}
static int g_total = 0, g_correct = 0, g_maxHeard = -1;
static bool g_autoShared = false;    // the share dialog has opened by itself this round
static int g_volume = 50;
static bool g_auto = true, g_cont = false, g_waiting = false;
static int g_answerCount = 0;
static bool g_pattern[SLOTS];
static std::vector<short> g_patternPcm;
static int g_stId = -1, g_stA = 0, g_stB = 0;
static std::mt19937 g_rng;

// ---------------------------------------------------------------- settings
static const wchar_t* REG_KEY = L"Software\\AudibleRangeChecker";

static DWORD RegGet(HKEY k, const wchar_t* name, DWORD def) {
    DWORD v = 0, sz = sizeof(v), type = 0;
    if (RegQueryValueExW(k, name, NULL, &type, (BYTE*)&v, &sz) == ERROR_SUCCESS && type == REG_DWORD) return v;
    return def;
}
static void LoadSettings() {
    HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, REG_KEY, 0, KEY_READ, &k) != ERROR_SUCCESS) return;
    wchar_t code[32] = L"";
    DWORD sz = sizeof(code) - sizeof(wchar_t), type = 0;
    if (RegQueryValueExW(k, L"LanguageCode", NULL, &type, (BYTE*)code, &sz) == ERROR_SUCCESS && type == REG_SZ)
        g_langSetting = LangIndex(code);
    g_volume = (int)std::min<DWORD>(RegGet(k, L"Volume", 50), 100);
    g_auto = RegGet(k, L"AutoChange", 1) != 0;
    RegCloseKey(k);
}
static void SaveSettings() {
    HKEY k;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, REG_KEY, 0, NULL, 0, KEY_WRITE, NULL, &k, NULL) != ERROR_SUCCESS) return;
    DWORD v;
    const wchar_t* code = g_langSetting >= 0 ? g_langs[g_langSetting].code : L"";
    RegSetValueExW(k, L"LanguageCode", 0, REG_SZ, (const BYTE*)code, (DWORD)((wcslen(code) + 1) * sizeof(wchar_t)));
    RegDeleteValueW(k, L"Language");  // setting used by version 2.0
    v = g_volume;      RegSetValueExW(k, L"Volume", 0, REG_DWORD, (BYTE*)&v, sizeof(v));
    v = g_auto;        RegSetValueExW(k, L"AutoChange", 0, REG_DWORD, (BYTE*)&v, sizeof(v));
    RegCloseKey(k);
}

// Map a locale name such as "zh-TW", "pt-BR" or "de-DE" to one of our languages.
// Exact matches win; otherwise g_fallback picks a language the user can probably read; then English.
static int MatchLocale(const wchar_t* n) {
    wchar_t prim[16] = L"";
    for (int i = 0; i < 15 && n[i] && n[i] != L'-' && n[i] != L'_'; i++) prim[i] = n[i];
    // Chinese and the other Sinitic languages are written in standard Chinese
    static const wchar_t* const sinitic[] = {L"zh", L"yue", L"wuu", L"hak", L"nan", L"gan", L"hsn", L"cdo", L"cjy", L"lzh"};
    for (auto s : sinitic)
        if (!_wcsicmp(prim, s)) {
            bool hantDefault = (!_wcsicmp(prim, L"yue") || !_wcsicmp(prim, L"lzh")) && !wcsstr(n, L"Hans") && !wcsstr(n, L"CN");
            bool hant = hantDefault || wcsstr(n, L"Hant") || wcsstr(n, L"TW") || wcsstr(n, L"HK") || wcsstr(n, L"MO");
            return LangIndex(hant ? L"zh-Hant" : L"zh-Hans");
        }
    // Script / region variants whose readers use a different supported language
    bool arab = wcsstr(n, L"Arab") != nullptr;
    if (!_wcsicmp(prim, L"pa") && (arab || wcsstr(n, L"PK"))) return LangIndex(L"ur");      // Shahmukhi Punjabi
    if (!_wcsicmp(prim, L"az") && (arab || wcsstr(n, L"IR"))) return LangIndex(L"fa");      // Iranian Azerbaijani
    if (!_wcsicmp(prim, L"uz") && (arab || wcsstr(n, L"AF"))) return LangIndex(L"fa-AF");   // Afghan Uzbek
    if (!_wcsicmp(prim, L"mn") && (wcsstr(n, L"Mong") || wcsstr(n, L"CN"))) return LangIndex(L"zh-Hans");  // Inner Mongolia
    if ((!_wcsicmp(prim, L"sd") || !_wcsicmp(prim, L"ks")) && wcsstr(n, L"Deva")) return LangIndex(L"hi");
    if (_wcsnicmp(n, L"kk", 2) == 0 && (wcsstr(n, L"Arab") || wcsstr(n, L"CN"))) return LangIndex(L"kk-Arab");
    if (_wcsnicmp(n, L"ckb", 3) == 0 || (_wcsnicmp(n, L"ku", 2) == 0 && wcsstr(n, L"Arab"))) return LangIndex(L"ckb");
    if (_wcsnicmp(n, L"kmr", 3) == 0 || _wcsnicmp(n, L"ku", 2) == 0) return LangIndex(L"kmr");
    if (_wcsnicmp(n, L"pt-PT", 5) == 0) return LangIndex(L"pt-PT");  // other pt-* -> Brazilian "pt"
    if ((_wcsnicmp(n, L"fa", 2) == 0 && wcsstr(n, L"AF")) || _wcsnicmp(n, L"prs", 3) == 0) return LangIndex(L"fa-AF");
    if (_wcsnicmp(n, L"ky", 2) == 0 && (wcsstr(n, L"Arab") || wcsstr(n, L"CN"))) return LangIndex(L"ky-Arab");
    static const wchar_t* const alias[][2] = {{L"no", L"nb"}, {L"nn", L"nb"}, {L"iw", L"he"}, {L"in", L"id"}, {L"tl", L"fil"}, {L"ory", L"or"}, {L"gaz", L"om"}};
    for (auto& a : alias)
        if (!_wcsicmp(prim, a[0])) StringCchCopyW(prim, 16, a[1]);
    int i = LangIndex(prim);
    if (i >= 0) return i;
    for (auto& f : g_fallback)
        if (!_wcsicmp(prim, f[0])) return LangIndex(f[1]);
    return LangIndex(L"en");
}
static int ResolveLang(int setting) {
    if (setting >= 0 && setting < LANG_COUNT) return setting;
    wchar_t name[LOCALE_NAME_MAX_LENGTH] = L"";
    LCIDToLocaleName(MAKELCID(GetUserDefaultUILanguage(), SORT_DEFAULT), name, LOCALE_NAME_MAX_LENGTH, 0);
    return MatchLocale(name);
}

// ---------------------------------------------------------------- audio
static std::vector<BYTE> g_wav;  // buffer currently handed to PlaySound

static void BuildWav(std::vector<BYTE>& out, const std::vector<short>& pcm) {
    DWORD dataBytes = (DWORD)(pcm.size() * sizeof(short));
    out.assign(44 + dataBytes, 0);
    BYTE* p = out.data();
    auto w32 = [&](int off, DWORD v) { memcpy(p + off, &v, 4); };
    auto w16 = [&](int off, WORD v) { memcpy(p + off, &v, 2); };
    memcpy(p, "RIFF", 4); w32(4, 36 + dataBytes);
    memcpy(p + 8, "WAVEfmt ", 8); w32(16, 16);
    w16(20, 1); w16(22, 1); w32(24, SR); w32(28, SR * 2); w16(32, 2); w16(34, 16);
    memcpy(p + 36, "data", 4); w32(40, dataBytes);
    if (dataBytes) memcpy(p + 44, pcm.data(), dataBytes);
}

static double Amp(int vol) { return 32000.0 * vol / 100.0; }

// Sine tone with raised-cosine fade in/out of `ramp` samples (avoids clicks,
// whose broadband energy would otherwise be audible even when the tone is not).
static void AppendTone(std::vector<short>& pcm, double freq, int samples, double amp, int ramp) {
    size_t base = pcm.size();
    pcm.resize(base + samples);
    for (int i = 0; i < samples; i++) {
        double env = 1.0;
        if (ramp > 0) {
            if (i < ramp) env = 0.5 - 0.5 * cos(M_PI * i / ramp);
            else if (i >= samples - ramp) env = 0.5 - 0.5 * cos(M_PI * (samples - 1 - i) / ramp);
        }
        pcm[base + i] = (short)lround(amp * env * sin(2.0 * M_PI * freq * i / SR));
    }
}
static void AppendSilence(std::vector<short>& pcm, int samples) { pcm.resize(pcm.size() + samples, 0); }

// Mix a steady, inaudible "bed" of the same frequency at -80 dBFS under the whole clip (0.5 s fades at both ends).
// Phone amplifiers (e.g. iPhone) idle on digital silence and "thump" each time a signal starts; the bed keeps
// them awake. It is constant for the whole clip, so it reveals nothing about the number of tones.
// Bed level: -80 dBFS at 16 kHz and above; lower frequencies, where the ear is far more sensitive, get less
// by the difference in the hearing threshold (ISO 389-7, dB SPL), and by up to 20 dB more below 16 kHz
// because phone speakers are much louder there; at least -130 dBFS (same as the web version).
static double BedDb(double f) {
    static const double ath[][2] = {{125, 22.1}, {250, 11.4}, {500, 4.4}, {1000, 2.4}, {2000, -1.3}, {3000, -5.8}, {4000, -5.4}, {5000, -1.5}, {6300, 4.3}, {8000, 12.6}, {9000, 13.9}, {10000, 13.9}, {11200, 13.0}, {12500, 12.3}, {14000, 18.4}, {16000, 40.2}, {18000, 73.2}};
    const int n = sizeof(ath) / sizeof(ath[0]);
    double t = f <= ath[0][0] ? ath[0][1] : ath[n - 1][1];
    for (int i = 1; i < n; i++)
        if (f > ath[i - 1][0] && f <= ath[i][0]) {
            t = ath[i - 1][1] + (ath[i][1] - ath[i - 1][1]) * log(f / ath[i - 1][0]) / log(ath[i][0] / ath[i - 1][0]);
            break;
        }
    const double roll = f >= 16000 ? 0 : f <= 12500 ? 20 : 20 * log(16000 / f) / log(16000.0 / 12500);
    return std::max(-130.0, std::min(-80.0, -80.0 + t - 40.2 - roll));
}
static void AddBed(std::vector<short>& pcm, double freq) {
    const double a = 32768.0 * pow(10.0, BedDb(freq) / 20.0);  // at most -80 dBFS (about 3 LSB)
    const int n = (int)pcm.size(), ramp = SR / 2;
    for (int i = 0; i < n; i++) {
        double env = 1.0;
        if (i < ramp) env = 0.5 - 0.5 * cos(M_PI * i / ramp);
        else if (i >= n - ramp) env = 0.5 - 0.5 * cos(M_PI * (n - 1 - i) / ramp);
        double v = pcm[i] + a * env * sin(2.0 * M_PI * freq * i / SR);
        pcm[i] = (short)lround(std::max(-32768.0, std::min(32767.0, v)));
    }
}

static void StopSound() { PlaySoundW(NULL, NULL, 0); }
static void PlayPcm(const std::vector<short>& pcm, bool loop) {
    StopSound();
    BuildWav(g_wav, pcm);
    PlaySoundW((LPCWSTR)g_wav.data(), NULL, SND_MEMORY | SND_ASYNC | SND_NODEFAULT | (loop ? SND_LOOP : 0));
}

// Effect sounds (correct "ding-dong" / wrong buzzer), taken unchanged from the original program.
static void PlayEffect(int resId) {
    StopSound();
    PlaySoundW(MAKEINTRESOURCEW(resId), g_hInst, SND_RESOURCE | SND_ASYNC | SND_NODEFAULT);
}

static void PlayContinuous() {
    // 1 s of an integer frequency is an integer number of cycles -> seamless loop
    std::vector<short> pcm;
    AppendTone(pcm, g_freq, SR, Amp(g_volume), 0);
    PlayPcm(pcm, true);
}

// ---------------------------------------------------------------- fonts
static int CALLBACK EnumFontProc(const LOGFONTW*, const TEXTMETRICW*, DWORD, LPARAM lp) {
    *(bool*)lp = true;
    return 0;
}
static bool FontExists(const wchar_t* face) {
    LOGFONTW lf{};
    lf.lfCharSet = DEFAULT_CHARSET;
    StringCchCopyW(lf.lfFaceName, LF_FACESIZE, face);
    bool found = false;
    HDC dc = GetDC(NULL);
    EnumFontFamiliesExW(dc, &lf, EnumFontProc, (LPARAM)&found, 0);
    ReleaseDC(NULL, dc);
    return found;
}
static HFONT MakeFont(const wchar_t* face, int pt, int weight) {
    HDC dc = GetDC(NULL);
    int dpi = GetDeviceCaps(dc, LOGPIXELSY);
    ReleaseDC(NULL, dc);
    LOGFONTW lf{};
    lf.lfHeight = -MulDiv(pt, dpi, 72);
    lf.lfWeight = weight;
    lf.lfCharSet = DEFAULT_CHARSET;
    lf.lfQuality = CLEARTYPE_QUALITY;
    StringCchCopyW(lf.lfFaceName, LF_FACESIZE, face);
    return CreateFontIndirectW(&lf);
}
// UI font face and point size for a language
static const wchar_t* FaceFor(const wchar_t* c, int* ptOut) {
    const wchar_t* face = L"Segoe UI";  // Latin, Cyrillic, Vietnamese, Arabic
    if (!wcscmp(c, L"zh-Hans")) face = FontExists(L"Microsoft YaHei UI") ? L"Microsoft YaHei UI" : L"Microsoft YaHei";
    if (!wcscmp(c, L"zh-Hant")) face = FontExists(L"Microsoft JhengHei UI") ? L"Microsoft JhengHei UI" : L"Microsoft JhengHei";
    if (!wcscmp(c, L"ja")) face = FontExists(L"Yu Gothic UI") ? L"Yu Gothic UI" : L"Meiryo UI";
    if (!wcscmp(c, L"ko")) face = L"Malgun Gothic";
    if (!wcscmp(c, L"th")) face = FontExists(L"Leelawadee UI") ? L"Leelawadee UI" : L"Tahoma";
    if (!wcscmp(c, L"lo")) face = FontExists(L"Leelawadee UI") ? L"Leelawadee UI" : L"Lao UI";
    // Indic scripts: Devanagari, Gurmukhi, Gujarati, Bengali-Assamese, Tamil, Telugu, Kannada, Malayalam
    static const wchar_t* const indic[] = {L"hi", L"mr", L"ne", L"pa", L"gu", L"bn", L"as", L"ta", L"te", L"kn", L"ml"};
    for (auto ic : indic)
        if (!wcscmp(c, ic)) face = FontExists(L"Nirmala UI") ? L"Nirmala UI" : L"Mangal";
    if (!wcscmp(c, L"or")) face = FontExists(L"Nirmala UI") ? L"Nirmala UI" : L"Kalinga";
    if (!wcscmp(c, L"si")) face = FontExists(L"Nirmala UI") ? L"Nirmala UI" : L"Iskoola Pota";
    if (!wcscmp(c, L"am") || !wcscmp(c, L"ti")) face = FontExists(L"Ebrima") ? L"Ebrima" : L"Nyala";
    if (!wcscmp(c, L"my")) face = L"Myanmar Text";
    if (!wcscmp(c, L"km")) face = FontExists(L"Leelawadee UI") ? L"Leelawadee UI" : L"Khmer UI";
    if (false)
        face = FontExists(L"Nirmala UI") ? L"Nirmala UI" : L"Mangal";
    int pt = 9;
    if (!wcscmp(c, L"bo")) { face = L"Microsoft Himalaya"; pt = 14; }
    if (!wcscmp(c, L"ii")) { face = L"Microsoft Yi Baiti"; pt = 11; }  // Himalaya's glyphs are small for their size
    if (ptOut) *ptOut = pt;
    return face;
}
static void CreateFonts() {
    int pt;
    const wchar_t* face = FaceFor(g_langs[g_lang].code, &pt);
    g_fUI = MakeFont(face, pt, FW_NORMAL);
    g_fBig = MakeFont(L"Arial", 20, FW_BOLD);
    g_fMid = MakeFont(L"Arial", 14, FW_BOLD);
}
static BOOL CALLBACK SetFontProc(HWND h, LPARAM lp) {
    SendMessageW(h, WM_SETFONT, (WPARAM)lp, TRUE);
    return TRUE;
}
static void ApplyFont(HWND dlg) {
    SendMessageW(dlg, WM_SETFONT, (WPARAM)g_fUI, FALSE);
    EnumChildWindows(dlg, SetFontProc, (LPARAM)g_fUI);
}

static int Msg(HWND h, const wchar_t* text, UINT flags) {
    if (IsRtl()) flags |= MB_RTLREADING | MB_RIGHT;
    return MessageBoxW(h, text, T(S_APPNAME), flags);
}

static void SetItem(HWND d, int id, int sid) { SetDlgItemTextW(d, id, T(sid)); }

// GDI's DT_WORDBREAK sometimes splits the last word of Cyrillic / Arabic text in the middle,
// so for languages that separate words with spaces, wrap the label ourselves at spaces.
static void SetWrappedText(HWND dlg, int id, const wchar_t* text) {
    HWND c = GetDlgItem(dlg, id);
    const wchar_t* code = g_langs[g_lang].code;
    bool ownBreaking = !wcsncmp(code, L"zh", 2) || !wcscmp(code, L"ja") || !wcscmp(code, L"ko") || !wcscmp(code, L"th") ||
                       !wcscmp(code, L"bo") || !wcscmp(code, L"ii") || !wcscmp(code, L"my") ||
                       !wcscmp(code, L"km");
    if (ownBreaking) { SetWindowTextW(c, text); return; }
    RECT r;
    GetClientRect(c, &r);
    HDC dc = GetDC(c);
    HGDIOBJ old = SelectObject(dc, (HFONT)SendMessageW(c, WM_GETFONT, 0, 0));
    std::wstring out, line, src(text);
    size_t i = 0;
    while (i <= src.size()) {
        size_t j = src.find(L' ', i);
        if (j == std::wstring::npos) j = src.size();
        std::wstring word = src.substr(i, j - i);
        std::wstring cand = line.empty() ? word : line + L" " + word;
        SIZE sz;
        GetTextExtentPoint32W(dc, cand.c_str(), (int)cand.size(), &sz);
        if (sz.cx > r.right - 2 && !line.empty()) { out += line + L"\r\n"; line = word; }
        else line = cand;
        i = j + 1;
    }
    out += line;
    SelectObject(dc, old);
    ReleaseDC(c, dc);
    SetWindowTextW(c, out.c_str());
}

// Dialogs take their layout direction from the template, not from SetProcessDefaultLayout,
// so copy the DIALOGEX template and set / clear WS_EX_LAYOUTRTL (child controls inherit it).
static LPCDLGTEMPLATEW DialogTemplate(int id, std::vector<BYTE>& buf) {
    HRSRC r = FindResourceW(g_hInst, MAKEINTRESOURCEW(id), (LPCWSTR)RT_DIALOG);
    const BYTE* p = (const BYTE*)LockResource(LoadResource(g_hInst, r));
    buf.assign(p, p + SizeofResource(g_hInst, r));
    DWORD ex;
    memcpy(&ex, buf.data() + 8, 4);  // DLGTEMPLATEEX: dlgVer, signature, helpID, exStyle
    ex = IsRtl() ? (ex | WS_EX_LAYOUTRTL) : (ex & ~(DWORD)WS_EX_LAYOUTRTL);
    memcpy(buf.data() + 8, &ex, 4);
    return (LPCDLGTEMPLATEW)buf.data();
}
static INT_PTR ModalDialog(int id, DLGPROC proc) {
    std::vector<BYTE> buf;
    return DialogBoxIndirectParamW(g_hInst, DialogTemplate(id, buf), g_hMain, proc, 0);
}

static void CenterOnOwnerOrScreen(HWND h) {
    RECT r, area;
    GetWindowRect(h, &r);
    HWND owner = GetWindow(h, GW_OWNER);
    if (owner && IsWindowVisible(owner) && !IsIconic(owner)) GetWindowRect(owner, &area);
    else SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
    int w = r.right - r.left, hgt = r.bottom - r.top;
    int x = area.left + (area.right - area.left - w) / 2;
    int y = area.top + (area.bottom - area.top - hgt) / 2;
    SetWindowPos(h, NULL, std::max<int>(x, 0), std::max<int>(y, 0), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
}

// ---------------------------------------------------------------- main UI
static void RenderStatus() {
    wchar_t b[256] = L"";
    if (g_stId >= 0) StringCchPrintfW(b, 256, T(g_stId), g_stA, g_stB);
    SetDlgItemTextW(g_hMain, IDC_STATUS, b);
}
static void SetStatus(int id, int a = 0, int b = 0) {
    g_stId = id; g_stA = a; g_stB = b;
    RenderStatus();
}

// Numbers and units ("8000 Hz", "+10Hz", "---.- %") are wrapped in LEFT-TO-RIGHT MARKs, so a right-to-left
// layout doesn't reorder them into "Hz 8000" / "10Hz+"; the marks are invisible and harmless in LTR.
#define LRM L"‎"
static void SetLtrText(int id, const wchar_t* s) {
    wchar_t b[64];
    StringCchPrintfW(b, 64, LRM L"%s" LRM, s);
    SetDlgItemTextW(g_hMain, id, b);
}
// Typical upper age for hearing frequency f: the age band whose median upper hearing limit (tone at about
// 60 dB SPL, HDA 200 headphones) still reaches it, after Rodriguez Valiente et al. 2014 (Int J Audiol 53:531)
// and Wang et al. 2021 (J Otolaryngol Head Neck Surg 50:52). Keep in sync with ageText() in web/template.html.
// Age bands: 0 = 70 and over (up to 8000 Hz), 1 = 60-70, ..., 5 = 20-30, 6 = under 20 (above 18000 Hz).
static int AgeBand(int f) {
    static const int lim[] = {8000, 10000, 12500, 14500, 16500, 18000};
    for (int i = 0; i < 6; i++)
        if (f <= lim[i]) return i;
    return 6;
}
static void SetAgeText(int id, int f) {
    wchar_t b[128] = L"";
    if (f > 0) {
        int band = AgeBand(f);
        if (band == 0) StringCchCopyW(b, 128, T(G_AGEALL));
        else StringCchPrintfW(b, 128, T(G_AGE), 80 - 10 * band);
    }
    SetWrappedText(g_hMain, id, b);
}
static void UpdateMain() {
    wchar_t b[64];
    StringCchPrintfW(b, 64, L"%d Hz", g_freq);
    SetLtrText(IDC_FREQ, b);
    SetAgeText(IDC_CURAGE, g_freq);
    if (g_maxHeard < 0) StringCchCopyW(b, 64, L"----- Hz");
    else StringCchPrintfW(b, 64, L"%d Hz", g_maxHeard);
    SetLtrText(IDC_MAXVAL, b);
    SetAgeText(IDC_MAXAGE, g_maxHeard);
    if (g_total == 0) StringCchCopyW(b, 64, L"---.- %");
    else StringCchPrintfW(b, 64, L"%.1f %%", 100.0 * g_correct / g_total);
    SetLtrText(IDC_RATEVAL, b);
    if (g_total == 0) b[0] = 0;
    else StringCchPrintfW(b, 64, L"%d / %d", g_correct, g_total);
    SetLtrText(IDC_RATECNT, b);

    static const int freqBtns[] = {IDC_8K, IDC_16K, IDC_UP1K, IDC_DN1K, IDC_UP100, IDC_DN100, IDC_UP10, IDC_DN10};
    static const int ansBtns[] = {IDC_A1, IDC_A2, IDC_A3, IDC_A4, IDC_A5, IDC_DK};
    for (int id : freqBtns) {
        EnableWindow(GetDlgItem(g_hMain, id), !g_waiting);
        GetDlgItemTextW(g_hMain, id, b, 64);
        if (b[0] != 0x200E) SetLtrText(id, b);   // "+10Hz" etc. from app.rc
    }
    for (int id : ansBtns) EnableWindow(GetDlgItem(g_hMain, id), g_waiting);
    EnableWindow(GetDlgItem(g_hMain, IDC_START), !g_waiting);
    EnableWindow(GetDlgItem(g_hMain, IDC_REPLAY), g_waiting);
    HWND f = GetFocus();
    if (!f || !IsWindowEnabled(f))
        SendMessageW(g_hMain, WM_NEXTDLGCTL, (WPARAM)GetDlgItem(g_hMain, g_waiting ? IDC_A1 : IDC_START), TRUE);
}

static void UpdateMenuChecks() {
    HMENU m = GetMenu(g_hMain);
    if (!m) return;
    CheckMenuItem(m, IDM_AUTO, MF_BYCOMMAND | (g_auto ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(m, IDM_CONT, MF_BYCOMMAND | (g_cont ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(m, IDM_LANG_AUTO, MF_BYCOMMAND | (g_langSetting < 0 ? MF_CHECKED : MF_UNCHECKED));
    for (int i = 0; i < LANG_COUNT; i++)
        CheckMenuItem(m, IDM_LANG_FIRST + i, MF_BYCOMMAND | (g_langSetting == i ? MF_CHECKED : MF_UNCHECKED));
}

static void BuildMenu() {
    HMENU bar = CreateMenu();
    HMENU file = CreatePopupMenu();
    AppendMenuW(file, MF_STRING, IDM_MKWAV, T(M_MKWAV));
    AppendMenuW(file, MF_SEPARATOR, 0, NULL);
    AppendMenuW(file, MF_STRING, IDM_EXIT, T(M_EXIT));
    AppendMenuW(bar, MF_POPUP, (UINT_PTR)file, T(M_FILE));

    HMENU snd = CreatePopupMenu();
    AppendMenuW(snd, MF_STRING, IDM_VOLUME, T(M_VOLUME));
    AppendMenuW(snd, MF_SEPARATOR, 0, NULL);
    AppendMenuW(snd, MF_STRING, IDM_AUTO, T(M_AUTO));
    AppendMenuW(snd, MF_STRING, IDM_CONT, T(M_CONT));
    AppendMenuW(snd, MF_SEPARATOR, 0, NULL);
    AppendMenuW(snd, MF_STRING, IDM_NOISE, T(M_NOISE));
    AppendMenuW(bar, MF_POPUP, (UINT_PTR)snd, T(M_SOUND));

    HMENU lang = CreatePopupMenu();
    AppendMenuW(lang, MF_STRING, IDM_LANG_AUTO, T(M_LANG_AUTO));
    AppendMenuW(lang, MF_SEPARATOR, 0, NULL);
    for (int i = 0; i < LANG_COUNT; i++)  // several columns, so the list never runs off the screen
        AppendMenuW(lang, MF_STRING | (i > 0 && i % 15 == 0 ? MF_MENUBARBREAK : 0), IDM_LANG_FIRST + i, g_langs[i].name);
    AppendMenuW(bar, MF_POPUP, (UINT_PTR)lang, T(M_LANG));

    HMENU help = CreatePopupMenu();
    AppendMenuW(help, MF_STRING, IDM_USAGE, T(M_USAGE));
    AppendMenuW(help, MF_SEPARATOR, 0, NULL);
    AppendMenuW(help, MF_STRING, IDM_ABOUT, T(M_ABOUT));
    AppendMenuW(bar, MF_POPUP, (UINT_PTR)help, T(M_HELP));

    HMENU old = GetMenu(g_hMain);
    SetMenu(g_hMain, bar);
    if (old) DestroyMenu(old);
    UpdateMenuChecks();
    DrawMenuBar(g_hMain);
}

static void RecreateMain();

static void ApplyLanguage() {
    g_lang = ResolveLang(g_langSetting);
    bool isRtl = (GetWindowLongW(g_hMain, GWL_EXSTYLE) & WS_EX_LAYOUTRTL) != 0;
    if (IsRtl() != isRtl && !g_inInit) {  // mirroring can only be set when a window is created
        RecreateMain();
        return;
    }
    HFONT oUI = g_fUI, oBig = g_fBig, oMid = g_fMid;
    CreateFonts();
    ApplyFont(g_hMain);
    SendDlgItemMessageW(g_hMain, IDC_FREQ, WM_SETFONT, (WPARAM)g_fBig, TRUE);
    SendDlgItemMessageW(g_hMain, IDC_MAXVAL, WM_SETFONT, (WPARAM)g_fMid, TRUE);
    SendDlgItemMessageW(g_hMain, IDC_RATEVAL, WM_SETFONT, (WPARAM)g_fMid, TRUE);
    if (g_hTip) SendMessageW(g_hTip, WM_SETFONT, (WPARAM)g_fUI, TRUE);
    if (oUI) DeleteObject(oUI);
    if (oBig) DeleteObject(oBig);
    if (oMid) DeleteObject(oMid);

    wchar_t title[128];
    StringCchPrintfW(title, 128, L"%ls  ver %ls", T(S_APPNAME), APP_VERSION);
    SetWindowTextW(g_hMain, title);
    SetItem(g_hMain, IDC_G_CUR, G_CUR);
    SetItem(g_hMain, IDC_G_MANUAL, G_MANUAL);
    SetItem(g_hMain, IDC_G_CHECK, G_CHECK);
    SetItem(g_hMain, IDC_START, B_START);
    SetItem(g_hMain, IDC_REPLAY, A_REPLAY);
    SetItem(g_hMain, IDC_G_COUNT, G_COUNT);
    SetItem(g_hMain, IDC_DK, B_DK);
    SetItem(g_hMain, IDC_G_MAX, G_MAX);
    SetItem(g_hMain, IDC_G_RATE, G_RATE);
    SetItem(g_hMain, IDC_SHARE, B_SHARE);
    SetItem(g_hMain, IDC_RESET, B_RESET);
    SetItem(g_hMain, IDC_EXIT, B_EXIT);
    BuildMenu();
    RenderStatus();
    UpdateMain();
    InvalidateRect(g_hMain, NULL, TRUE);
}

static void TipText(int id, wchar_t* b, size_t n) {
    b[0] = 0;
    switch (id) {
    case IDC_8K:    StringCchPrintfW(b, n, T(T_SETF), 8000); break;
    case IDC_16K:   StringCchPrintfW(b, n, T(T_SETF), 16000); break;
    case IDC_UP1K:  StringCchPrintfW(b, n, T(T_UP), 1000, L"Page Up"); break;
    case IDC_DN1K:  StringCchPrintfW(b, n, T(T_DN), 1000, L"Page Down"); break;
    case IDC_UP100: StringCchPrintfW(b, n, T(T_UP), 100, L"↑"); break;
    case IDC_DN100: StringCchPrintfW(b, n, T(T_DN), 100, L"↓"); break;
    case IDC_UP10:  StringCchPrintfW(b, n, T(T_UP), 10, L"→"); break;
    case IDC_DN10:  StringCchPrintfW(b, n, T(T_DN), 10, L"←"); break;
    case IDC_START: StringCchCopyW(b, n, T(T_START)); break;
    case IDC_A1:    StringCchCopyW(b, n, T(T_ANS1)); break;
    case IDC_A2: case IDC_A3: case IDC_A4: case IDC_A5: {
        int k = id - IDC_A1 + 1;
        StringCchPrintfW(b, n, T(T_ANSN), k, k);
        break;
    }
    case IDC_DK:    StringCchCopyW(b, n, T(T_DK)); break;
    case IDC_RESET: StringCchCopyW(b, n, T(T_RESET)); break;
    case IDC_SHARE: StringCchCopyW(b, n, T(T_SHARE)); break;
    case IDC_EXIT:  StringCchPrintfW(b, n, T(T_EXIT), T(S_APPNAME)); break;
    }
}

static void CreateTooltips(HWND dlg) {
    g_hTip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, NULL, WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
                             CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, dlg, NULL, g_hInst, NULL);
    static const int ids[] = {IDC_8K, IDC_16K, IDC_UP1K, IDC_DN1K, IDC_UP100, IDC_DN100, IDC_UP10, IDC_DN10,
                              IDC_START, IDC_A1, IDC_A2, IDC_A3, IDC_A4, IDC_A5, IDC_DK, IDC_SHARE, IDC_RESET, IDC_EXIT};
    for (int id : ids) {
        TOOLINFOW ti{};
        ti.cbSize = sizeof(ti);
        ti.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
        ti.hwnd = dlg;
        ti.uId = (UINT_PTR)GetDlgItem(dlg, id);
        ti.lpszText = LPSTR_TEXTCALLBACKW;
        SendMessageW(g_hTip, TTM_ADDTOOLW, 0, (LPARAM)&ti);
    }
    HDC dc = GetDC(NULL);
    SendMessageW(g_hTip, TTM_SETMAXTIPWIDTH, 0, MulDiv(380, GetDeviceCaps(dc, LOGPIXELSX), 96));
    ReleaseDC(NULL, dc);
    SendMessageW(g_hTip, TTM_SETDELAYTIME, TTDT_AUTOPOP, 20000);
}

// ---------------------------------------------------------------- dialogs
static INT_PTR CALLBACK VolumeProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    static bool syncing = false;
    switch (msg) {
    case WM_INITDIALOG: {
        ApplyFont(h);
        wchar_t t[128];
        StringCchPrintfW(t, 128, L"%ls [%ls]", T(V_TITLE), T(S_APPNAME));
        SetWindowTextW(h, t);
        SetItem(h, IDC_V_GRP, V_GRP);
        SetWrappedText(h, IDC_V_INFO, T(V_INFO));
        SetItem(h, IDC_V_CUR, V_CUR);
        SetWrappedText(h, IDC_V_WARN, T(V_WARN));
        SetWrappedText(h, IDC_V_PHONES, T(V_HEADPHONES));
        SetItem(h, IDC_V_PLAY, V_PLAY);
        SetItem(h, IDOK, V_DONE);
        HWND s = GetDlgItem(h, IDC_V_SLIDER);
        SendMessageW(s, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
        SendMessageW(s, TBM_SETTICFREQ, 10, 0);
        SendMessageW(s, TBM_SETPAGESIZE, 0, 10);
        SendMessageW(s, TBM_SETPOS, TRUE, g_volume);
        SendDlgItemMessageW(h, IDC_V_EDIT, EM_LIMITTEXT, 3, 0);
        syncing = true;
        SetDlgItemInt(h, IDC_V_EDIT, g_volume, FALSE);
        syncing = false;
        CenterOnOwnerOrScreen(h);
        return TRUE;
    }
    case WM_HSCROLL:
        if ((HWND)lp == GetDlgItem(h, IDC_V_SLIDER)) {
            syncing = true;
            SetDlgItemInt(h, IDC_V_EDIT, (UINT)SendMessageW((HWND)lp, TBM_GETPOS, 0, 0), FALSE);
            syncing = false;
        }
        return TRUE;
    case WM_CTLCOLORSTATIC:
        if (GetDlgCtrlID((HWND)lp) == IDC_V_WARN) {
            HDC dc = (HDC)wp;
            SetTextColor(dc, RGB(200, 0, 0));
            SetBkMode(dc, TRANSPARENT);
            return (INT_PTR)GetSysColorBrush(COLOR_BTNFACE);
        }
        return FALSE;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDC_V_EDIT:
            if (HIWORD(wp) == EN_CHANGE && !syncing) {
                BOOL ok;
                UINT v = GetDlgItemInt(h, IDC_V_EDIT, &ok, FALSE);
                if (ok) SendDlgItemMessageW(h, IDC_V_SLIDER, TBM_SETPOS, TRUE, std::min<UINT>(v, 100));
            }
            return TRUE;
        case IDC_V_PLAY: {
            int v = (int)SendDlgItemMessageW(h, IDC_V_SLIDER, TBM_GETPOS, 0, 0);
            std::vector<short> pcm;
            AppendTone(pcm, 1000, SR, Amp(v), SR / 50);
            PlayPcm(pcm, false);
            return TRUE;
        }
        case IDOK:
        case IDCANCEL:
            g_volume = (int)SendDlgItemMessageW(h, IDC_V_SLIDER, TBM_GETPOS, 0, 0);
            StopSound();
            EndDialog(h, IDOK);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static INT_PTR CALLBACK AnswerProc(HWND h, UINT msg, WPARAM wp, LPARAM) {
    switch (msg) {
    case WM_INITDIALOG: {
        ApplyFont(h);
        SetWindowTextW(h, T(A_TITLE));
        wchar_t b[256];
        StringCchPrintfW(b, 256, T(A_MSG), g_answerCount);
        SetDlgItemTextW(h, IDC_A_MSG, b);
        SetItem(h, IDC_A_GRP, A_GRP);
        SetItem(h, IDC_A_LEGEND, A_LEGEND);
        SetItem(h, IDC_A_REPLAY, A_REPLAY);
        SetItem(h, IDOK, S_OKBTN);
        b[0] = 0;
        for (int i = 0; i < SLOTS; i++) StringCchCatW(b, 256, g_pattern[i] ? L"○　" : L"＿　");
        SetDlgItemTextW(h, IDC_A_PATTERN, b);
        CenterOnOwnerOrScreen(h);
        return TRUE;
    }
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDC_A_REPLAY: PlayPcm(g_patternPcm, false); return TRUE;
        case IDOK:
        case IDCANCEL: EndDialog(h, IDOK); return TRUE;
        }
        break;
    }
    return FALSE;
}

static bool ReadWaveFreq(HWND h, double* out) {
    wchar_t b[64];
    GetDlgItemTextW(h, IDC_W_FREQ, b, 64);
    wchar_t* end = nullptr;
    double f = wcstod(b, &end);
    while (end && *end == L' ') end++;
    if (end == b || (end && *end) || !(f >= 1.0 && f <= 23999.0)) {
        Msg(h, T(W_ERRFREQ), MB_ICONWARNING);
        return false;
    }
    *out = f;
    return true;
}
static void MakeWavePcm(std::vector<short>& pcm, double f, bool fade) {
    pcm.clear();
    AppendTone(pcm, f, SR * 2, Amp(g_volume), fade ? SR / 10 : 0);
}

static INT_PTR CALLBACK WaveProc(HWND h, UINT msg, WPARAM wp, LPARAM) {
    switch (msg) {
    case WM_INITDIALOG:
        ApplyFont(h);
        SetWindowTextW(h, T(W_TITLE));
        SetItem(h, IDC_W_FREQL, W_FREQ);
        SetItem(h, IDC_W_FADE, W_FADE);
        SetItem(h, IDC_W_PREVIEW, W_PREVIEW);
        SetItem(h, IDC_W_CREATE, W_CREATE);
        SetItem(h, IDC_W_CLOSE, W_CLOSE);
        {
            wchar_t b[32];
            StringCchPrintfW(b, 32, L"%d.0", g_freq);
            SetDlgItemTextW(h, IDC_W_FREQ, b);
        }
        CheckDlgButton(h, IDC_W_FADE, BST_CHECKED);
        CenterOnOwnerOrScreen(h);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDC_W_PREVIEW: {
            double f;
            if (!ReadWaveFreq(h, &f)) return TRUE;
            std::vector<short> pcm;
            MakeWavePcm(pcm, f, IsDlgButtonChecked(h, IDC_W_FADE) == BST_CHECKED);
            PlayPcm(pcm, false);
            return TRUE;
        }
        case IDC_W_CREATE: {
            double f;
            if (!ReadWaveFreq(h, &f)) return TRUE;
            wchar_t filter[256];
            StringCchCopyW(filter, 256, T(W_FILTER));
            for (wchar_t* p = filter; *p; p++) if (*p == L'|') *p = 0;
            wchar_t path[MAX_PATH];
            if (f == floor(f)) StringCchPrintfW(path, MAX_PATH, L"%.0fHz.wav", f);
            else StringCchPrintfW(path, MAX_PATH, L"%.1fHz.wav", f);
            OPENFILENAMEW ofn{};
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = h;
            ofn.lpstrFilter = filter;
            ofn.lpstrFile = path;
            ofn.nMaxFile = MAX_PATH;
            ofn.lpstrDefExt = L"wav";
            ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
            if (!GetSaveFileNameW(&ofn)) return TRUE;
            std::vector<short> pcm;
            std::vector<BYTE> wav;
            MakeWavePcm(pcm, f, IsDlgButtonChecked(h, IDC_W_FADE) == BST_CHECKED);
            BuildWav(wav, pcm);
            HANDLE fh = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
            DWORD written = 0;
            bool ok = fh != INVALID_HANDLE_VALUE && WriteFile(fh, wav.data(), (DWORD)wav.size(), &written, NULL) &&
                      written == wav.size();
            if (fh != INVALID_HANDLE_VALUE) CloseHandle(fh);
            if (!ok) {
                Msg(h, T(W_ERROPEN), MB_ICONERROR);
            } else {
                wchar_t m[MAX_PATH + 64];
                StringCchPrintfW(m, MAX_PATH + 64, T(W_SAVED), path);
                Msg(h, m, MB_ICONINFORMATION);
            }
            return TRUE;
        }
        case IDC_W_CLOSE:
        case IDCANCEL: StopSound(); EndDialog(h, IDOK); return TRUE;
        }
        break;
    }
    return FALSE;
}

// ---------------------------------------------------------------- share image
// The hearing age is known once the highest correct frequency and the lowest failed one above it fall in the
// same age band (or the highest correct one is above 18000 Hz). Same rules and layout as web/template.html.
// The share dialog opens by itself once per round, when the hearing age is known and a failed frequency lies
// at most 10 Hz above the highest correct one.
static bool CloseFail() {
    for (int f : g_fails)
        if (f > g_maxHeard && f - g_maxHeard <= 10) return true;
    return false;
}
static int HearingBand() {
    if (g_maxHeard <= 0) return -1;
    int hi = INT_MAX;
    for (int f : g_fails)
        if (f > g_maxHeard) hi = std::min(hi, f);
    int b = AgeBand(g_maxHeard);
    if (CloseFail()) return b;  // within 10 Hz is close enough, even right at a band boundary
    return (hi == INT_MAX ? 6 : AgeBand(hi - 1)) == b ? b : -1;
}

static const int CARD_W = 1080, CARD_H = 1350;
static const wchar_t* const SHARE_URL_SHORT = L"abcnet.github.io/audible-range-checker";
static int g_shareLang = -1;       // card language (index into g_langs), kept for the session
static HBITMAP g_card = NULL;      // 32-bit top-down DIB, CARD_W x CARD_H
static void* g_cardBits = nullptr;

static void AddSvgPath(Gdiplus::GraphicsPath& gp, const char* d) {
    float x = 0, y = 0;
    const char* p = d;
    auto num = [&p]() { while (*p == ' ' || *p == ',') p++; char* e; float v = strtof(p, &e); p = e; return v; };
    while (*p) {
        char c = *p++;
        if (c == 'M') { x = num(); y = num(); gp.StartFigure(); }
        else if (c == 'L') { float nx = num(), ny = num(); gp.AddLine(x, y, nx, ny); x = nx; y = ny; }
        else if (c == 'Q') {  // quadratic -> cubic Bezier
            float qx = num(), qy = num(), nx = num(), ny = num();
            gp.AddBezier(x, y, x + (qx - x) * 2 / 3, y + (qy - y) * 2 / 3, nx + (qx - nx) * 2 / 3, ny + (qy - ny) * 2 / 3, nx, ny);
            x = nx; y = ny;
        } else if (c == 'Z') gp.CloseFigure();
    }
}
static void DrawFace(Gdiplus::Graphics& g, int band, float x, float y, float size) {
    Gdiplus::Matrix old;
    g.GetTransform(&old);
    g.TranslateTransform(x, y);
    g.ScaleTransform(size / 200, size / 200);
    for (int i = 0; i < g_faceLen[band]; i++) {
        const ArtShape& s = g_faces[band][i];
        Gdiplus::GraphicsPath gp;
        if (s.kind == 'c') gp.AddEllipse(s.a - s.c, s.b - s.c, 2 * s.c, 2 * s.c);
        else if (s.kind == 'e') gp.AddEllipse(s.a - s.c, s.b - s.d, 2 * s.c, 2 * s.d);
        else AddSvgPath(gp, s.path);
        if (s.fill >> 24) { Gdiplus::SolidBrush br{Gdiplus::Color(s.fill)}; g.FillPath(&br, &gp); }
        if ((s.stroke >> 24) && s.width > 0) {
            Gdiplus::Pen pen(Gdiplus::Color(s.stroke), s.width);
            pen.SetStartCap(Gdiplus::LineCapRound);
            pen.SetEndCap(Gdiplus::LineCapRound);
            pen.SetLineJoin(Gdiplus::LineJoinRound);
            g.DrawPath(&pen, &gp);
        }
    }
    g.SetTransform(&old);
}
static void FillRectColor(HDC dc, int x, int y, int w, int h, COLORREF c) {
    RECT r{x, y, x + w, y + h};
    HBRUSH b = CreateSolidBrush(c);
    FillRect(dc, &r, b);
    DeleteObject(b);
}
static void DrawQr(HDC dc, int x, int y, int mod) {  // with a 2-module quiet zone
    FillRectColor(dc, x, y, (QR_SIZE + 4) * mod, (QR_SIZE + 4) * mod, RGB(255, 255, 255));
    HBRUSH b = CreateSolidBrush(RGB(0x1d, 0x1d, 0x1f));
    for (int r = 0; r < QR_SIZE; r++)
        for (int c = 0; c < QR_SIZE; c++)
            if (g_qr[r][c] == '1') {
                RECT rc{x + (c + 2) * mod, y + (r + 2) * mod, x + (c + 3) * mod, y + (r + 3) * mod};
                FillRect(dc, &rc, b);
            }
    DeleteObject(b);
}
// One line of text at baseline y, shrunk (down to 45 %) until it fits maxW. align: 0 = centre, 1 = start.
static void CardText(HDC dc, const wchar_t* s, int x, int y, int px, COLORREF color, bool bold, int maxW, int align,
                     const wchar_t* face, bool rtl) {
    int n = (int)wcslen(s);
    HFONT f = NULL;
    for (int size = px;; size -= 2) {
        if (f) DeleteObject(f);
        f = CreateFontW(-size, 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, face);
        SelectObject(dc, f);
        SIZE sz;
        GetTextExtentPoint32W(dc, s, n, &sz);
        if (sz.cx <= maxW || size <= px * 45 / 100) break;
    }
    UINT ta = TA_BASELINE | (align == 0 ? TA_CENTER : rtl ? TA_RIGHT : TA_LEFT) | (rtl ? TA_RTLREADING : 0);
    SetTextAlign(dc, ta);
    SetTextColor(dc, color);
    ExtTextOutW(dc, x, y, rtl ? ETO_RTLREADING : 0, NULL, s, n, NULL);
    SelectObject(dc, GetStockObject(DEFAULT_GUI_FONT));
    DeleteObject(f);
}
static void RenderCard(const wchar_t* nick) {
    if (!g_card) {
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
        bi.bmiHeader.biWidth = CARD_W;
        bi.bmiHeader.biHeight = -CARD_H;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        g_card = CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, &g_cardBits, NULL, 0);
        if (!g_card) return;
    }
    const int L = g_shareLang;
    auto t = [L](int id) { return g_str[id][L]; };
    const bool rtl = g_langs[L].rtl;
    int pt;
    const wchar_t* face = FaceFor(g_langs[L].code, &pt);
    auto sc = [pt](int px) { return px * std::max(pt, 9) / 9; };  // Tibetan and Yi fonts run small
    const int W = CARD_W;
    HDC dc = CreateCompatibleDC(NULL);
    SetLayout(dc, 0);
    HGDIOBJ oldBmp = SelectObject(dc, g_card);
    SetBkMode(dc, TRANSPARENT);
    FillRectColor(dc, 0, 0, CARD_W, CARD_H, RGB(255, 255, 255));
    const COLORREF ink = RGB(0x1d, 0x1d, 0x1f), grey = RGB(0x5F, 0x5E, 0x5A);
    int band = HearingBand();
    CardText(dc, t(S_APPNAME), W / 2, 110, sc(60), ink, true, W - 120, 0, face, rtl);
    wchar_t b[256];
    if (band >= 0) {
        {
            Gdiplus::Graphics g(dc);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            DrawFace(g, band, W / 2.0f - 220, 150, 440);
        }
        int y = 665;
        if (*nick) { CardText(dc, nick, W / 2, y, 60, ink, true, W - 160, 0, face, rtl); y += 75; }
        CardText(dc, t(SH_MYAGE), W / 2, y, sc(44), grey, false, W - 160, 0, face, rtl);
        y += 115;
        if (band == 6) StringCchPrintfW(b, 256, t(SH_AGEU), 20);
        else if (band == 0) StringCchPrintfW(b, 256, t(SH_AGEO), 70);
        else StringCchPrintfW(b, 256, t(SH_AGE), 70 - 10 * band, 80 - 10 * band);
        CardText(dc, b, W / 2, y, sc(108), ink, true, W - 120, 0, face, rtl);
        y += 50;
        // left-to-right marks keep "9000 Hz" in order inside right-to-left text (GDI ignores U+2066 isolates)
        StringCchPrintfW(b, 256, L"%ls: \x200E%d Hz\x200E", t(G_MAX), g_maxHeard);
        HFONT pf = CreateFontW(-sc(38), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, face);
        SelectObject(dc, pf);
        SIZE sz;
        GetTextExtentPoint32W(dc, b, (int)wcslen(b), &sz);
        SelectObject(dc, GetStockObject(DEFAULT_GUI_FONT));
        DeleteObject(pf);
        int pw = std::min(W - 120, (int)sz.cx + 60);
        {
            Gdiplus::Graphics g(dc);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            Gdiplus::GraphicsPath gp;
            float x0 = W / 2.0f - pw / 2.0f, r = 32;
            gp.AddArc(x0, (float)y, r, r, 180, 90);
            gp.AddArc(x0 + pw - r, (float)y, r, r, 270, 90);
            gp.AddArc(x0 + pw - r, y + 64 - r, r, r, 0, 90);
            gp.AddArc(x0, y + 64 - r, r, r, 90, 90);
            gp.CloseFigure();
            Gdiplus::SolidBrush br{Gdiplus::Color(0xFFE1F5EE)};
            g.FillPath(&br, &gp);
        }
        CardText(dc, b, W / 2, y + 45, sc(38), RGB(0x0F, 0x6E, 0x56), false, pw - 40, 0, face, rtl);
        FillRectColor(dc, 60, 1060, W - 120, 2, RGB(0xD3, 0xD1, 0xC7));
        const int q = (QR_SIZE + 4) * 6, qx = rtl ? W - 70 - q : 70, tx = rtl ? qx - 36 : qx + q + 36;
        DrawQr(dc, qx, 1090, 6);
        CardText(dc, t(SH_SCAN), tx, 1180, sc(44), ink, true, W - 176 - q, 1, face, rtl);
        CardText(dc, SHARE_URL_SHORT, tx, 1240, 30, grey, false, W - 176 - q, 1, L"Segoe UI", rtl);
        CardText(dc, t(SH_NOTE), W / 2, 1325, sc(26), RGB(0x88, 0x87, 0x80), false, W - 120, 0, face, rtl);
    } else {
        CardText(dc, t(SH_ASK), W / 2, 200, sc(48), grey, false, W - 160, 0, face, rtl);
        if (*nick) CardText(dc, nick, W / 2, 285, 56, ink, true, W - 160, 0, face, rtl);
        DrawQr(dc, (W - (QR_SIZE + 4) * 16) / 2, 340, 16);
        CardText(dc, t(SH_SCAN), W / 2, 1060, sc(52), ink, true, W - 120, 0, face, rtl);
        CardText(dc, SHARE_URL_SHORT, W / 2, 1130, 36, grey, false, W - 120, 0, L"Segoe UI", false);
    }
    GdiFlush();
    SelectObject(dc, oldBmp);
    DeleteDC(dc);
    BYTE* px = (BYTE*)g_cardBits;  // GDI text clears the alpha byte; make every pixel opaque
    for (int i = 0; i < CARD_W * CARD_H; i++) px[i * 4 + 3] = 255;
}

static bool SaveCardPng(const wchar_t* path) {
    static const CLSID png = {0x557CF406, 0x1A04, 0x11D3, {0x9A, 0x73, 0x00, 0x00, 0xF8, 0x1E, 0xF3, 0x2E}};
    Gdiplus::Bitmap bmp(CARD_W, CARD_H, CARD_W * 4, PixelFormat32bppRGB, (BYTE*)g_cardBits);
    return bmp.Save(path, &png, NULL) == Gdiplus::Ok;
}
static bool CopyCard(HWND owner) {  // CF_DIB, 24-bit bottom-up: what most programs paste
    const int stride = CARD_W * 3;
    HGLOBAL hg = GlobalAlloc(GMEM_MOVEABLE, sizeof(BITMAPINFOHEADER) + (SIZE_T)stride * CARD_H);
    if (!hg) return false;
    BYTE* p = (BYTE*)GlobalLock(hg);
    BITMAPINFOHEADER bh{};
    bh.biSize = sizeof(bh);
    bh.biWidth = CARD_W;
    bh.biHeight = CARD_H;
    bh.biPlanes = 1;
    bh.biBitCount = 24;
    bh.biSizeImage = stride * CARD_H;
    memcpy(p, &bh, sizeof(bh));
    const BYTE* src = (const BYTE*)g_cardBits;
    for (int y = 0; y < CARD_H; y++) {
        BYTE* dst = p + sizeof(bh) + (SIZE_T)stride * (CARD_H - 1 - y);
        const BYTE* s = src + (SIZE_T)CARD_W * 4 * y;
        for (int x = 0; x < CARD_W; x++) memcpy(dst + x * 3, s + x * 4, 3);
    }
    GlobalUnlock(hg);
    if (!OpenClipboard(owner)) { GlobalFree(hg); return false; }
    EmptyClipboard();
    bool ok = SetClipboardData(CF_DIB, hg) != NULL;
    CloseClipboard();
    if (!ok) GlobalFree(hg);
    return ok;
}
static std::wstring StripMnemonic(const wchar_t* s) {
    std::wstring r(s);
    size_t i = r.find(L"(&");  // "言語(&L)" style
    if (i != std::wstring::npos && i + 3 < r.size() && r[i + 3] == L')') {
        r.erase(i, 4);
        while (i > 0 && r[i - 1] == L' ') r.erase(--i, 1);
    }
    r.erase(std::remove(r.begin(), r.end(), L'&'), r.end());
    return r;
}

static const UINT_PTR TIMER_SHARE = 3;
static INT_PTR CALLBACK ShareProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_INITDIALOG: {
        ApplyFont(h);
        if (g_shareLang < 0) g_shareLang = g_lang;
        SetWindowTextW(h, T(SH_TITLE));
        std::wstring lab = L"\U0001F310 " + StripMnemonic(T(M_LANG));
        SetDlgItemTextW(h, IDC_SH_GLOBE, lab.c_str());
        HWND cb = GetDlgItem(h, IDC_SH_LANG);
        for (int i = 0; i < LANG_COUNT; i++) SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)g_langs[i].name);
        SendMessageW(cb, CB_SETCURSEL, g_shareLang, 0);
        SendDlgItemMessageW(h, IDC_SH_NICK, EM_LIMITTEXT, 24, 0);
        SendDlgItemMessageW(h, IDC_SH_NICK, EM_SETCUEBANNER, TRUE, (LPARAM)T(SH_NICK));
        SetItem(h, IDC_SH_SAVE, SH_SAVE);
        SetItem(h, IDC_SH_COPY, SH_COPY);
        SetItem(h, IDCANCEL, W_CLOSE);
        RenderCard(L"");
        CenterOnOwnerOrScreen(h);
        SetFocus(GetDlgItem(h, IDC_SH_NICK));  // ready for a nickname
        return FALSE;
    }
    case WM_DRAWITEM: {
        DRAWITEMSTRUCT* di = (DRAWITEMSTRUCT*)lp;
        if (di->CtlID != IDC_SH_IMG || !g_card) return FALSE;
        if (GetLayout(di->hDC) & LAYOUT_RTL) SetLayout(di->hDC, LAYOUT_RTL | LAYOUT_BITMAPORIENTATIONPRESERVED);
        RECT r = di->rcItem;  // fit the 4:5 card into the control (dialog units are not square)
        FillRect(di->hDC, &r, GetSysColorBrush(COLOR_BTNFACE));
        int w = r.right - r.left, hh = r.bottom - r.top;
        if (w * CARD_H > hh * CARD_W) { int nw = hh * CARD_W / CARD_H; r.left += (w - nw) / 2; r.right = r.left + nw; }
        else { int nh = w * CARD_H / CARD_W; r.top += (hh - nh) / 2; r.bottom = r.top + nh; }
        HDC src = CreateCompatibleDC(di->hDC);
        SetLayout(src, 0);
        HGDIOBJ old = SelectObject(src, g_card);
        SetStretchBltMode(di->hDC, HALFTONE);
        SetBrushOrgEx(di->hDC, 0, 0, NULL);
        StretchBlt(di->hDC, r.left, r.top, r.right - r.left, r.bottom - r.top, src, 0, 0, CARD_W, CARD_H, SRCCOPY);
        SelectObject(src, old);
        DeleteDC(src);
        return TRUE;
    }
    case WM_TIMER:
        if (wp == TIMER_SHARE) {
            KillTimer(h, TIMER_SHARE);
            wchar_t nick[32];
            GetDlgItemTextW(h, IDC_SH_NICK, nick, 32);
            std::wstring n(nick);
            while (!n.empty() && iswspace(n.back())) n.pop_back();
            while (!n.empty() && iswspace(n.front())) n.erase(0, 1);
            RenderCard(n.c_str());
            InvalidateRect(GetDlgItem(h, IDC_SH_IMG), NULL, FALSE);
        }
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDC_SH_LANG:
            if (HIWORD(wp) == CBN_SELCHANGE) {
                int i = (int)SendDlgItemMessageW(h, IDC_SH_LANG, CB_GETCURSEL, 0, 0);
                if (i >= 0) g_shareLang = i;
                SetTimer(h, TIMER_SHARE, 1, NULL);
            }
            return TRUE;
        case IDC_SH_NICK:
            if (HIWORD(wp) == EN_CHANGE) SetTimer(h, TIMER_SHARE, 150, NULL);
            return TRUE;
        case IDC_SH_SAVE: {
            SendMessageW(h, WM_TIMER, TIMER_SHARE, 0);  // apply a pending nickname change first
            wchar_t filter[256];
            StringCchCopyW(filter, 256, T(SH_FILTER));
            for (wchar_t* q = filter; *q; q++) if (*q == L'|') *q = 0;
            wchar_t path[MAX_PATH] = L"hearing-age.png";
            OPENFILENAMEW ofn{};
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = h;
            ofn.lpstrFilter = filter;
            ofn.lpstrFile = path;
            ofn.nMaxFile = MAX_PATH;
            ofn.lpstrDefExt = L"png";
            ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
            if (!GetSaveFileNameW(&ofn)) return TRUE;
            if (!SaveCardPng(path)) {
                Msg(h, T(W_ERROPEN), MB_ICONERROR);
            } else {
                wchar_t m[MAX_PATH + 64];
                StringCchPrintfW(m, MAX_PATH + 64, T(W_SAVED), path);
                Msg(h, m, MB_ICONINFORMATION);
            }
            return TRUE;
        }
        case IDC_SH_COPY:
            SendMessageW(h, WM_TIMER, TIMER_SHARE, 0);
            SetDlgItemTextW(h, IDC_SH_MSG, CopyCard(h) ? T(SH_COPIED) : L"");
            return TRUE;
        case IDOK:
        case IDCANCEL:
            KillTimer(h, TIMER_SHARE);
            EndDialog(h, IDOK);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// ---------------------------------------------------------------- test logic
static void SetFreq(int f) {
    if (g_waiting) return;
    g_freq = std::max(FMIN, std::min(FMAX, f));
    if (g_cont) {
        PlayContinuous();
        SetStatus(ST_CONT, g_freq);
    }
    UpdateMain();
}

static void StartCheck() {
    if (g_waiting) return;
    KillTimer(g_hMain, TIMER_NOISE);
    if (g_cont) { g_cont = false; UpdateMenuChecks(); }

    int k = std::uniform_int_distribution<int>(1, 5)(g_rng);
    std::vector<int> pos;
    for (int i = 1; i <= SLOTS - 2; i++) pos.push_back(i);  // first & last slot always silent
    for (;;) {
        std::shuffle(pos.begin(), pos.end(), g_rng);
        memset(g_pattern, 0, sizeof(g_pattern));
        for (int i = 0; i < k; i++) g_pattern[pos[i]] = true;
        bool ok = true;
        for (int i = 1; i < SLOTS; i++) if (g_pattern[i] && g_pattern[i - 1]) ok = false;
        if (ok) break;
    }
    const int slot = SR * SLOT_MS / 1000, ramp = SR / 25;  // 40 ms fades: shorter ones "thump" audibly on small/phone speakers
    g_patternPcm.clear();
    AppendSilence(g_patternPcm, SR * LEAD_MS / 1000);
    for (int i = 0; i < SLOTS; i++) {
        if (g_pattern[i]) AppendTone(g_patternPcm, g_freq, slot, Amp(g_volume), ramp);
        else AppendSilence(g_patternPcm, slot);
    }
    AppendSilence(g_patternPcm, SR * TAIL_MS / 1000);
    AddBed(g_patternPcm, g_freq);
    g_answerCount = k;
    g_waiting = true;
    PlayPcm(g_patternPcm, false);
    SetTimer(g_hMain, TIMER_PLAY, LEAD_MS + SLOTS * SLOT_MS + 100, NULL);
    SetStatus(ST_PLAYING, g_freq);
    UpdateMain();
}

// Play the current check's clip again (same pattern) while the answer is still pending.
static void ReplayCheck() {
    if (!g_waiting || g_patternPcm.empty()) return;
    PlayPcm(g_patternPcm, false);
    SetStatus(ST_PLAYING, g_freq);
    SetTimer(g_hMain, TIMER_PLAY, LEAD_MS + SLOTS * SLOT_MS + 100, NULL);
}

static void Answer(int n) {
    if (!g_waiting) return;
    StopSound();
    KillTimer(g_hMain, TIMER_PLAY);
    g_waiting = false;
    g_total++;
    int f = g_freq;
    (n == g_answerCount ? g_oks : g_fails).push_back(f);
    if (n == g_answerCount) {
        g_correct++;
        if (f > g_maxHeard) g_maxHeard = f;
        SetStatus(ST_CORRECT, f);
        PlayEffect(IDW_CORRECT);
        if (g_auto) {
            UpdateSteps(f, true);
            g_freq = NextFreq(f);
        }
        UpdateMain();
    } else {
        SetStatus(ST_WRONG, f, g_answerCount);
        UpdateMain();
        PlayEffect(IDW_WRONG);
        ModalDialog(IDD_ANSWER, AnswerProc);
        if (g_auto) {
            UpdateSteps(f, false);
            g_freq = NextFreq(f);
        }
        UpdateMain();
    }
    if (!g_autoShared && g_maxHeard > 0 && CloseFail()) {
        g_autoShared = true;
        ModalDialog(IDD_SHARE, ShareProc);
    }
}

static void ResetAll() {
    StopSound();
    KillTimer(g_hMain, TIMER_PLAY);
    KillTimer(g_hMain, TIMER_NOISE);
    g_waiting = false;
    g_cont = false;
    g_freq = START_FREQ;
    ResetSteps();
    g_total = g_correct = 0;
    g_maxHeard = -1;
    g_oks.clear();
    g_fails.clear();
    g_autoShared = false;
    UpdateMenuChecks();
    SetStatus(ST_READY);
    UpdateMain();
}

static bool HandleKey(WPARAM vk) {
    if (GetKeyState(VK_CONTROL) < 0) return false;
    switch (vk) {
    case VK_PRIOR: SetFreq(g_freq + 1000); return true;
    case VK_NEXT:  SetFreq(g_freq - 1000); return true;
    case VK_UP:    SetFreq(g_freq + 100); return true;
    case VK_DOWN:  SetFreq(g_freq - 100); return true;
    case VK_RIGHT: SetFreq(g_freq + 10); return true;
    case VK_LEFT:  SetFreq(g_freq - 10); return true;
    case VK_ADD: case VK_OEM_PLUS: case VK_RETURN: case VK_SPACE: StartCheck(); return true;
    case '0': case VK_NUMPAD0: case VK_SUBTRACT: case VK_OEM_MINUS: Answer(0); return true;
    case VK_HOME:  ResetAll(); return true;
    case 'R':      ReplayCheck(); return true;
    case VK_ESCAPE: PostMessageW(g_hMain, WM_CLOSE, 0, 0); return true;
    }
    if (vk >= '1' && vk <= '5') { Answer((int)(vk - '0')); return true; }
    if (vk >= VK_NUMPAD1 && vk <= VK_NUMPAD5) { Answer((int)(vk - VK_NUMPAD0)); return true; }
    if (vk >= 'A' && vk <= 'Z') return true;  // no accidental mnemonics without Alt
    return false;
}

static INT_PTR CALLBACK MainProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_INITDIALOG: {
        g_hMain = h;
        SendMessageW(h, WM_SETICON, ICON_BIG, (LPARAM)g_iconBig);
        SendMessageW(h, WM_SETICON, ICON_SMALL, (LPARAM)g_iconSmall);
        RECT rc;
        GetClientRect(h, &rc);
        CreateTooltips(h);
        if (g_stId < 0) SetStatus(ST_READY);
        g_inInit = true;
        ApplyLanguage();  // also builds the menu
        g_inInit = false;
        AdjustWindowRectEx(&rc, (DWORD)GetWindowLongW(h, GWL_STYLE), TRUE, (DWORD)GetWindowLongW(h, GWL_EXSTYLE));
        SetWindowPos(h, NULL, 0, 0, rc.right - rc.left, rc.bottom - rc.top, SWP_NOMOVE | SWP_NOZORDER);
        if (lp == 0) {  // first creation (lp == 1 when re-created for a layout-direction change)
            CenterOnOwnerOrScreen(h);
            PostMessageW(h, WM_APP_STARTUP, 0, 0);
        }
        return TRUE;
    }
    case WM_APP_STARTUP:
        ModalDialog(IDD_VOLUME, VolumeProc);
        return TRUE;
    case WM_NOTIFY: {
        NMHDR* nh = (NMHDR*)lp;
        if (nh->code == TTN_GETDISPINFOW) {
            static wchar_t tip[512];
            NMTTDISPINFOW* di = (NMTTDISPINFOW*)lp;
            TipText(GetDlgCtrlID((HWND)di->hdr.idFrom), tip, 512);
            di->lpszText = tip;
            return TRUE;
        }
        break;
    }
    case WM_TIMER:
        KillTimer(h, wp);
        if (wp == TIMER_PLAY && g_waiting) SetStatus(ST_ASK);
        if (wp == TIMER_NOISE) SetStatus(ST_READY);
        return TRUE;
    case WM_COMMAND: {
        int id = LOWORD(wp);
        switch (id) {
        case IDC_8K:    SetFreq(8000); break;
        case IDC_16K:   SetFreq(16000); break;
        case IDC_UP1K:  SetFreq(g_freq + 1000); break;
        case IDC_DN1K:  SetFreq(g_freq - 1000); break;
        case IDC_UP100: SetFreq(g_freq + 100); break;
        case IDC_DN100: SetFreq(g_freq - 100); break;
        case IDC_UP10:  SetFreq(g_freq + 10); break;
        case IDC_DN10:  SetFreq(g_freq - 10); break;
        case IDC_START: StartCheck(); break;
        case IDC_REPLAY: ReplayCheck(); break;
        case IDC_A1: case IDC_A2: case IDC_A3: case IDC_A4: case IDC_A5: Answer(id - IDC_A1 + 1); break;
        case IDC_DK:    Answer(0); break;
        case IDC_RESET: ResetAll(); break;
        case IDC_SHARE: if (!g_waiting) ModalDialog(IDD_SHARE, ShareProc); break;
        case IDC_EXIT: case IDM_EXIT: case IDCANCEL: DestroyWindow(h); break;
        case IDM_MKWAV:
            if (!g_waiting) {
                if (g_cont) { g_cont = false; StopSound(); UpdateMenuChecks(); SetStatus(ST_READY); }
                ModalDialog(IDD_WAVE, WaveProc);
            }
            break;
        case IDM_VOLUME:
            ModalDialog(IDD_VOLUME, VolumeProc);
            if (g_cont) PlayContinuous();
            break;
        case IDM_AUTO:
            g_auto = !g_auto;
            ResetSteps();
            UpdateMenuChecks();
            break;
        case IDM_CONT:
            if (g_waiting) break;
            g_cont = !g_cont;
            KillTimer(h, TIMER_NOISE);
            if (g_cont) { PlayContinuous(); SetStatus(ST_CONT, g_freq); }
            else { StopSound(); SetStatus(ST_READY); }
            UpdateMenuChecks();
            break;
        case IDM_NOISE: {
            if (g_waiting) break;
            g_cont = false;
            UpdateMenuChecks();
            std::vector<short> pcm;
            AppendSilence(pcm, SR * 3);
            PlayPcm(pcm, false);
            SetStatus(ST_NOISE);
            SetTimer(h, TIMER_NOISE, 3100, NULL);
            break;
        }
        case IDM_LANG_AUTO:
            g_langSetting = -1;
            SaveSettings();
            ApplyLanguage();
            break;
        default:
            if (id >= IDM_LANG_FIRST && id < IDM_LANG_FIRST + LANG_COUNT) {
                g_langSetting = id - IDM_LANG_FIRST;
                SaveSettings();
                ApplyLanguage();
            }
            break;
        case IDM_USAGE:
            Msg(h, T(H_USAGE), MB_ICONINFORMATION);
            break;
        case IDM_ABOUT: {
            wchar_t b[1024];
            StringCchPrintfW(b, 1024, T(H_ABOUT), T(S_APPNAME), APP_VERSION);
            StringCchCatW(b, 1024, L"\r\n\r\n");
            StringCchCatW(b, 1024, T(S_TRANSLATION));
            Msg(h, b, MB_ICONINFORMATION);
            break;
        }
        }
        return TRUE;
    }
    case WM_CLOSE:
        DestroyWindow(h);
        return TRUE;
    case WM_DESTROY:
        if (h != g_hMain) return TRUE;  // old window replaced by RecreateMain
        StopSound();
        SaveSettings();
        g_hMain = NULL;
        PostQuitMessage(0);
        return TRUE;
    }
    return FALSE;
}

// Arabic needs a mirrored (right-to-left) layout, which Windows applies only when a
// window is created: build a new main window with the right direction and drop the old one.
static void RecreateMain() {
    HWND old = g_hMain;
    RECT r;
    GetWindowRect(old, &r);
    SetProcessDefaultLayout(IsRtl() ? LAYOUT_RTL : 0);  // message boxes, file dialog
    g_hTip = NULL;  // the old tooltip window is destroyed together with its owner
    std::vector<BYTE> tpl;
    HWND nw = CreateDialogIndirectParamW(g_hInst, DialogTemplate(IDD_MAIN, tpl), NULL, MainProc, 1);
    if (!nw) { g_hMain = old; return; }
    SetWindowPos(nw, NULL, r.left, r.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
    ShowWindow(nw, SW_SHOW);
    SetForegroundWindow(nw);
    DestroyWindow(old);
    if (g_waiting) SetTimer(nw, TIMER_PLAY, 300, NULL);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int nShow) {
    g_hInst = hInst;
    INITCOMMONCONTROLSEX icc{sizeof(icc), ICC_WIN95_CLASSES | ICC_BAR_CLASSES | ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&icc);
    LARGE_INTEGER qpc;
    QueryPerformanceCounter(&qpc);
    g_rng.seed((unsigned)(qpc.QuadPart ^ GetCurrentProcessId()));
    g_iconBig = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON, GetSystemMetrics(SM_CXICON),
                                  GetSystemMetrics(SM_CYICON), 0);
    g_iconSmall = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON),
                                    GetSystemMetrics(SM_CYSMICON), 0);
    Gdiplus::GdiplusStartupInput gdipIn;
    ULONG_PTR gdipToken = 0;
    Gdiplus::GdiplusStartup(&gdipToken, &gdipIn, NULL);
    LoadSettings();
    g_lang = ResolveLang(g_langSetting);
    SetProcessDefaultLayout(IsRtl() ? LAYOUT_RTL : 0);

    std::vector<BYTE> tpl;
    if (!CreateDialogIndirectParamW(hInst, DialogTemplate(IDD_MAIN, tpl), NULL, MainProc, 0)) return 1;
    ShowWindow(g_hMain, nShow);

    MSG m;
    while (GetMessageW(&m, NULL, 0, 0) > 0) {
        if (m.message == WM_KEYDOWN && g_hMain && (m.hwnd == g_hMain || IsChild(g_hMain, m.hwnd)) &&
            HandleKey(m.wParam))
            continue;
        if (!g_hMain || !IsDialogMessageW(g_hMain, &m)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
    }
    if (g_fUI) DeleteObject(g_fUI);
    if (g_fBig) DeleteObject(g_fBig);
    if (g_fMid) DeleteObject(g_fMid);
    Gdiplus::GdiplusShutdown(gdipToken);
    return 0;
}
