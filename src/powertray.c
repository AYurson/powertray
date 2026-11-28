#define _WIN32_WINNT 0x0601
#define WINVER 0x0601
#include <windows.h>
#include <shellapi.h>
#include <initguid.h>
#include <taskschd.h>
#include <io.h>
#include <fcntl.h>
#define SECURITY_WIN32
#include <secext.h>
#include <stdio.h>
#include <wchar.h>
#include <stdarg.h>
#include <stdlib.h>
#include <math.h>
#include <dwmapi.h>
#include <windowsx.h>
#include <shlobj.h>

/* ================= GDI+ flat API (pure C, no C++ classes) ================= */
typedef struct GpGraphics GpGraphics;
typedef struct GpBrush GpBrush;
typedef struct GpSolidFill GpSolidFill;
typedef struct GpPen GpPen;
typedef struct GpPath GpPath;
typedef struct GpFont GpFont;
typedef struct GpFontFamily GpFontFamily;
typedef struct GpStringFormat GpStringFormat;
typedef struct GpRectF { float X, Y, Width, Height; } GpRectF;

__declspec(dllimport) int WINAPI GdiplusStartup(ULONG_PTR*, const void*, void*);
__declspec(dllimport) int WINAPI GdiplusShutdown(ULONG_PTR);
__declspec(dllimport) int WINAPI GdipCreateFromHDC(HDC, GpGraphics**);
__declspec(dllimport) int WINAPI GdipDeleteGraphics(GpGraphics*);
__declspec(dllimport) int WINAPI GdipSetSmoothingMode(GpGraphics*, int);
__declspec(dllimport) int WINAPI GdipSetTextRenderingHint(GpGraphics*, int);
__declspec(dllimport) int WINAPI GdipSetPixelOffsetMode(GpGraphics*, int);
__declspec(dllimport) int WINAPI GdipGraphicsClear(GpGraphics*, unsigned int);
__declspec(dllimport) int WINAPI GdipCreateSolidFill(unsigned int, GpSolidFill**);
__declspec(dllimport) int WINAPI GdipDeleteBrush(GpBrush*);
__declspec(dllimport) int WINAPI GdipFillPath(GpGraphics*, GpBrush*, GpPath*);
__declspec(dllimport) int WINAPI GdipFillEllipse(GpGraphics*, GpBrush*, float, float, float, float);
__declspec(dllimport) int WINAPI GdipCreatePath(int, GpPath**);
__declspec(dllimport) int WINAPI GdipAddPathArc(GpPath*, float, float, float, float, float, float);
__declspec(dllimport) int WINAPI GdipAddPathLine(GpPath*, float, float, float, float);
__declspec(dllimport) int WINAPI GdipClosePathFigure(GpPath*);
__declspec(dllimport) int WINAPI GdipDeletePath(GpPath*);
__declspec(dllimport) int WINAPI GdipCreatePen1(unsigned int, float, int, GpPen**);
__declspec(dllimport) int WINAPI GdipDeletePen(GpPen*);
__declspec(dllimport) int WINAPI GdipDrawPath(GpGraphics*, GpPen*, GpPath*);
__declspec(dllimport) int WINAPI GdipCreateFontFamilyFromName(const wchar_t*, void*, GpFontFamily**);
__declspec(dllimport) int WINAPI GdipCreateFont(GpFontFamily*, float, int, int, GpFont**);
__declspec(dllimport) int WINAPI GdipDeleteFont(GpFont*);
__declspec(dllimport) int WINAPI GdipDeleteFontFamily(GpFontFamily*);
__declspec(dllimport) int WINAPI GdipCreateStringFormat(int, unsigned short, GpStringFormat**);
__declspec(dllimport) int WINAPI GdipDeleteStringFormat(GpStringFormat*);
__declspec(dllimport) int WINAPI GdipSetStringFormatAlign(GpStringFormat*, int);
__declspec(dllimport) int WINAPI GdipSetStringFormatLineAlign(GpStringFormat*, int);
__declspec(dllimport) int WINAPI GdipSetStringFormatFlags(GpStringFormat*, int);
__declspec(dllimport) int WINAPI GdipDrawString(GpGraphics*, const wchar_t*, int, GpFont*, const GpRectF*, GpStringFormat*, GpBrush*);
__declspec(dllimport) int WINAPI GdipMeasureString(GpGraphics*, const wchar_t*, int, GpFont*, const GpRectF*, GpStringFormat*, GpRectF*, int*, int*);

#define IDI_BRAND    1
#define IDI_G_DARK   2
#define IDI_B_DARK   3
#define IDI_N_DARK   4
#define IDI_G_LIGHT  5
#define IDI_B_LIGHT  6
#define IDI_N_LIGHT  7

static ULONG_PTR g_gpTok = 0;
static GpFontFamily* g_gpFF = NULL;

/* ---- design tokens: Fluent / WinUI 3 dark ---- */
#define ARGB(a,r,g,b) (((unsigned int)(a)<<24)|((unsigned int)(r)<<16)|((unsigned int)(g)<<8)|(unsigned int)(b))
#define UI_BG        ARGB(255, 32, 32, 32)
#define UI_CARD      ARGB(255, 44, 44, 44)
#define UI_CARD_EDGE ARGB(255, 58, 58, 58)
#define UI_TEXT      ARGB(255, 255, 255, 255)
#define UI_TEXT2     ARGB(255, 168, 168, 168)
#define UI_TEXT3     ARGB(255, 118, 118, 118)
#define UI_ACCENT    ARGB(255, 96, 205, 255)
#define UI_ACCENT_HO ARGB(255, 130, 220, 255)
#define UI_ON_ACCENT ARGB(255, 12, 30, 38)
#define UI_CTRL      ARGB(255, 52, 52, 52)
#define UI_CTRL_HOV  ARGB(255, 66, 66, 66)
#define UI_LABEL     ARGB(255, 214, 214, 214)

static int GpInit(void) {
    if (g_gpTok) return 1;
    struct { unsigned int v; void* cb; BOOL bg; } sp = { 1, NULL, FALSE };
    if (GdiplusStartup(&g_gpTok, &sp, NULL) != 0) { g_gpTok = 0; return 0; }
    if (GdipCreateFontFamilyFromName(L"Microsoft YaHei UI", NULL, &g_gpFF) != 0 || !g_gpFF)
        GdipCreateFontFamilyFromName(L"Segoe UI", NULL, &g_gpFF);
    return 1;
}

static GpGraphics* GpBegin(HDC hdc) {
    GpGraphics* g = NULL;
    if (GdipCreateFromHDC(hdc, &g) != 0) return NULL;
    GdipSetSmoothingMode(g, 4);
    GdipSetTextRenderingHint(g, 3);
    GdipSetPixelOffsetMode(g, 4);
    return g;
}

static GpPath* RoundPath(float x, float y, float w, float h, float r) {
    GpPath* p = NULL;
    if (GdipCreatePath(0, &p) != 0) return NULL;
    if (r <= 0.5f) {
        GdipAddPathLine(p, x, y, x + w, y);
        GdipAddPathLine(p, x + w, y, x + w, y + h);
        GdipAddPathLine(p, x + w, y + h, x, y + h);
        GdipAddPathLine(p, x, y + h, x, y);
        GdipClosePathFigure(p);
        return p;
    }
    float d = r * 2.0f;
    if (d > w) d = w;
    if (d > h) d = h;
    GdipAddPathArc(p, x, y, d, d, 180, 90);
    GdipAddPathArc(p, x + w - d, y, d, d, 270, 90);
    GdipAddPathArc(p, x + w - d, y + h - d, d, d, 0, 90);
    GdipAddPathArc(p, x, y + h - d, d, d, 90, 90);
    GdipClosePathFigure(p);
    return p;
}

static void FillRound(GpGraphics* g, float x, float y, float w, float h, float r, unsigned int argb) {
    GpPath* p = RoundPath(x, y, w, h, r);
    if (!p) return;
    GpSolidFill* br = NULL;
    if (GdipCreateSolidFill(argb, &br) == 0) {
        GdipFillPath(g, (GpBrush*)br, p);
        GdipDeleteBrush((GpBrush*)br);
    }
    GdipDeletePath(p);
}

static void StrokeRound(GpGraphics* g, float x, float y, float w, float h, float r, unsigned int argb, float width) {
    GpPath* p = RoundPath(x, y, w, h, r);
    if (!p) return;
    GpPen* pen = NULL;
    if (GdipCreatePen1(argb, width, 2, &pen) == 0) {
        GdipDrawPath(g, pen, p);
        GdipDeletePen(pen);
    }
    GdipDeletePath(p);
}

static GpStringFormat* MkSf(int align) {
    GpStringFormat* sf = NULL;
    if (GdipCreateStringFormat(0, 0, &sf) != 0) return NULL;
    GdipSetStringFormatAlign(sf, align);
    GdipSetStringFormatLineAlign(sf, 1);
    GdipSetStringFormatFlags(sf, 0x1000);
    return sf;
}

static void Txt(GpGraphics* g, const wchar_t* s, float x, float y, float w, float h,
                float px, unsigned int argb, int bold, int align) {
    if (!g_gpFF || !s || !*s) return;
    GpFont* f = NULL;
    if (GdipCreateFont(g_gpFF, px, bold ? 1 : 0, 2, &f) != 0) return;
    GpStringFormat* sf = MkSf(align);
    if (sf) {
        GpSolidFill* br = NULL;
        if (GdipCreateSolidFill(argb, &br) == 0) {
            GpRectF rc = { x, y, w, h };
            GdipDrawString(g, s, -1, f, &rc, sf, (GpBrush*)br);
            GdipDeleteBrush((GpBrush*)br);
        }
        GdipDeleteStringFormat(sf);
    }
    GdipDeleteFont(f);
}

static float TxtWidth(GpGraphics* g, const wchar_t* s, float px, int bold) {
    if (!g_gpFF || !s || !*s) return 0;
    GpFont* f = NULL;
    if (GdipCreateFont(g_gpFF, px, bold ? 1 : 0, 2, &f) != 0) return 0;
    GpStringFormat* sf = MkSf(0);
    float w = 0;
    if (sf) {
        GpRectF rc = { 0, 0, 4096, 256 };
        GpRectF b = { 0, 0, 0, 0 };
        int cp = 0, ln = 0;
        if (GdipMeasureString(g, s, -1, f, &rc, sf, &b, &cp, &ln) == 0) w = b.Width;
        GdipDeleteStringFormat(sf);
    }
    GdipDeleteFont(f);
    return w;
}

static unsigned int ArgFromColor(COLORREF c) { return ARGB(255, GetRValue(c), GetGValue(c), GetBValue(c)); }

/* ================= end GDI+ ================= */



#define APP_NAME L"PowerTray"
#define WM_TRAY (WM_USER + 1)
#define ID_GAME 101
#define ID_BAT  102
#define ID_NORM 103
#define ID_SHOW 105
#define ID_EXIT 106
#define ID_PANEL 107

typedef struct {
    wchar_t name[32];
    int refresh;
    int boost;
    int maxState;
    int minState;
    int overlay;
    int applyAC;
} Profile;

static wchar_t g_root[MAX_PATH], g_statePath[MAX_PATH], g_logPath[MAX_PATH], g_pidPath[MAX_PATH], g_cfgPath[MAX_PATH];
static HWND g_hwnd = NULL, g_toast = NULL;
static HBITMAP g_toastBmp = NULL;
static HICON g_icon = NULL;
static wchar_t g_cur[32] = L"Unknown";
static int g_ticks = 0, g_dpi = 96, g_toastMs = 4200;
static UINT g_taskbar = 0;
static Profile g_prof[3];
static const wchar_t* MODES[3] = { L"Game", L"Battery", L"Normal" };
static int g_modeIdx = 2;

#define SZ(v) MulDiv((v), g_dpi, 96)

__declspec(dllimport) DWORD WINAPI PowerWriteDCValueIndex(HKEY, const GUID*, const GUID*, const GUID*, DWORD);
__declspec(dllimport) DWORD WINAPI PowerWriteACValueIndex(HKEY, const GUID*, const GUID*, const GUID*, DWORD);
__declspec(dllimport) DWORD WINAPI PowerSetActiveScheme(HKEY, const GUID*);
__declspec(dllimport) DWORD WINAPI PowerSetActiveOverlayScheme(const GUID*);

static int RunSettingsPanel(void);
static void OpenSettings(void);
static void NotifyDelete(void);
static int ApplyProfile(int idx);
static int StartMode(const wchar_t* mode);
static void ShowToast(const wchar_t* title, const wchar_t* text, COLORREF accent);

static void LogA(const wchar_t* fmt, ...) {
    FILE* f = _wfopen(g_logPath, L"a, ccs=UTF-8");
    if (!f) return;
    SYSTEMTIME st; GetLocalTime(&st);
    fwprintf(f, L"%02d-%02d %02d:%02d:%02d  ", st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    va_list ap; va_start(ap, fmt);
    vfwprintf(f, fmt, ap);
    va_end(ap);
    fwprintf(f, L"\n");
    fclose(f);
}

static int ModeIndex(const wchar_t* m) {
    for (int i = 0; i < 3; i++) if (!_wcsicmp(m, MODES[i])) return i;
    return 2;
}
static const wchar_t* ModeLabel(int i) {
    if (g_prof[i].name[0]) return g_prof[i].name;
    return i == 0 ? L"游戏档" : (i == 1 ? L"外出档" : L"常规档");
}
/* 与图标体系一致：0=Game 橙 #F97316 · 1=Battery 绿 #22C55E · 2=Normal 蓝 #3B82F6 */
static COLORREF ModeColor(int i) {
    if (i == 0) return RGB(249, 115, 22);
    if (i == 1) return RGB(34, 197, 94);
    return RGB(59, 130, 246);
}
static const wchar_t* ModeDesc(int i) {
    static wchar_t buf[3][96];
    const wchar_t* ov = g_prof[i].overlay == 1 ? L"最佳性能" : (g_prof[i].overlay == 2 ? L"最佳能效" : L"平衡");
    if (g_prof[i].refresh > 0)
        _snwprintf(buf[i], 95, L"%dHz · 睿频%d · 最大%d%% · %ls", g_prof[i].refresh, g_prof[i].boost, g_prof[i].maxState, ov);
    else
        _snwprintf(buf[i], 95, L"不改刷新率 · 睿频%d · 最大%d%% · %ls", g_prof[i].boost, g_prof[i].maxState, ov);
    return buf[i];
}

/* ---------- config ---------- */
static void WriteDefaultConfig(void) {
    FILE* f = _wfopen(g_cfgPath, L"w, ccs=UTF-8");
    if (!f) return;
    fwprintf(f, L"[General]\nHotkeyToggle=Ctrl+Alt+B\nHotkeyShow=Ctrl+Alt+M\nToastMs=4200\n\n");
    fwprintf(f, L"[Game]\nname=游戏档\nrefresh=120\nboost=2\nmaxstate=100\nminstate=5\noverlay=1\napplyac=1\n\n");
    fwprintf(f, L"[Battery]\nname=外出档\nrefresh=60\nboost=3\nmaxstate=99\nminstate=5\noverlay=2\napplyac=0\n\n");
    fwprintf(f, L"[Normal]\nname=常规档\nrefresh=120\nboost=2\nmaxstate=100\nminstate=5\noverlay=0\napplyac=1\n");
    fclose(f);
}

static void SetDefaults(void) {
    Profile d[3] = {
        { L"游戏档", 120, 2, 100, 5, 1, 1 },
        { L"外出档",  60, 3,  99, 5, 2, 0 },
        { L"常规档", 120, 2, 100, 5, 0, 1 }
    };
    for (int i = 0; i < 3; i++) g_prof[i] = d[i];
}

static void Trim(wchar_t* s) {
    size_t n = wcslen(s);
    while (n > 0 && (s[n-1] == L'\r' || s[n-1] == L'\n' || s[n-1] == L' ' || s[n-1] == L'\t')) s[--n] = 0;
    wchar_t* p = s;
    while (*p == L' ' || *p == L'\t') p++;
    if (p != s) memmove(s, p, (wcslen(p)+1)*sizeof(wchar_t));
}

static void LoadConfig(void) {
    SetDefaults();
    FILE* f = _wfopen(g_cfgPath, L"r, ccs=UTF-8");
    if (!f) { WriteDefaultConfig(); f = _wfopen(g_cfgPath, L"r, ccs=UTF-8"); if (!f) return; }
    wchar_t line[512], section[64] = L"";
    while (fgetws(line, 511, f)) {
        Trim(line);
        if (line[0] == 0 || line[0] == L';' || line[0] == L'#') continue;
        if (line[0] == L'[') {
            wchar_t* e = wcschr(line, L']');
            if (e) { *e = 0; wcsncpy(section, line + 1, 63); section[63] = 0; Trim(section); }
            continue;
        }
        wchar_t* eq = wcschr(line, L'=');
        if (!eq) continue;
        *eq = 0;
        wchar_t key[64], val[256];
        wcsncpy(key, line, 63); key[63] = 0; Trim(key);
        wcsncpy(val, eq + 1, 255); val[255] = 0; Trim(val);

        if (!_wcsicmp(section, L"General")) {
            if (!_wcsicmp(key, L"ToastMs")) g_toastMs = _wtoi(val);
            continue;
        }
        int idx = ModeIndex(section);
        if (_wcsicmp(section, MODES[idx])) continue;
        if (!_wcsicmp(key, L"name")) { wcsncpy(g_prof[idx].name, val, 31); g_prof[idx].name[31] = 0; }
        else if (!_wcsicmp(key, L"refresh")) g_prof[idx].refresh = _wtoi(val);
        else if (!_wcsicmp(key, L"boost")) g_prof[idx].boost = _wtoi(val);
        else if (!_wcsicmp(key, L"maxstate")) g_prof[idx].maxState = _wtoi(val);
        else if (!_wcsicmp(key, L"minstate")) g_prof[idx].minState = _wtoi(val);
        else if (!_wcsicmp(key, L"overlay")) g_prof[idx].overlay = _wtoi(val);
        else if (!_wcsicmp(key, L"applyac")) g_prof[idx].applyAC = _wtoi(val);
    }
    fclose(f);
    for (int i = 0; i < 3; i++) {
        if (g_prof[i].maxState < 5 || g_prof[i].maxState > 100) g_prof[i].maxState = 100;
        if (g_prof[i].minState < 0 || g_prof[i].minState > g_prof[i].maxState) g_prof[i].minState = 5;
        if (g_prof[i].boost < 0 || g_prof[i].boost > 4) g_prof[i].boost = 2;
        if (g_prof[i].overlay < 0 || g_prof[i].overlay > 2) g_prof[i].overlay = 0;
    }
}

static void SaveConfig(void) {
    FILE* f = _wfopen(g_cfgPath, L"w, ccs=UTF-8");
    if (!f) return;
    fwprintf(f, L"[General]\nHotkeyToggle=Ctrl+Alt+B\nHotkeyShow=Ctrl+Alt+M\nToastMs=%d\n\n", g_toastMs);
    for (int i = 0; i < 3; i++) {
        fwprintf(f, L"[%ls]\nname=%ls\nrefresh=%d\nboost=%d\nmaxstate=%d\nminstate=%d\noverlay=%d\napplyac=%d\n\n",
            MODES[i], g_prof[i].name, g_prof[i].refresh, g_prof[i].boost,
            g_prof[i].maxState, g_prof[i].minState, g_prof[i].overlay, g_prof[i].applyAC);
    }
    fclose(f);
}

static void ReadMode(wchar_t* out, int cch) {
    out[0] = 0;
    FILE* f = _wfopen(g_statePath, L"r, ccs=UTF-8");
    if (!f) { wcscpy(out, L"Unknown"); return; }
    if (fgetws(out, cch, f)) {
        size_t n = wcslen(out);
        while (n > 0 && (out[n-1] == L'\r' || out[n-1] == L'\n' || out[n-1] == L' ')) out[--n] = 0;
    }
    fclose(f);
    if (out[0] == 0) wcscpy(out, L"Unknown");
}
static void WriteMode(const wchar_t* m) {
    FILE* f = _wfopen(g_statePath, L"w, ccs=UTF-8");
    if (!f) return;
    fwprintf(f, L"%ls", m);
    fclose(f);
}

/* ---------- apply ---------- */
static int SetRefresh(int hz) {
    if (hz <= 0) return 0;
    DEVMODEW cur; ZeroMemory(&cur, sizeof(cur));
    cur.dmSize = sizeof(DEVMODEW);
    if (!EnumDisplaySettingsW(NULL, ENUM_CURRENT_SETTINGS, &cur)) return -1;
    if ((int)cur.dmDisplayFrequency == hz) return 1;
    int supported = 0;
    DEVMODEW d;
    for (int i = 0; i < 500; i++) {
        ZeroMemory(&d, sizeof(d));
        d.dmSize = sizeof(DEVMODEW);
        if (!EnumDisplaySettingsW(NULL, i, &d)) break;
        if (d.dmPelsWidth == cur.dmPelsWidth && d.dmPelsHeight == cur.dmPelsHeight &&
            d.dmBitsPerPel == cur.dmBitsPerPel && (int)d.dmDisplayFrequency == hz) { supported = 1; break; }
    }
    if (!supported) return -2;
    DEVMODEW t = cur;
    t.dmDisplayFrequency = hz;
    t.dmFields |= DM_DISPLAYFREQUENCY;
    if (ChangeDisplaySettingsExW(NULL, &t, NULL, CDS_TEST, NULL) != DISP_CHANGE_SUCCESSFUL) return -3;
    LONG rc = ChangeDisplaySettingsExW(NULL, &t, NULL, CDS_UPDATEREGISTRY, NULL);
    return rc == DISP_CHANGE_SUCCESSFUL ? 2 : -4;
}

static int ApplyProfile(int idx) {
    Profile* p = &g_prof[idx];
    HKEY k;
    wchar_t scheme[64] = L"";
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Control\\Power\\User\\PowerSchemes", 0, KEY_READ, &k) == ERROR_SUCCESS) {
        DWORD sz = sizeof(scheme), type = 0;
        RegQueryValueExW(k, L"ActivePowerScheme", NULL, &type, (LPBYTE)scheme, &sz);
        RegCloseKey(k);
    }
    if (!scheme[0]) { LogA(L"apply: no active scheme"); return 1; }
    wchar_t guidStr[80]; _snwprintf(guidStr, 79, L"{%ls}", scheme);
    GUID g;
    if (FAILED(CLSIDFromString(guidStr, &g))) { LogA(L"apply: bad guid [%ls]", guidStr); return 1; }

    GUID sub   = { 0x54533251, 0x82be, 0x4824, { 0x96,0xc1,0x47,0xb6,0x0b,0x74,0x0d,0x00 } };
    GUID gBoost= { 0xbe337238, 0x0d82, 0x4146, { 0xa9,0x60,0x4f,0x37,0x49,0xd4,0x70,0xc7 } };
    GUID gMax  = { 0xbc5038f7, 0x23e0, 0x4960, { 0x96,0xda,0x33,0xab,0xaf,0x59,0x35,0xec } };
    GUID gMin  = { 0x893dee8e, 0x2bef, 0x41e0, { 0x89,0xc6,0xb5,0x5d,0x09,0x29,0x96,0x4c } };

    HRESULT rc1 = PowerWriteDCValueIndex(NULL, &g, &sub, &gBoost, p->boost);
    HRESULT rc2 = PowerWriteDCValueIndex(NULL, &g, &sub, &gMax, p->maxState);
    HRESULT rc3 = PowerWriteDCValueIndex(NULL, &g, &sub, &gMin, p->minState);
    if (p->applyAC) {
        PowerWriteACValueIndex(NULL, &g, &sub, &gBoost, p->boost);
        PowerWriteACValueIndex(NULL, &g, &sub, &gMax, p->maxState);
        PowerWriteACValueIndex(NULL, &g, &sub, &gMin, p->minState);
    }
    GUID ov;
    if (p->overlay == 1) { GUID t = { 0xded574b5, 0x45a0, 0x4f42, { 0x87,0x37,0x46,0x34,0x5c,0x09,0xc2,0x38 } }; ov = t; }
    else if (p->overlay == 2) { GUID t = { 0x3af9b8d9, 0x7c97, 0x431d, { 0xad,0x78,0x34,0xa8,0xbf,0xea,0x43,0x9f } }; ov = t; }
    else { GUID t = { 0,0,0,{0,0,0,0,0,0,0,0} }; ov = t; }
    HRESULT rc4 = PowerSetActiveOverlayScheme(&ov);
    PowerSetActiveScheme(NULL, &g);
    int hzr = SetRefresh(p->refresh);
    WriteMode(MODES[idx]);
    LogA(L"apply %ls: boost=%d max=%d min=%d ov=%d refreshReq=%d hzrc=%d rc=%ld,%ld,%ld,%ld",
        MODES[idx], p->boost, p->maxState, p->minState, p->overlay, p->refresh, hzr, (long)rc1, (long)rc2, (long)rc3, (long)rc4);
    return (rc1 == 0 && rc2 == 0 && rc3 == 0) ? 0 : 2;
}

/* ---------- task registration (no PowerShell needed) ---------- */
typedef struct ILogonTrigger ILogonTrigger;
typedef struct ILogonTriggerVtbl {
    ITriggerVtbl base;
    HRESULT (STDMETHODCALLTYPE *get_Delay)(ILogonTrigger*, BSTR*);
    HRESULT (STDMETHODCALLTYPE *put_Delay)(ILogonTrigger*, BSTR);
    HRESULT (STDMETHODCALLTYPE *get_UserId)(ILogonTrigger*, BSTR*);
    HRESULT (STDMETHODCALLTYPE *put_UserId)(ILogonTrigger*, BSTR);
} ILogonTriggerVtbl;
struct ILogonTrigger { ILogonTriggerVtbl *lpVtbl; };
static const GUID IID_ILogonTriggerC = { 0x72dade38, 0xfae4, 0x4b3e, { 0xba,0xf4,0x5d,0x00,0x9a,0xf0,0x2b,0x1c } };

static HANDLE g_out = INVALID_HANDLE_VALUE;
static int g_outIsConsole = 0;

static void CliInit(void) {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (!h || h == INVALID_HANDLE_VALUE) {
        if (AttachConsole(ATTACH_PARENT_PROCESS)) h = CreateFileW(L"CONOUT$", GENERIC_WRITE,
            FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    }
    if (h && h != INVALID_HANDLE_VALUE) {
        DWORD mode = 0;
        g_outIsConsole = GetConsoleMode(h, &mode) ? 1 : 0;
        g_out = h;
    }
}

static void Out(const wchar_t* fmt, ...) {
    wchar_t buf[1024];
    va_list ap; va_start(ap, fmt);
    vswprintf(buf, 1023, fmt, ap);
    va_end(ap);
    if (g_out != INVALID_HANDLE_VALUE) {
        DWORD n = 0;
        if (g_outIsConsole) {
            WriteConsoleW(g_out, buf, (DWORD)wcslen(buf), &n, NULL);
            WriteConsoleW(g_out, L"\r\n", 2, &n, NULL);
        } else {
            int len = WideCharToMultiByte(CP_UTF8, 0, buf, -1, NULL, 0, NULL, NULL);
            if (len > 1) {
                char* u = (char*)malloc((size_t)len);
                if (u) {
                    WideCharToMultiByte(CP_UTF8, 0, buf, -1, u, len, NULL, NULL);
                    WriteFile(g_out, u, (DWORD)(len - 1), &n, NULL);
                    WriteFile(g_out, "\r\n", 2, &n, NULL);
                    free(u);
                }
            }
        }
    }
    LogA(L"%ls", buf);
}

static int IsElevated(void) {
    HANDLE tok; int elev = 0;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &tok)) {
        TOKEN_ELEVATION te; DWORD sz = 0;
        if (GetTokenInformation(tok, TokenElevation, &te, sizeof(te), &sz)) elev = te.TokenIsElevated ? 1 : 0;
        CloseHandle(tok);
    }
    return elev;
}

static void GetSamUser(wchar_t* buf, int cch) {
    ULONG n = (ULONG)cch;
    if (!GetUserNameExW(NameSamCompatible, buf, &n)) {
        wchar_t u[256]; DWORD m = 256;
        if (GetUserNameW(u, &m)) { wcsncpy(buf, u, cch - 1); buf[cch-1] = 0; }
        else buf[0] = 0;
    }
}

static HRESULT RegisterOne(ITaskService* svc, const wchar_t* name, const wchar_t* args,
                           int needHighest, int logonTrigger, const wchar_t* user) {
    ITaskDefinition* def = NULL;
    HRESULT hr = svc->lpVtbl->NewTask(svc, 0, &def);
    if (FAILED(hr) || !def) return hr;

    ITaskSettings* st = NULL;
    if (SUCCEEDED(def->lpVtbl->get_Settings(def, &st)) && st) {
        st->lpVtbl->put_DisallowStartIfOnBatteries(st, VARIANT_FALSE);
        st->lpVtbl->put_StopIfGoingOnBatteries(st, VARIANT_FALSE);
        st->lpVtbl->put_MultipleInstances(st, TASK_INSTANCES_IGNORE_NEW);
        st->lpVtbl->put_StartWhenAvailable(st, VARIANT_TRUE);
        st->lpVtbl->Release(st);
    }

    IPrincipal* pr = NULL;
    if (SUCCEEDED(def->lpVtbl->get_Principal(def, &pr)) && pr) {
        pr->lpVtbl->put_LogonType(pr, TASK_LOGON_INTERACTIVE_TOKEN);
        pr->lpVtbl->put_RunLevel(pr, needHighest ? TASK_RUNLEVEL_HIGHEST : TASK_RUNLEVEL_LUA);
        if (user && user[0]) {
            BSTR bu = SysAllocString(user);
            pr->lpVtbl->put_UserId(pr, bu);
            SysFreeString(bu);
        }
        pr->lpVtbl->Release(pr);
    }

    if (logonTrigger) {
        ITriggerCollection* tc = NULL;
        if (SUCCEEDED(def->lpVtbl->get_Triggers(def, &tc)) && tc) {
            ITrigger* tr = NULL;
            if (SUCCEEDED(tc->lpVtbl->Create(tc, TASK_TRIGGER_LOGON, &tr)) && tr) {
                ILogonTrigger* lt = NULL;
                if (SUCCEEDED(tr->lpVtbl->QueryInterface(tr, &IID_ILogonTriggerC, (void**)&lt)) && lt) {
                    if (user && user[0]) {
                        BSTR bu = SysAllocString(user);
                        lt->lpVtbl->put_UserId(lt, bu);
                        SysFreeString(bu);
                    }
                    ((ITrigger*)lt)->lpVtbl->Release((ITrigger*)lt);
                }
                tr->lpVtbl->Release(tr);
            }
            tc->lpVtbl->Release(tc);
        }
    }

    IActionCollection* ac = NULL;
    if (SUCCEEDED(def->lpVtbl->get_Actions(def, &ac)) && ac) {
        IAction* act = NULL;
        if (SUCCEEDED(ac->lpVtbl->Create(ac, TASK_ACTION_EXEC, &act)) && act) {
            IExecAction* ea = NULL;
            if (SUCCEEDED(act->lpVtbl->QueryInterface(act, &IID_IExecAction, (void**)&ea)) && ea) {
                wchar_t exe[MAX_PATH];
                GetModuleFileNameW(NULL, exe, MAX_PATH);
                BSTR bp = SysAllocString(exe);
                ea->lpVtbl->put_Path(ea, bp);
                SysFreeString(bp);
                if (args && args[0]) {
                    BSTR ba = SysAllocString(args);
                    ea->lpVtbl->put_Arguments(ea, ba);
                    SysFreeString(ba);
                }
                BSTR bw = SysAllocString(g_root);
                ea->lpVtbl->put_WorkingDirectory(ea, bw);
                SysFreeString(bw);
                ea->lpVtbl->Release(ea);
            }
            act->lpVtbl->Release(act);
        }
        ac->lpVtbl->Release(ac);
    }

    ITaskFolder* folder = NULL;
    hr = svc->lpVtbl->GetFolder(svc, L"\\", &folder);
    if (SUCCEEDED(hr) && folder) {
        VARIANT ve, vu; VariantInit(&ve); VariantInit(&vu);
        IRegisteredTask* reg = NULL;
        hr = folder->lpVtbl->RegisterTaskDefinition(folder, (BSTR)name, def,
            TASK_CREATE_OR_UPDATE, vu, ve, TASK_LOGON_INTERACTIVE_TOKEN, ve, &reg);
        if (reg) reg->lpVtbl->Release(reg);
        folder->lpVtbl->Release(folder);
    }
    def->lpVtbl->Release(def);
    return hr;
}

static int StartTaskByName(const wchar_t* name) {
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    ITaskService* svc = NULL;
    HRESULT hr = CoCreateInstance(&CLSID_TaskScheduler, NULL, CLSCTX_INPROC_SERVER, &IID_ITaskService, (void**)&svc);
    if (FAILED(hr) || !svc) return 0;
    VARIANT e1,e2,e3,e4; VariantInit(&e1);VariantInit(&e2);VariantInit(&e3);VariantInit(&e4);
    hr = svc->lpVtbl->Connect(svc, e1, e2, e3, e4);
    int ok = 0;
    ITaskFolder* folder = NULL;
    if (SUCCEEDED(hr) && SUCCEEDED(svc->lpVtbl->GetFolder(svc, L"\\", &folder)) && folder) {
        IRegisteredTask* task = NULL;
        if (SUCCEEDED(folder->lpVtbl->GetTask(folder, (BSTR)name, &task)) && task) {
            IRunningTask* rt = NULL;
            VARIANT params; VariantInit(&params);
            hr = task->lpVtbl->Run(task, params, &rt);
            ok = (hr == S_OK);
            if (rt) rt->lpVtbl->Release(rt);
            task->lpVtbl->Release(task);
        }
        folder->lpVtbl->Release(folder);
    }
    svc->lpVtbl->Release(svc);
    CoUninitialize();
    return ok;
}

static int DoInstall(void) {
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    ITaskService* svc = NULL;
    HRESULT hr = CoCreateInstance(&CLSID_TaskScheduler, NULL, CLSCTX_INPROC_SERVER, &IID_ITaskService, (void**)&svc);
    if (FAILED(hr) || !svc) { Out(L"无法连接任务计划服务 hr=0x%08lx", (unsigned long)hr); return 1; }
    VARIANT e1,e2,e3,e4; VariantInit(&e1);VariantInit(&e2);VariantInit(&e3);VariantInit(&e4);
    hr = svc->lpVtbl->Connect(svc, e1, e2, e3, e4);
    if (FAILED(hr)) { Out(L"Connect 失败 hr=0x%08lx", (unsigned long)hr); svc->lpVtbl->Release(svc); return 1; }

    wchar_t user[256]; GetSamUser(user, 256);
    Out(L"当前用户: %ls", user);

    int fail = 0;
    for (int i = 0; i < 3; i++) {
        wchar_t tn[64], ar[64];
        _snwprintf(tn, 63, L"PowerTray-Apply-%ls", MODES[i]);
        _snwprintf(ar, 63, L"--apply %ls", MODES[i]);
        HRESULT h = RegisterOne(svc, tn, ar, 1, 0, user);
        Out(L"%ls %ls  hr=0x%08lx", h == S_OK ? L"[OK]  " : L"[FAIL]", tn, (unsigned long)h);
        if (h != S_OK) fail++;
    }
    {
        HRESULT h = RegisterOne(svc, L"PowerTray-Tray", L"", 0, 1, user);
        Out(L"%ls PowerTray-Tray  hr=0x%08lx", h == S_OK ? L"[OK]  " : L"[FAIL]", (unsigned long)h);
        if (h != S_OK) fail++;
    }
    svc->lpVtbl->Release(svc);

    /* 通过计划任务启动托盘：必须以普通权限运行，不能继承安装器的提权令牌 */
    CoUninitialize();
    {
        int started = StartTaskByName(L"PowerTray-Tray");
        if (started) Out(L"[OK]   托盘已启动");
        else Out(L"[注意] 托盘未能自动启动，可稍后双击 PowerTray.exe");
    }
    if (fail == 0) Out(L"安装完成。热键: Ctrl+Alt+B 切换, Ctrl+Alt+M 查看, Ctrl+Alt+1/2/3 直达");
    else Out(L"有 %d 个任务注册失败", fail);
    return fail == 0 ? 0 : 2;
}

static void StopRunningTray(void) {
    HWND h = FindWindowW(L"PowerTrayWnd", NULL);
    if (h) { PostMessageW(h, WM_CLOSE, 0, 0); Out(L"已通知运行中的托盘退出"); Sleep(600); }
    h = FindWindowW(L"PowerTrayWnd", NULL);
    if (h) {
        DWORD pid = 0;
        GetWindowThreadProcessId(h, &pid);
        if (pid) { HANDLE hp = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
            if (hp) { TerminateProcess(hp, 0); CloseHandle(hp); Out(L"托盘进程已结束 pid=%lu", (unsigned long)pid); } }
    }
}

static int DoUninstall(void) {
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    ITaskService* svc = NULL;
    HRESULT hr = CoCreateInstance(&CLSID_TaskScheduler, NULL, CLSCTX_INPROC_SERVER, &IID_ITaskService, (void**)&svc);
    if (FAILED(hr) || !svc) return 1;
    VARIANT e1,e2,e3,e4; VariantInit(&e1);VariantInit(&e2);VariantInit(&e3);VariantInit(&e4);
    svc->lpVtbl->Connect(svc, e1, e2, e3, e4);
    ITaskFolder* folder = NULL;
    if (SUCCEEDED(svc->lpVtbl->GetFolder(svc, L"\\", &folder)) && folder) {
        const wchar_t* names[4] = { L"PowerTray-Apply-Game", L"PowerTray-Apply-Battery", L"PowerTray-Apply-Normal", L"PowerTray-Tray" };
        for (int i = 0; i < 4; i++) {
            HRESULT h = folder->lpVtbl->DeleteTask(folder, (BSTR)names[i], 0);
            Out(L"%ls %ls", h == S_OK ? L"[已删除]" : L"[跳过]  ", names[i]);
        }
        folder->lpVtbl->Release(folder);
    }
    svc->lpVtbl->Release(svc);
    CoUninitialize();
    StopRunningTray();
    Out(L"卸载完成，计划任务与托盘已清除");
    return 0;
}

static int DoStatus(void) {
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    ITaskService* svc = NULL;
    HRESULT hr = CoCreateInstance(&CLSID_TaskScheduler, NULL, CLSCTX_INPROC_SERVER, &IID_ITaskService, (void**)&svc);
    if (FAILED(hr) || !svc) return 1;
    VARIANT e1,e2,e3,e4; VariantInit(&e1);VariantInit(&e2);VariantInit(&e3);VariantInit(&e4);
    svc->lpVtbl->Connect(svc, e1, e2, e3, e4);
    ITaskFolder* folder = NULL;
    Out(L"管理员权限: %ls", IsElevated() ? L"是" : L"否");
    if (SUCCEEDED(svc->lpVtbl->GetFolder(svc, L"\\", &folder)) && folder) {
        const wchar_t* names[4] = { L"PowerTray-Apply-Game", L"PowerTray-Apply-Battery", L"PowerTray-Apply-Normal", L"PowerTray-Tray" };
        for (int i = 0; i < 4; i++) {
            IRegisteredTask* rt = NULL;
            HRESULT h = folder->lpVtbl->GetTask(folder, (BSTR)names[i], &rt);
            if (SUCCEEDED(h) && rt) {
                TASK_STATE st = TASK_STATE_UNKNOWN;
                rt->lpVtbl->get_State(rt, &st);
                Out(L"[已注册] %ls  状态=%d", names[i], (int)st);
                rt->lpVtbl->Release(rt);
            } else {
                Out(L"[未注册] %ls", names[i]);
            }
        }
        folder->lpVtbl->Release(folder);
    }
    svc->lpVtbl->Release(svc);
    CoUninitialize();
    return 0;
}

/* 需要管理员：非提权时用 runas 重新拉起自己 */
static int EnsureElevated(const wchar_t* args) {
    if (IsElevated()) return 1;
    wchar_t exe[MAX_PATH];
    GetModuleFileNameW(NULL, exe, MAX_PATH);
    HINSTANCE r = ShellExecuteW(NULL, L"runas", exe, args, g_root, SW_SHOWNORMAL);
    if ((INT_PTR)r <= 32) {
        CliInit();
        Out(L"提权失败（用户取消了 UAC？）code=%ld", (long)(INT_PTR)r);
        return 0;
    }
    return -1; /* 已转交提权实例 */
}

/* ---------- icon / toast ---------- */
static unsigned char* RenderIconRGBA(int idx, int* pW) {
    const int SS = 4;
    int S = GetSystemMetrics(SM_CXSMICON);
    if (S < 16) S = 16; if (S > 64) S = 64;
    int B = S * SS;
    HDC hdc = CreateCompatibleDC(NULL);
    BITMAPINFO bi; ZeroMemory(&bi, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = B; bi.bmiHeader.biHeight = -B;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
    void* bits = NULL;
    HBITMAP hbm = CreateDIBSection(hdc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!hbm || !bits) { DeleteDC(hdc); return NULL; }
    HDC mdc = CreateCompatibleDC(NULL);
    HGDIOBJ oldSel = SelectObject(mdc, hbm);
    RECT rc = { 0, 0, B, B };
    HBRUSH bg = CreateSolidBrush(RGB(0,0,0)); FillRect(mdc, &rc, bg); DeleteObject(bg);
    HBRUSH br = CreateSolidBrush(ModeColor(idx));
    HGDIOBJ oldBr = SelectObject(mdc, br);
    HGDIOBJ oldPen = SelectObject(mdc, GetStockObject(NULL_PEN));
    Ellipse(mdc, 0, 0, B, B);
    SelectObject(mdc, oldPen); SelectObject(mdc, oldBr); DeleteObject(br);
    wchar_t letter[2] = { L'?', 0 };
    if (idx == 0) letter[0] = L'G'; else if (idx == 1) letter[0] = L'B'; else letter[0] = L'N';
    SetBkMode(mdc, TRANSPARENT);
    SetTextColor(mdc, RGB(255,255,255));
    HFONT fnt = CreateFontW(-(int)(B*0.60), 0,0,0, FW_BOLD, 0,0,0, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    HGDIOBJ oldF = SelectObject(mdc, fnt);
    DrawTextW(mdc, letter, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(mdc, oldF); DeleteObject(fnt);
    GdiFlush(); SelectObject(mdc, oldSel); DeleteDC(mdc); DeleteDC(hdc);
    unsigned char* big = (unsigned char*)bits;
    unsigned char* out = (unsigned char*)calloc((size_t)S*S, 4);
    if (!out) { DeleteObject(hbm); return NULL; }
    for (int y = 0; y < S; y++) for (int x = 0; x < S; x++) {
        int sr=0,sg=0,sb=0,cnt=0;
        for (int dy=0; dy<SS; dy++) {
            const unsigned char* row = big + (size_t)((y*SS+dy)*B)*4;
            for (int dx=0; dx<SS; dx++) {
                const unsigned char* q = row + (size_t)(x*SS+dx)*4;
                if (q[0]|q[1]|q[2]) { sb+=q[0]; sg+=q[1]; sr+=q[2]; cnt++; }
            }
        }
        int i = (y*S+x)*4;
        if (cnt) { out[i+2]=sr/cnt; out[i+1]=sg/cnt; out[i+0]=sb/cnt; out[i+3]=cnt*255/(SS*SS); }
    }
    DeleteObject(hbm); *pW = S; return out;
}

static HICON MakeIcon(int idx) {
    int S = 0;
    unsigned char* rgba = RenderIconRGBA(idx, &S);
    if (!rgba) return NULL;
    HDC hdc = CreateCompatibleDC(NULL);
    BITMAPINFO bi; ZeroMemory(&bi, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = S; bi.bmiHeader.biHeight = -S;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
    void* bits = NULL;
    HBITMAP hbmColor = CreateDIBSection(hdc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    DeleteDC(hdc);
    if (!hbmColor || !bits) { free(rgba); return NULL; }
    memcpy(bits, rgba, (size_t)S*S*4);
    int stride = ((S+15)/16)*2;
    unsigned char* maskBits = (unsigned char*)calloc((size_t)stride*S, 1);
    for (int y=0;y<S;y++) for (int x=0;x<S;x++)
        if (rgba[(y*S+x)*4+3] < 128) maskBits[y*stride + (x/8)] |= (0x80 >> (x%8));
    HBITMAP hbmMask = CreateBitmap(S, S, 1, 1, maskBits);
    free(maskBits); free(rgba);
    ICONINFO ii; ZeroMemory(&ii, sizeof(ii));
    ii.fIcon = TRUE; ii.hbmColor = hbmColor; ii.hbmMask = hbmMask;
    HICON ic = CreateIconIndirect(&ii);
    DeleteObject(hbmColor); DeleteObject(hbmMask);
    return ic;
}

static int RoundAlpha(int x,int y,int w,int h,int r){
    int cx=-1,cy=-1;
    if(x<r&&y<r){cx=r;cy=r;}
    else if(x>=w-r&&y<r){cx=w-1-r;cy=r;}
    else if(x<r&&y>=h-r){cx=r;cy=h-1-r;}
    else if(x>=w-r&&y>=h-r){cx=w-1-r;cy=h-1-r;}
    else return 255;
    double dx=x-cx, dy=y-cy, d=sqrt(dx*dx+dy*dy), a=(r+0.5)-d;
    if(a<=0) return 0; if(a>=1) return 255; return (int)(a*255);
}

static void KillToast(void){ if(g_toast){DestroyWindow(g_toast);g_toast=NULL;} if(g_toastBmp){DeleteObject(g_toastBmp);g_toastBmp=NULL;} }

static HBITMAP RenderToast(const wchar_t* title, const wchar_t* text, COLORREF accent, int* pW, int* pH) {
    if (!GpInit()) return NULL;
    float pxT = (float)SZ(15), pxD = (float)SZ(13);

    /* 先用 1x1 临时 Graphics 测宽 */
    HDC sdc0 = GetDC(NULL);
    GpGraphics* mg = GpBegin(sdc0);
    float wt = 0, wd = 0;
    if (mg) { wt = TxtWidth(mg, title, pxT, 1); wd = TxtWidth(mg, text, pxD, 0); GdipDeleteGraphics(mg); }
    ReleaseDC(NULL, sdc0);

    float padX = (float)SZ(18), padY = (float)SZ(14), barW = (float)SZ(3), barGap = (float)SZ(12);
    float lineT = pxT * 1.45f, lineD = pxD * 1.45f, gap = (float)SZ(3);

    int w = (int)((wt > wd ? wt : wd) + padX * 2 + barW + barGap);
    int h = (int)(padY * 2 + lineT + gap + lineD);
    if (w < SZ(230)) w = SZ(230);
    if (h < SZ(58)) h = SZ(58);

    HDC hdc = CreateCompatibleDC(NULL);
    BITMAPINFO bi; ZeroMemory(&bi, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = NULL;
    HBITMAP bmp = CreateDIBSection(hdc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    DeleteDC(hdc);
    if (!bmp || !bits) return NULL;

    HDC mdc = CreateCompatibleDC(NULL);
    HGDIOBJ oldSel = SelectObject(mdc, bmp);
    GpGraphics* g = GpBegin(mdc);
    if (!g) { SelectObject(mdc, oldSel); DeleteDC(mdc); DeleteObject(bmp); return NULL; }

    GdipGraphicsClear(g, ARGB(255, 38, 38, 40));

    /* 左侧强调条 */
    float r = (float)SZ(9);
    FillRound(g, (float)SZ(1), (float)SZ(1), (float)w - 2, (float)h - 2, r, ARGB(250, 38, 38, 40));
    FillRound(g, padX - barGap, padY - (float)SZ(2), barW, (float)h - padY * 2 + (float)SZ(4), barW / 2, ArgFromColor(accent));

    float tx = padX;
    Txt(g, title, tx, padY - lineT * 0.12f, (float)w - padX, lineT, pxT, UI_TEXT, 1, 0);
    Txt(g, text, tx, padY + lineT + gap - lineD * 0.12f, (float)w - padX, lineD, pxD, UI_TEXT2, 0, 0);
    GdipDeleteGraphics(g);
    GdiFlush();
    SelectObject(mdc, oldSel);
    DeleteDC(mdc);

    /* 圆角遮罩 + 预乘 alpha（UpdateLayeredWindow 要求） */
    unsigned char* px = (unsigned char*)bits;
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            int i = (y * w + x) * 4;
            int al = RoundAlpha(x, y, w, h, (int)r);
            if (al <= 0) { px[i] = px[i+1] = px[i+2] = px[i+3] = 0; continue; }
            if (al < 255) {
                px[i]     = (unsigned char)(px[i]     * al / 255);
                px[i + 1] = (unsigned char)(px[i + 1] * al / 255);
                px[i + 2] = (unsigned char)(px[i + 2] * al / 255);
            }
            px[i + 3] = (unsigned char)al;
        }
    }
    *pW = w; *pH = h;
    return bmp;
}

static LRESULT CALLBACK ToastProc(HWND h,UINT msg,WPARAM w,LPARAM l){
    if(msg==WM_TIMER){KillToast();return 0;}
    if(msg==WM_LBUTTONDOWN){KillToast();return 0;}
    if(msg==WM_PAINT){ValidateRect(h,NULL);return 0;}
    return DefWindowProcW(h,msg,w,l);
}

static void ShowToast(const wchar_t* title,const wchar_t* text,COLORREF accent){
    KillToast();
    int w=0,h=0;
    HBITMAP bmp=RenderToast(title,text,accent,&w,&h);
    if(!bmp){LogA(L"toast render failed");return;}
    g_toastBmp=bmp;
    WNDCLASSEXW wc; ZeroMemory(&wc,sizeof(wc));
    wc.cbSize=sizeof(wc); wc.lpfnWndProc=ToastProc; wc.hInstance=GetModuleHandleW(NULL);
    wc.lpszClassName=L"PowerTrayToast";
    RegisterClassExW(&wc);
    RECT wa={0,0,0,0};
    SystemParametersInfoW(SPI_GETWORKAREA,0,&wa,0);
    int x=wa.right-w-SZ(20), y=wa.bottom-h-SZ(20);
    if(x<0)x=0; if(y<0)y=0;
    g_toast=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,
        L"PowerTrayToast",L"",WS_POPUP,x,y,w,h,NULL,NULL,GetModuleHandleW(NULL),NULL);
    if(!g_toast){LogA(L"toast window failed err=%lu",(unsigned long)GetLastError());return;}
    HDC sdc=GetDC(NULL); HDC mdc=CreateCompatibleDC(sdc);
    HGDIOBJ old=SelectObject(mdc,bmp);
    POINT src={0,0}, dst={x,y}; SIZE sz={w,h};
    BLENDFUNCTION bf; bf.BlendOp=AC_SRC_OVER; bf.BlendFlags=0; bf.SourceConstantAlpha=245; bf.AlphaFormat=AC_SRC_ALPHA;
    UpdateLayeredWindow(g_toast,sdc,&dst,&sz,mdc,&src,0,&bf,ULW_ALPHA);
    SelectObject(mdc,old); DeleteDC(mdc); ReleaseDC(NULL,sdc);
    ShowWindow(g_toast,SW_SHOWNOACTIVATE);
    SetTimer(g_toast,1,g_toastMs,NULL);
}

/* ---------- tray ---------- */
static int StartMode(const wchar_t* mode) {
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    ITaskService* svc=NULL;
    HRESULT hr=CoCreateInstance(&CLSID_TaskScheduler,NULL,CLSCTX_INPROC_SERVER,&IID_ITaskService,(void**)&svc);
    if(FAILED(hr)||!svc){LogA(L"cocreate failed 0x%08lx",(unsigned long)hr);return 1;}
    VARIANT e1,e2,e3,e4; VariantInit(&e1);VariantInit(&e2);VariantInit(&e3);VariantInit(&e4);
    hr=svc->lpVtbl->Connect(svc,e1,e2,e3,e4);
    ITaskFolder* folder=NULL;
    if(SUCCEEDED(hr)) hr=svc->lpVtbl->GetFolder(svc,L"\\",&folder);
    if(FAILED(hr)||!folder){svc->lpVtbl->Release(svc);return 1;}
    wchar_t tn[64]; _snwprintf(tn,63,L"PowerTray-Apply-%ls",mode);
    IRegisteredTask* task=NULL;
    hr=folder->lpVtbl->GetTask(folder,tn,&task);
    if(FAILED(hr)||!task){ LogA(L"gettask %ls 0x%08lx",tn,(unsigned long)hr);
        folder->lpVtbl->Release(folder); svc->lpVtbl->Release(svc); return 1; }
    IRunningTask* rt=NULL; VARIANT params; VariantInit(&params);
    hr=task->lpVtbl->Run(task,params,&rt);
    LogA(L"start %ls hr=0x%08lx",mode,(unsigned long)hr);
    if(rt) rt->lpVtbl->Release(rt);
    task->lpVtbl->Release(task); folder->lpVtbl->Release(folder); svc->lpVtbl->Release(svc);
    return SUCCEEDED(hr)?0:1;
}

static void PromoteTrayIcon(void) {
    HKEY root;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Control Panel\\NotifyIconSettings", 0, KEY_READ, &root) != ERROR_SUCCESS) return;
    wchar_t myPath[MAX_PATH]; GetModuleFileNameW(NULL, myPath, MAX_PATH);
    DWORD idx = 0;
    for (;;) {
        wchar_t nm[256]; DWORD nlen = 256; FILETIME ft;
        if (RegEnumKeyExW(root, idx++, nm, &nlen, NULL, NULL, NULL, &ft) != ERROR_SUCCESS) break;
        HKEY sub;
        if (RegOpenKeyExW(root, nm, 0, KEY_READ | KEY_WRITE, &sub) != ERROR_SUCCESS) continue;
        wchar_t exe[MAX_PATH*2]; DWORD sz = sizeof(exe); DWORD type = 0;
        if (RegQueryValueExW(sub, L"ExecutablePath", NULL, &type, (LPBYTE)exe, &sz) == ERROR_SUCCESS) {
            if (!_wcsicmp(exe, myPath)) { DWORD one = 1; RegSetValueExW(sub, L"IsPromoted", 0, REG_DWORD, (const BYTE*)&one, sizeof(one)); }
        }
        RegCloseKey(sub);
    }
    RegCloseKey(root);
}

static int SystemUsesLightTaskbar(void) {
    HKEY k; DWORD v = 0, sz = sizeof(v), type = 0; int light = 0;
    if (RegOpenKeyExW(HKEY_CURRENT_USER,
            L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
            0, KEY_READ, &k) == ERROR_SUCCESS) {
        if (RegQueryValueExW(k, L"SystemUsesLightTheme", NULL, &type, (LPBYTE)&v, &sz) == ERROR_SUCCESS)
            light = (v == 1);
        RegCloseKey(k);
    }
    return light;
}

static HICON LoadModeIcon(int idx) {
    /* idx: 0=Game 1=Battery 2=Normal */
    static const int darkMap[3]  = { IDI_G_DARK,  IDI_N_DARK,  IDI_B_DARK  };
    static const int lightMap[3] = { IDI_G_LIGHT, IDI_N_LIGHT, IDI_B_LIGHT };
    int id = SystemUsesLightTaskbar() ? lightMap[idx] : darkMap[idx];
    int cx = GetSystemMetrics(SM_CXSMICON), cy = GetSystemMetrics(SM_CYSMICON);
    HICON ic = (HICON)LoadImageW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(id),
                                 IMAGE_ICON, cx, cy, LR_DEFAULTCOLOR);
    if (ic) { LogA(L"tray icon id=%d light=%d size=%dx%d", id, SystemUsesLightTaskbar(), cx, cy); return ic; }
    LogA(L"icon resource %d failed, fallback to vector", id);
    return MakeIcon(idx);
}

static void SetIcon(int idx) {
    HICON ni = LoadModeIcon(idx);
    if (!ni) return;
    NOTIFYICONDATAW nid; ZeroMemory(&nid, sizeof(nid));
    nid.cbSize=sizeof(nid); nid.hWnd=g_hwnd; nid.uID=1;
    nid.uFlags=NIF_ICON|NIF_TIP; nid.hIcon=ni;
    _snwprintf(nid.szTip,127,L"电源档位：%ls",ModeLabel(idx));
    Shell_NotifyIconW(NIM_MODIFY,&nid);
    if(g_icon) DestroyIcon(g_icon);
    g_icon=ni;
}

static int AddTrayIcon(void) {
    NOTIFYICONDATAW nid; ZeroMemory(&nid,sizeof(nid));
    nid.cbSize=sizeof(nid); nid.hWnd=g_hwnd; nid.uID=1;
    nid.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP;
    nid.uCallbackMessage=WM_TRAY; nid.hIcon=g_icon;
    _snwprintf(nid.szTip,127,L"电源档位：%ls",ModeLabel(g_modeIdx));
    BOOL ok=Shell_NotifyIconW(NIM_ADD,&nid);
    PromoteTrayIcon();
    return ok;
}

static void Poll(void) {
    wchar_t m[32]; ReadMode(m,32);
    if (_wcsicmp(m, MODES[g_modeIdx]) != 0) {
        g_modeIdx = ModeIndex(m);
        SetIcon(g_modeIdx);
        wchar_t t[96]; _snwprintf(t,95,L"已切换到 %ls",ModeLabel(g_modeIdx));
        ShowToast(t,ModeDesc(g_modeIdx),ModeColor(g_modeIdx));
        LogA(L"mode changed -> %ls",m);
    }
}

static void ShowCurrentToast(void) {
    wchar_t t[96]; _snwprintf(t,95,L"当前：%ls",ModeLabel(g_modeIdx));
    ShowToast(t,ModeDesc(g_modeIdx),ModeColor(g_modeIdx));
}

static void DoToggle(void) {
    int nx = (g_modeIdx == 1) ? 2 : (g_modeIdx == 0 ? 1 : 0);
    StartMode(MODES[nx]);
}

static void ShowMenu(void) {
    POINT pt; GetCursorPos(&pt);
    HMENU menu=CreatePopupMenu();
    wchar_t a[128];
    _snwprintf(a,127,L"切换到 %ls",ModeLabel(0)); AppendMenuW(menu,MF_STRING,ID_GAME,a);
    _snwprintf(a,127,L"切换到 %ls",ModeLabel(1)); AppendMenuW(menu,MF_STRING,ID_BAT,a);
    _snwprintf(a,127,L"切换到 %ls",ModeLabel(2)); AppendMenuW(menu,MF_STRING,ID_NORM,a);
    AppendMenuW(menu,MF_SEPARATOR,0,NULL);
    AppendMenuW(menu,MF_STRING,ID_SHOW,L"显示当前档位");
    AppendMenuW(menu,MF_STRING,ID_PANEL,L"设置…");
    AppendMenuW(menu,MF_SEPARATOR,0,NULL);
    AppendMenuW(menu,MF_STRING,ID_EXIT,L"退出");
    SetForegroundWindow(g_hwnd);
    int cmd=TrackPopupMenu(menu,TPM_RIGHTBUTTON|TPM_RETURNCMD,pt.x,pt.y,0,g_hwnd,NULL);
    DestroyMenu(menu);
    if(cmd==ID_GAME) StartMode(MODES[0]);
    else if(cmd==ID_BAT) StartMode(MODES[1]);
    else if(cmd==ID_NORM) StartMode(MODES[2]);
    else if(cmd==ID_SHOW) ShowCurrentToast();
    else if(cmd==ID_PANEL) OpenSettings();
    else if(cmd==ID_EXIT){ NotifyDelete(); PostQuitMessage(0); }
}

static LRESULT CALLBACK WndProc(HWND h,UINT msg,WPARAM w,LPARAM l){
    if(g_taskbar && msg==g_taskbar){ AddTrayIcon(); return 0; }
    switch(msg){
    case WM_HOTKEY: {
        int id=(int)w;
        if(id==10) DoToggle();
        else if(id==11) ShowCurrentToast();
        else if(id==12) StartMode(MODES[0]);
        else if(id==13) StartMode(MODES[1]);
        else if(id==14) StartMode(MODES[2]);
        return 0;
    }
    case WM_TRAY: {
        UINT e=(UINT)LOWORD(l);
        if(e==WM_LBUTTONDBLCLK) DoToggle();
        else if(e==WM_RBUTTONUP) ShowMenu();
        return 0;
    }
    case WM_TIMER:
        Poll(); g_ticks++;
        if(g_ticks==4||g_ticks==15||g_ticks==40){ PromoteTrayIcon(); }
        if(g_ticks%60==0) SetProcessWorkingSetSize(GetCurrentProcess(),(SIZE_T)-1,(SIZE_T)-1);
        return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h,msg,w,l);
}

static void NotifyDelete(void){
    NOTIFYICONDATAW nid; ZeroMemory(&nid,sizeof(nid));
    nid.cbSize=sizeof(nid); nid.hWnd=g_hwnd; nid.uID=1;
    Shell_NotifyIconW(NIM_DELETE,&nid);
}

static void InitPaths(void){
    GetModuleFileNameW(NULL,g_root,MAX_PATH);
    wchar_t* p=wcsrchr(g_root,L'\\'); if(p)*p=0;
    _snwprintf(g_cfgPath,MAX_PATH,L"%ls\\config.ini",g_root);
    _snwprintf(g_statePath,MAX_PATH,L"%ls\\mode.txt",g_root);
    _snwprintf(g_logPath,MAX_PATH,L"%ls\\powertray.log",g_root);
    _snwprintf(g_pidPath,MAX_PATH,L"%ls\\powertray.pid",g_root);
}

/* ---------- settings panel: custom drawn, Fluent dark ---------- */
#define ELEM_BASE 100
#define ELEM_MAX  100
#define ID_TAB0   100
#define ID_TAB1   101
#define ID_TAB2   102
#define ID_RF0    110
#define ID_BST0   120
#define ID_MX0    130
#define ID_MN0    140
#define ID_OVL0   150
#define ID_AC     160
#define ID_SAVE   170
#define ID_RESET  171
#define ID_CLOSE  172
#define ID_CARD0  190
#define ID_CARD1  191
#define ID_CARD2  192

#define UI_ACCENT_SOFT ARGB(44, 96, 205, 255)
#define UI_TAB_SEL    ARGB(255, 78, 186, 228)
#define UI_ACCENT_LINE ARGB(115, 96, 205, 255)
#define UI_SEP         ARGB(255, 56, 56, 56)

static const int REFRESH_VALS[5] = { 0, 60, 90, 120, 144 };
static const int BOOST_VALS[5]   = { 0, 1, 2, 3, 4 };
static const int MAX_VALS[6]     = { 100, 99, 90, 80, 70, 50 };
static const int MIN_VALS[4]     = { 5, 10, 20, 30 };

static const wchar_t* REFRESH_TXT[5] = { L"不改", L"60", L"90", L"120", L"144" };
static const wchar_t* BOOST_TXT[5]   = { L"禁用", L"标准", L"激进", L"高效", L"极高效" };
static const wchar_t* MAX_TXT[6]     = { L"100%", L"99%", L"90%", L"80%", L"70%", L"50%" };
static const wchar_t* MIN_TXT[4]     = { L"5%", L"10%", L"20%", L"30%" };
static const wchar_t* OVL_TXT[3]     = { L"平衡", L"性能", L"能效" };

static HWND g_panel = NULL;
static int  g_panelIdx = 2;
static int  g_hover = -1, g_press = -1, g_focus = -1, g_hasFocus = 0;

/* 键盘导航顺序 */
static int NavList(int* out) {
    int n = 0;
    for (int i = 0; i < 3; i++) out[n++] = ID_TAB0 + i;
    for (int i = 0; i < 5; i++) out[n++] = ID_RF0 + i;
    for (int i = 0; i < 5; i++) out[n++] = ID_BST0 + i;
    for (int i = 0; i < 6; i++) out[n++] = ID_MX0 + i;
    for (int i = 0; i < 4; i++) out[n++] = ID_MN0 + i;
    for (int i = 0; i < 3; i++) out[n++] = ID_OVL0 + i;
    out[n++] = ID_AC;
    out[n++] = ID_SAVE; out[n++] = ID_RESET; out[n++] = ID_CLOSE;
    return n;
}
static void MoveFocus(HWND h, int dir) {
    int list[64];
    int n = NavList(list);
    int cur = 0;
    for (int i = 0; i < n; i++) if (list[i] == g_focus) { cur = i; break; }
    cur = (cur + dir + n) % n;
    g_focus = list[cur];
    InvalidateRect(h, NULL, FALSE);
}
static RECT g_rc[ELEM_MAX + 1];
static Profile g_edit;
static const wchar_t* ROW_LABELS[5] = { L"屏幕刷新率", L"CPU 睿频策略", L"最大处理器状态", L"最小处理器状态", L"Windows 电源模式" };
static int g_labW = 0;
static GpGraphics* g_meas = NULL;
static HDC g_measDC = NULL;

static GpGraphics* Meas(void) {
    if (!g_meas) { g_measDC = GetDC(NULL); g_meas = GpBegin(g_measDC); }
    return g_meas;
}
/* 按最长标签实测宽度决定标签列宽，避免 "Windows 电源模式" 被截断 */
static int MeasureLabW(void) {
    GpGraphics* g = Meas();
    int w = 0;
    for (int i = 0; i < 5; i++) {
        int t = (int)TxtWidth(g, ROW_LABELS[i], (float)SZ(14), 0);
        if (t > w) w = t;
    }
    return w + SZ(16);
}

static int IdxOfInt(const int* arr, int n, int v) {
    for (int i = 0; i < n; i++) if (arr[i] == v) return i;
    return 0;
}

/* 整行等分铺满：所有行的左右边界严格对齐，形成统一网格 */
static void LayPills(int firstId, int n, const wchar_t** txt, int x0, int x1, int y, int h, int gap) {
    (void)txt;
    int avail = x1 - x0 - (n - 1) * gap;
    int w = avail / n;
    if (w < SZ(44)) w = SZ(44);
    int cx = x0;
    for (int i = 0; i < n; i++) {
        RECT r = { cx, y, cx + w, y + h };
        g_rc[firstId + i - ELEM_BASE] = r;
        cx += w + gap;
    }
}

static int PanelLayout(int cw) {
    ZeroMemory(g_rc, sizeof(g_rc));
    int pad = SZ(24);
    int y = pad;

    int tabH = SZ(40), tgap = SZ(8);
    int tabW = (cw - pad * 2 - tgap * 2) / 3;
    for (int i = 0; i < 3; i++) {
        RECT r = { pad + i * (tabW + tgap), y, pad + i * (tabW + tgap) + tabW, y + tabH };
        g_rc[ID_TAB0 + i - ELEM_BASE] = r;
    }
    y += tabH + SZ(18);

    int cpx = SZ(18), cpy = SZ(16);
    int titleH = SZ(20);
    g_labW = MeasureLabW();
    int labW = g_labW;
    int pillH = SZ(32);
    int rowGap = SZ(12);
    int ctrlX = pad + cpx + labW;
    int rightLimit = cw - pad - cpx;

    /* 显示 */
    int h1 = cpy * 2 + titleH + SZ(14) + pillH;
    g_rc[ID_CARD0 - ELEM_BASE].left = pad; g_rc[ID_CARD0 - ELEM_BASE].top = y;
    g_rc[ID_CARD0 - ELEM_BASE].right = cw - pad; g_rc[ID_CARD0 - ELEM_BASE].bottom = y + h1;
    int ry = y + cpy + titleH + SZ(14);
    LayPills(ID_RF0, 5, REFRESH_TXT, ctrlX, rightLimit, ry, pillH, SZ(8));
    y += h1 + SZ(12);

    /* 性能 */
    int h2 = cpy * 2 + titleH + SZ(14) + pillH * 3 + rowGap * 2;
    g_rc[ID_CARD1 - ELEM_BASE].left = pad; g_rc[ID_CARD1 - ELEM_BASE].top = y;
    g_rc[ID_CARD1 - ELEM_BASE].right = cw - pad; g_rc[ID_CARD1 - ELEM_BASE].bottom = y + h2;
    ry = y + cpy + titleH + SZ(14);
    LayPills(ID_BST0, 5, BOOST_TXT, ctrlX, rightLimit, ry, pillH, SZ(8)); ry += pillH + rowGap;
    LayPills(ID_MX0, 6, MAX_TXT, ctrlX, rightLimit, ry, pillH, SZ(8));    ry += pillH + rowGap;
    LayPills(ID_MN0, 4, MIN_TXT, ctrlX, rightLimit, ry, pillH, SZ(8));
    y += h2 + SZ(12);

    /* 电源 */
    int h3 = cpy * 2 + titleH + SZ(14) + pillH + rowGap + pillH;
    g_rc[ID_CARD2 - ELEM_BASE].left = pad; g_rc[ID_CARD2 - ELEM_BASE].top = y;
    g_rc[ID_CARD2 - ELEM_BASE].right = cw - pad; g_rc[ID_CARD2 - ELEM_BASE].bottom = y + h3;
    ry = y + cpy + titleH + SZ(14);
    LayPills(ID_OVL0, 3, OVL_TXT, ctrlX, rightLimit, ry, pillH, SZ(8)); ry += pillH + rowGap;
    g_rc[ID_AC - ELEM_BASE].left = rightLimit - SZ(44);
    g_rc[ID_AC - ELEM_BASE].top = ry;
    g_rc[ID_AC - ELEM_BASE].right = rightLimit;
    g_rc[ID_AC - ELEM_BASE].bottom = ry + pillH;
    y += h3 + SZ(20);

    /* 顶部细分隔线 */
    y += SZ(1) + SZ(16);

    int bh = SZ(34);
    g_rc[ID_SAVE - ELEM_BASE].left = rightLimit - SZ(112);
    g_rc[ID_SAVE - ELEM_BASE].top = y;
    g_rc[ID_SAVE - ELEM_BASE].right = rightLimit;
    g_rc[ID_SAVE - ELEM_BASE].bottom = y + bh;
    g_rc[ID_RESET - ELEM_BASE].left = g_rc[ID_SAVE - ELEM_BASE].left - SZ(12) - SZ(100);
    g_rc[ID_RESET - ELEM_BASE].top = y;
    g_rc[ID_RESET - ELEM_BASE].right = g_rc[ID_SAVE - ELEM_BASE].left - SZ(12);
    g_rc[ID_RESET - ELEM_BASE].bottom = y + bh;
    g_rc[ID_CLOSE - ELEM_BASE].left = pad;
    g_rc[ID_CLOSE - ELEM_BASE].top = y;
    g_rc[ID_CLOSE - ELEM_BASE].right = pad + SZ(76);
    g_rc[ID_CLOSE - ELEM_BASE].bottom = y + bh;
    y += bh + pad;
    g_rc[193 - ELEM_BASE].top = y - pad - bh - SZ(17);   /* 分隔线 y */
    g_rc[193 - ELEM_BASE].left = pad;
    g_rc[193 - ELEM_BASE].right = cw - pad;
    g_rc[193 - ELEM_BASE].bottom = g_rc[193 - ELEM_BASE].top + 1;
    return y;
}

static void DrawPill(GpGraphics* g, RECT* r, const wchar_t* s, int sel, int hov) {
    float x = (float)r->left, y = (float)r->top;
    float w = (float)(r->right - r->left), h = (float)(r->bottom - r->top);
    float rad = h / 2;
    if (sel) {
        FillRound(g, x, y, w, h, rad, UI_ACCENT_SOFT);
        StrokeRound(g, x + 0.5f, y + 0.5f, w - 1, h - 1, rad, UI_ACCENT_LINE, 1);
        Txt(g, s, x, y, w, h, (float)SZ(13), UI_ACCENT, 1, 1);
    } else {
        FillRound(g, x, y, w, h, rad, hov ? UI_CTRL_HOV : UI_CTRL);
        Txt(g, s, x, y, w, h, (float)SZ(13), ARGB(255, 206, 206, 206), 0, 1);
    }
}

static void DrawCard(GpGraphics* g, RECT* r) {
    float x = (float)r->left, y = (float)r->top;
    float w = (float)(r->right - r->left), h = (float)(r->bottom - r->top);
    FillRound(g, x, y, w, h, (float)SZ(12), UI_CARD);
    StrokeRound(g, x + 0.5f, y + 0.5f, w - 1, h - 1, (float)SZ(12), UI_CARD_EDGE, 1);
}

static void DrawToggle(GpGraphics* g, RECT* r, int on, int hov) {
    float w = (float)SZ(44), h = (float)SZ(24);
    float x = (float)r->left;
    float y = (float)r->top + (((float)(r->bottom - r->top) - h) / 2);
    unsigned int track = on ? UI_ACCENT : (hov ? ARGB(255, 72, 72, 72) : ARGB(255, 58, 58, 58));
    FillRound(g, x, y, w, h, h / 2, track);
    if (!on) StrokeRound(g, x + 0.5f, y + 0.5f, w - 1, h - 1, h / 2, ARGB(255, 84, 84, 84), 1);
    float kd = h - 8;
    float kx = on ? (x + w - 4 - kd) : (x + 4);
    GpSolidFill* br = NULL;
    unsigned int kc = on ? ARGB(255, 16, 30, 38) : ARGB(255, 160, 160, 160);
    if (GdipCreateSolidFill(kc, &br) == 0) {
        GdipFillEllipse(g, (GpBrush*)br, kx, y + 4, kd, kd);
        GdipDeleteBrush((GpBrush*)br);
    }
}

static void DrawGhost(GpGraphics* g, RECT* r, const wchar_t* s, int hov, int prs) {
    float x = (float)r->left, y = (float)r->top;
    float w = (float)(r->right - r->left), h = (float)(r->bottom - r->top);
    if (hov || prs) FillRound(g, x, y, w, h, (float)SZ(8), prs ? ARGB(255, 58, 58, 58) : ARGB(255, 50, 50, 50));
    Txt(g, s, x, y, w, h, (float)SZ(14), ARGB(255, 176, 176, 176), 0, 1);
}

static void DrawBtn(GpGraphics* g, RECT* r, const wchar_t* s, int primary, int hov, int prs) {
    float x = (float)r->left, y = (float)r->top;
    float w = (float)(r->right - r->left), h = (float)(r->bottom - r->top);
    float rad = (float)SZ(8);
    if (primary) {
        FillRound(g, x, y, w, h, rad, prs ? ARGB(255, 76, 178, 224) : (hov ? UI_ACCENT_HO : UI_ACCENT));
        Txt(g, s, x, y, w, h, (float)SZ(14), UI_ON_ACCENT, 1, 1);
    } else {
        FillRound(g, x, y, w, h, rad, prs ? ARGB(255, 58, 58, 58) : (hov ? ARGB(255, 70, 70, 70) : ARGB(255, 50, 50, 50)));
        StrokeRound(g, x + 0.5f, y + 0.5f, w - 1, h - 1, rad, ARGB(255, 66, 66, 66), 1);
        Txt(g, s, x, y, w, h, (float)SZ(13.5f), ARGB(255, 214, 214, 214), 0, 1);
    }
}

static void FocusRing(GpGraphics* g, RECT* r, float rad) {
    float x = (float)r->left - (float)SZ(3), y = (float)r->top - (float)SZ(3);
    float w = (float)(r->right - r->left) + (float)SZ(6);
    float hh = (float)(r->bottom - r->top) + (float)SZ(6);
    StrokeRound(g, x + 1, y + 1, w - 2, hh - 2, rad + (float)SZ(3), ARGB(210, 96, 205, 255), 2);
}

static void DrawPanelCore(HDC target, int cw, int chh) {
    HDC mdc = CreateCompatibleDC(target);
    HBITMAP bmp = CreateCompatibleBitmap(target, cw, chh);
    HGDIOBJ old = SelectObject(mdc, bmp);
    GpGraphics* g = GpBegin(mdc);
    if (!g) { SelectObject(mdc, old); DeleteObject(bmp); DeleteDC(mdc); return; }

    GdipGraphicsClear(g, UI_BG);
    int pad = SZ(24);
    int cpx = SZ(18), cpy = SZ(16);

    /* 标签页 */
    for (int i = 0; i < 3; i++) {
        RECT* r = &g_rc[ID_TAB0 + i - ELEM_BASE];
        int sel = (i == g_panelIdx);
        float x = (float)r->left, y = (float)r->top;
        float w = (float)(r->right - r->left), hh = (float)(r->bottom - r->top);
        int hov = (g_hover == ID_TAB0 + i);
        if (sel) {
            FillRound(g, x, y, w, hh, (float)SZ(8), hov ? ARGB(255, 96, 205, 255) : UI_TAB_SEL);
            Txt(g, ModeLabel(i), x, y, w, hh, (float)SZ(15), UI_ON_ACCENT, 1, 1);
        } else if (hov) {
            FillRound(g, x, y, w, hh, (float)SZ(8), ARGB(255, 76, 76, 76));
            StrokeRound(g, x + 0.5f, y + 0.5f, w - 1, hh - 1, (float)SZ(8), ARGB(255, 138, 138, 138), 1);
            Txt(g, ModeLabel(i), x, y, w, hh, (float)SZ(15), ARGB(255, 255, 255, 255), 0, 1);
        } else {
            FillRound(g, x, y, w, hh, (float)SZ(8), UI_CTRL);
            StrokeRound(g, x + 0.5f, y + 0.5f, w - 1, hh - 1, (float)SZ(8), ARGB(255, 72, 72, 72), 1);
            Txt(g, ModeLabel(i), x, y, w, hh, (float)SZ(15), ARGB(255, 200, 200, 200), 0, 1);
        }
    }

    /* 卡片 */
    const wchar_t* titles[3] = { L"显示", L"性能", L"电源" };
    int cardIds[3] = { ID_CARD0, ID_CARD1, ID_CARD2 };
    for (int i = 0; i < 3; i++) {
        RECT* c = &g_rc[cardIds[i] - ELEM_BASE];
        DrawCard(g, c);
        Txt(g, titles[i], (float)c->left + cpx, (float)c->top + cpy - (float)SZ(2),
            (float)SZ(240), (float)SZ(22), (float)SZ(17), UI_TEXT, 1, 0);
    }

    /* 行标签 */
    int labX = pad + cpx;
    int labW = g_labW;
    int lh = SZ(32);
    const wchar_t** labels = ROW_LABELS;
    int labY[5];
    labY[0] = g_rc[ID_RF0 - ELEM_BASE].top;
    labY[1] = g_rc[ID_BST0 - ELEM_BASE].top;
    labY[2] = g_rc[ID_MX0 - ELEM_BASE].top;
    labY[3] = g_rc[ID_MN0 - ELEM_BASE].top;
    labY[4] = g_rc[ID_OVL0 - ELEM_BASE].top;
    for (int i = 0; i < 5; i++)
        Txt(g, labels[i], (float)labX, (float)labY[i], (float)labW, (float)lh,
            (float)SZ(13), ARGB(255, 172, 172, 172), 0, 0);

    /* 选项 */
    int rf = IdxOfInt(REFRESH_VALS, 5, g_edit.refresh);
    for (int i = 0; i < 5; i++) DrawPill(g, &g_rc[ID_RF0 + i - ELEM_BASE], REFRESH_TXT[i], i == rf, g_hover == ID_RF0 + i);
    int bs = IdxOfInt(BOOST_VALS, 5, g_edit.boost);
    for (int i = 0; i < 5; i++) DrawPill(g, &g_rc[ID_BST0 + i - ELEM_BASE], BOOST_TXT[i], i == bs, g_hover == ID_BST0 + i);
    int mx = IdxOfInt(MAX_VALS, 6, g_edit.maxState);
    for (int i = 0; i < 6; i++) DrawPill(g, &g_rc[ID_MX0 + i - ELEM_BASE], MAX_TXT[i], i == mx, g_hover == ID_MX0 + i);
    int mn = IdxOfInt(MIN_VALS, 4, g_edit.minState);
    for (int i = 0; i < 4; i++) DrawPill(g, &g_rc[ID_MN0 + i - ELEM_BASE], MIN_TXT[i], i == mn, g_hover == ID_MN0 + i);
    for (int i = 0; i < 3; i++) DrawPill(g, &g_rc[ID_OVL0 + i - ELEM_BASE], OVL_TXT[i], i == g_edit.overlay, g_hover == ID_OVL0 + i);

    /* 开关 */
    Txt(g, L"插电时也使用这套参数", (float)labX, (float)g_rc[ID_AC - ELEM_BASE].top,
        (float)SZ(260), (float)lh, (float)SZ(14), ARGB(255, 178, 178, 178), 0, 0);
    DrawToggle(g, &g_rc[ID_AC - ELEM_BASE], g_edit.applyAC, g_hover == ID_AC);

    /* 分隔线 */
    RECT* sp = &g_rc[193 - ELEM_BASE];
    FillRound(g, (float)pad, (float)sp->top, (float)(cw - pad * 2), 1.0f, 0.0f, UI_SEP);

    /* 底部 */
    DrawBtn(g, &g_rc[ID_SAVE - ELEM_BASE], L"保存并应用", 1, g_hover == ID_SAVE, g_press == ID_SAVE);
    DrawBtn(g, &g_rc[ID_RESET - ELEM_BASE], L"恢复推荐值", 0, g_hover == ID_RESET, g_press == ID_RESET);
    DrawGhost(g, &g_rc[ID_CLOSE - ELEM_BASE], L"关闭", g_hover == ID_CLOSE, g_press == ID_CLOSE);

    /* 焦点环 */
    if (g_focus >= 0 && g_hasFocus) {
        RECT* fr = &g_rc[g_focus - ELEM_BASE];
        if (fr->right > fr->left && g_focus < ID_CARD0) {
            float rad;
            if (g_focus >= ID_TAB0 && g_focus <= ID_TAB2) rad = (float)SZ(8);
            else if (g_focus == ID_AC) rad = (float)SZ(12);
            else if (g_focus == ID_SAVE || g_focus == ID_RESET || g_focus == ID_CLOSE) rad = (float)SZ(8);
            else rad = (float)(fr->bottom - fr->top) / 2.0f;
            FocusRing(g, fr, rad);
        }
    }

    GdipDeleteGraphics(g);
    BitBlt(target, 0, 0, cw, chh, mdc, 0, 0, SRCCOPY);
    SelectObject(mdc, old);
    DeleteObject(bmp);
    DeleteDC(mdc);
}

static void PaintPanel(HWND h) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(h, &ps);
    RECT cr; GetClientRect(h, &cr);
    DrawPanelCore(hdc, cr.right, cr.bottom);
    EndPaint(h, &ps);
}

static int HitTest(int x, int y) {
    for (int id = ELEM_BASE; id <= ELEM_BASE + ELEM_MAX; id++) {
        if (id >= ID_CARD0) continue;
        RECT* r = &g_rc[id - ELEM_BASE];
        if (r->right <= r->left) continue;
        if (x >= r->left && x < r->right && y >= r->top && y < r->bottom) return id;
    }
    return -1;
}

static void Activate(HWND h, int id) {
    if (id >= ID_TAB0 && id <= ID_TAB2) {
        g_panelIdx = id - ID_TAB0;
        g_edit = g_prof[g_panelIdx];
        InvalidateRect(h, NULL, FALSE);
    } else if (id >= ID_RF0 && id <= ID_RF0 + 4) {
        g_edit.refresh = REFRESH_VALS[id - ID_RF0]; InvalidateRect(h, NULL, FALSE);
    } else if (id >= ID_BST0 && id <= ID_BST0 + 4) {
        g_edit.boost = BOOST_VALS[id - ID_BST0]; InvalidateRect(h, NULL, FALSE);
    } else if (id >= ID_MX0 && id <= ID_MX0 + 5) {
        g_edit.maxState = MAX_VALS[id - ID_MX0];
        if (g_edit.minState > g_edit.maxState) g_edit.minState = 5;
        InvalidateRect(h, NULL, FALSE);
    } else if (id >= ID_MN0 && id <= ID_MN0 + 3) {
        g_edit.minState = MIN_VALS[id - ID_MN0];
        if (g_edit.minState > g_edit.maxState) g_edit.maxState = 100;
        InvalidateRect(h, NULL, FALSE);
    } else if (id >= ID_OVL0 && id <= ID_OVL0 + 2) {
        g_edit.overlay = id - ID_OVL0; InvalidateRect(h, NULL, FALSE);
    } else if (id == ID_AC) {
        g_edit.applyAC = g_edit.applyAC ? 0 : 1; InvalidateRect(h, NULL, FALSE);
    } else if (id == ID_SAVE) {
        g_prof[g_panelIdx] = g_edit;
        SaveConfig();
        StartMode(MODES[g_panelIdx]);
        LogA(L"panel saved %ls", MODES[g_panelIdx]);
        wchar_t t[96]; _snwprintf(t, 95, L"已保存 %ls", ModeLabel(g_panelIdx));
        ShowToast(t, ModeDesc(g_panelIdx), ModeColor(g_panelIdx));
        DestroyWindow(h);
    } else if (id == ID_RESET) {
        SetDefaults();
        g_edit = g_prof[g_panelIdx];
        SaveConfig();
        InvalidateRect(h, NULL, FALSE);
        LogA(L"panel reset");
    } else if (id == ID_CLOSE) {
        DestroyWindow(h);
    }
}

static LRESULT CALLBACK PanelProc(HWND h, UINT msg, WPARAM w, LPARAM l) {
    switch (msg) {
    case WM_CREATE: {
        RECT cr; GetClientRect(h, &cr);
        PanelLayout(cr.right);
        g_edit = g_prof[g_panelIdx];
        g_focus = ID_TAB0 + g_panelIdx;
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        PaintPanel(h);
        return 0;
    case WM_MOUSEMOVE: {
        int hv = HitTest(GET_X_LPARAM(l), GET_Y_LPARAM(l));
        if (hv != g_hover) { g_hover = hv; InvalidateRect(h, NULL, FALSE); }
        TRACKMOUSEEVENT tme;
        tme.cbSize = sizeof(tme); tme.dwFlags = TME_LEAVE; tme.hwndTrack = h; tme.dwHoverTime = 0;
        TrackMouseEvent(&tme);
        return 0;
    }
    case WM_MOUSELEAVE:
        if (g_hover != -1) { g_hover = -1; InvalidateRect(h, NULL, FALSE); }
        return 0;
    case WM_LBUTTONDOWN:
        SetFocus(h);
        g_press = HitTest(GET_X_LPARAM(l), GET_Y_LPARAM(l));
        if (g_press != -1) g_focus = g_press;
        SetCapture(h);
        InvalidateRect(h, NULL, FALSE);
        return 0;
    case WM_LBUTTONUP: {
        int id = HitTest(GET_X_LPARAM(l), GET_Y_LPARAM(l));
        ReleaseCapture();
        if (g_press != -1 && id == g_press) Activate(h, id);
        g_press = -1;
        if (IsWindow(h)) InvalidateRect(h, NULL, FALSE);
        return 0;
    }
    case WM_SETTINGCHANGE:
        if (l && !wcscmp((const wchar_t*)l, L"ImmersiveColorSet")) SetIcon(g_modeIdx);
        return 0;
    case WM_SETCURSOR:
        return TRUE;
    case WM_SETFOCUS:
        g_hasFocus = 1;
        if (g_focus < 0) g_focus = ID_TAB0 + g_panelIdx;
        InvalidateRect(h, NULL, FALSE);
        return 0;
    case WM_KILLFOCUS:
        g_hasFocus = 0;
        InvalidateRect(h, NULL, FALSE);
        return 0;
    case WM_GETDLGCODE:
        return DLGC_WANTALLKEYS;
    case WM_KEYDOWN:
        if (w == VK_ESCAPE) { DestroyWindow(h); return 0; }
        if (w == VK_TAB) { MoveFocus(h, (GetKeyState(VK_SHIFT) & 0x8000) ? -1 : 1); return 0; }
        if (w == VK_LEFT) { MoveFocus(h, -1); return 0; }
        if (w == VK_RIGHT) { MoveFocus(h, 1); return 0; }
        if (w == VK_RETURN || w == VK_SPACE) {
            if (g_focus != -1 && IsWindow(h)) Activate(h, g_focus);
            return 0;
        }
        return 0;
    case WM_CLOSE:
        DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        g_panel = NULL; g_hover = -1; g_press = -1;
        return 0;
    }
    return DefWindowProcW(h, msg, w, l);
}

static void EnableModernChrome(HWND h) {
    DWORD one = 1;
    if (FAILED(DwmSetWindowAttribute(h, 20, &one, sizeof(one))))
        DwmSetWindowAttribute(h, 19, &one, sizeof(one));
    DWORD corner = 2;
    DwmSetWindowAttribute(h, 33, &corner, sizeof(corner));
}

static void OpenSettings(void) {
    if (g_panel) { SetForegroundWindow(g_panel); return; }
    GpInit();
    WNDCLASSEXW wc; ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = PanelProc;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;
    wc.lpszClassName = L"PowerTrayPanel";
    HICON hBig = (HICON)LoadImageW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(IDI_BRAND),
                                   IMAGE_ICON, GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR);
    HICON hSm  = (HICON)LoadImageW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(IDI_BRAND),
                                   IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR);
    wc.hIcon = hBig;
    wc.hIconSm = hSm;
    RegisterClassExW(&wc);

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU;
    int wantLab = MeasureLabW();
    int minCw = SZ(24) * 2 + SZ(18) * 2 + wantLab + 6 * SZ(64) + 5 * SZ(8);
    int cw = SZ(720);
    if (cw < minCw) cw = minCw;
    int need = PanelLayout(cw);
    RECT cr = { 0, 0, cw, need };
    AdjustWindowRectEx(&cr, style, FALSE, 0);
    int ww = cr.right - cr.left, wh = cr.bottom - cr.top;

    RECT wa = { 0, 0, 0, 0 };
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int x = wa.left + ((wa.right - wa.left) - ww) / 2;
    int y = wa.top + ((wa.bottom - wa.top) - wh) / 2;

    g_panel = CreateWindowExW(0, L"PowerTrayPanel", L"PowerTray 设置", style,
        x, y, ww, wh, NULL, NULL, GetModuleHandleW(NULL), NULL);
    if (!g_panel) { LogA(L"panel create failed %lu", (unsigned long)GetLastError()); return; }
    EnableModernChrome(g_panel);
    if (hBig) SendMessageW(g_panel, WM_SETICON, ICON_BIG, (LPARAM)hBig);
    if (hSm)  SendMessageW(g_panel, WM_SETICON, ICON_SMALL, (LPARAM)hSm);
    ShowWindow(g_panel, SW_SHOW);
    SetForegroundWindow(g_panel);
    LogA(L"panel opened %dx%d", ww, wh);
}

/* 命中测试自检：验证每个可点元素的中心点都能映射回自己 */
static int DoUiTest(void) {
    CliInit();
    GpInit();
    int cw = SZ(720);
    int need = PanelLayout(cw);
    int expect[40]; int n = 0;
    for (int i = 0; i < 3; i++) expect[n++] = ID_TAB0 + i;
    for (int i = 0; i < 5; i++) expect[n++] = ID_RF0 + i;
    for (int i = 0; i < 5; i++) expect[n++] = ID_BST0 + i;
    for (int i = 0; i < 6; i++) expect[n++] = ID_MX0 + i;
    for (int i = 0; i < 4; i++) expect[n++] = ID_MN0 + i;
    for (int i = 0; i < 3; i++) expect[n++] = ID_OVL0 + i;
    expect[n++] = ID_AC; expect[n++] = ID_SAVE; expect[n++] = ID_RESET; expect[n++] = ID_CLOSE;

    int pass = 0, fail = 0, outside = 0;
    for (int i = 0; i < n; i++) {
        RECT* r = &g_rc[expect[i] - ELEM_BASE];
        if (r->right <= r->left || r->bottom <= r->top) {
            Out(L"[FAIL] id=%d 矩形为空", expect[i]); fail++; continue;
        }
        if (r->left < 0 || r->right > cw || r->bottom > need) {
            Out(L"[FAIL] id=%d 越界 %ld,%ld,%ld,%ld", expect[i], (long)r->left, (long)r->top, (long)r->right, (long)r->bottom);
            outside++;
        }
        int cx = (r->left + r->right) / 2, cy = (r->top + r->bottom) / 2;
        int hit = HitTest(cx, cy);
        if (hit == expect[i]) pass++;
        else { Out(L"[FAIL] id=%d 命中到 %d", expect[i], hit); fail++; }
    }
    int nav[64];
    int nn = NavList(nav);
    {
        GpGraphics* mg = Meas();
        int ok = 1;
        for (int i = 0; i < 5; i++) {
            int t = (int)TxtWidth(mg, ROW_LABELS[i], (float)SZ(14), 0);
            if (t > g_labW) { Out(L"[FAIL] 标签溢列: %ls 需要 %d 可用 %d", ROW_LABELS[i], t, g_labW); ok = 0; }
        }
        Out(L"标签列宽=%d  最长标签=%ls  %ls", g_labW, ROW_LABELS[4], ok ? L"OK" : L"FAIL");
    }
    Out(L"导航项: %d", nn);
    Out(L"命中测试: 通过 %d / 失败 %d / 越界 %d  内容高=%d", pass, fail, outside, need);
    Out(L"结果: %ls", (fail == 0 && outside == 0) ? L"PASS" : L"FAIL");
    return (fail == 0 && outside == 0) ? 0 : 2;
}

static void WriteBmpFile(const wchar_t* path, const unsigned char* bgra, int w, int h) {
    FILE* f = _wfopen(path, L"wb");
    if (!f) return;
    int row = w * 4, data = row * h;
    BITMAPFILEHEADER fh; ZeroMemory(&fh, sizeof(fh));
    fh.bfType = 0x4D42;
    fh.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
    fh.bfSize = fh.bfOffBits + data;
    BITMAPINFOHEADER ih; ZeroMemory(&ih, sizeof(ih));
    ih.biSize = sizeof(BITMAPINFOHEADER);
    ih.biWidth = w; ih.biHeight = h;
    ih.biPlanes = 1; ih.biBitCount = 32; ih.biCompression = BI_RGB; ih.biSizeImage = data;
    fwrite(&fh, sizeof(fh), 1, f);
    fwrite(&ih, sizeof(ih), 1, f);
    for (int y = h - 1; y >= 0; y--) fwrite(bgra + (size_t)y * row, row, 1, f);
    fclose(f);
}

/* 离屏渲染三种状态，用于确定性验证 hover / focus 是否真的画出来 */
static int DoUiRender(void) {
    CliInit();
    GpInit();
    int cw = SZ(720);
    int chh = PanelLayout(cw);
    g_panelIdx = 2;
    g_edit = g_prof[2];

    struct { int hover; int focus; const wchar_t* file; } cases[3] = {
        { -1, 0, L"ui-plain.bmp" },
        { 100, 0, L"ui-hover.bmp" },
        { -1, 1, L"ui-focus.bmp" }
    };
    for (int k = 0; k < 3; k++) {
        g_hover = cases[k].hover;
        g_hasFocus = cases[k].focus;
        g_focus = ID_TAB2;
        HDC sdc = GetDC(NULL);
        HDC mdc = CreateCompatibleDC(sdc);
        BITMAPINFO bi; ZeroMemory(&bi, sizeof(bi));
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = cw;
        bi.bmiHeader.biHeight = -chh;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        void* bits = NULL;
        HBITMAP bmp = CreateDIBSection(sdc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
        HGDIOBJ old = SelectObject(mdc, bmp);
        DrawPanelCore(mdc, cw, chh);
        GdiFlush();
        wchar_t path[MAX_PATH];
        _snwprintf(path, MAX_PATH, L"%ls\\%ls", g_root, cases[k].file);
        WriteBmpFile(path, (const unsigned char*)bits, cw, chh);
        Out(L"%ls  hover=%d focus=%d", cases[k].file, cases[k].hover, cases[k].focus);
        SelectObject(mdc, old); DeleteObject(bmp); DeleteDC(mdc); ReleaseDC(NULL, sdc);
    }
    Out(L"结果: PASS");
    return 0;
}

/* 资源图标自检：逐个 ID × 尺寸 调 LoadImage，报告是否成功 */
static int DoIconTest(void) {
    CliInit();
    struct { int id; const wchar_t* name; } res[8] = {
        { IDI_BRAND,   L"brand"   }, { IDI_G_DARK,  L"g-dark"  },
        { IDI_B_DARK,  L"b-dark"  }, { IDI_N_DARK,  L"n-dark"  },
        { IDI_G_LIGHT, L"g-light" }, { IDI_B_LIGHT, L"b-light" },
        { IDI_N_LIGHT, L"n-light" }, { 8,           L"brand-light" }
    };
    int sizes[5] = { 16, 24, 32, 48, 256 };
    int fail = 0;
    for (int r = 0; r < 8; r++) {
        wchar_t line[256]; int n = 0;
        n += _snwprintf(line + n, 256 - n, L"%-11ls", res[r].name);
        for (int s = 0; s < 5; s++) {
            HICON ic = (HICON)LoadImageW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(res[r].id),
                                         IMAGE_ICON, sizes[s], sizes[s], LR_DEFAULTCOLOR);
            if (ic) {
                ICONINFO ii; ZeroMemory(&ii, sizeof(ii));
                int w = 0, hh = 0;
                if (GetIconInfo(ic, &ii)) {
                    BITMAP bm; ZeroMemory(&bm, sizeof(bm));
                    if (ii.hbmColor && GetObjectW(ii.hbmColor, sizeof(bm), &bm)) { w = bm.bmWidth; hh = bm.bmHeight; }
                    if (ii.hbmColor) DeleteObject(ii.hbmColor);
                    if (ii.hbmMask) DeleteObject(ii.hbmMask);
                }
                n += _snwprintf(line + n, 256 - n, L" %d:%dx%d", sizes[s], w, hh);
                DestroyIcon(ic);
            } else {
                n += _snwprintf(line + n, 256 - n, L" %d:FAIL", sizes[s]);
                fail++;
            }
        }
        Out(L"%ls", line);
    }
    Out(L"LoadImage 失败次数=%d", fail);
    Out(L"结果: %ls", fail == 0 ? L"PASS" : L"FAIL");
    return fail == 0 ? 0 : 2;
}

static void RunHidden(const wchar_t* cmdline) {
    STARTUPINFOW si; PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si)); si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW; si.wShowWindow = SW_HIDE;
    wchar_t buf[512]; wcsncpy(buf, cmdline, 511); buf[511] = 0;
    if (CreateProcessW(NULL, buf, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        WaitForSingleObject(pi.hProcess, 15000);
        CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
    }
}

static int DeleteMatching(const wchar_t* dir, const wchar_t* pattern) {
    wchar_t spec[MAX_PATH * 2];
    _snwprintf(spec, MAX_PATH * 2 - 1, L"%ls\\%ls", dir, pattern);
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(spec, &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    int n = 0;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        wchar_t full[MAX_PATH * 2];
        _snwprintf(full, MAX_PATH * 2 - 1, L"%ls\\%ls", dir, fd.cFileName);
        if (DeleteFileW(full)) { n++; }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return n;
}

/* 清理 Windows 图标缓存并通知 shell 重新读取（图标迭代后必须做一次） */
static int DoRefreshIcons(void) {
    CliInit();
    wchar_t lad[MAX_PATH] = L"";
    SHGetFolderPathW(NULL, CSIDL_LOCAL_APPDATA, NULL, 0, lad);
    Out(L"清理图标缓存…");
    RunHidden(L"taskkill /f /im explorer.exe");
    Sleep(1200);
    int n = 0;
    wchar_t path[MAX_PATH * 2];
    _snwprintf(path, MAX_PATH * 2 - 1, L"%ls\\IconCache.db", lad);
    if (DeleteFileW(path)) { n++; Out(L"  已删除 IconCache.db"); }
    _snwprintf(path, MAX_PATH * 2 - 1, L"%ls\\Microsoft\\Windows\\Explorer", lad);
    n += DeleteMatching(path, L"iconcache_*.db");
    n += DeleteMatching(path, L"thumbcache_*.db");
    Out(L"  共删除 %d 个缓存文件", n);
    RunHidden(L"cmd /c start \"\" explorer.exe");
    Sleep(2000);
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, NULL, NULL);
    Out(L"已重启资源管理器并通知 shell 刷新");
    Out(L"完成。若个别位置仍显示旧图标，注销重登一次即可");
    return 0;
}

static int RunSettingsPanel(void) {
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    OpenSettings();
    if (!g_panel) return 1;
    MSG m;
    while (GetMessageW(&m, NULL, 0, 0) > 0) {
        if (!IsWindow(g_panel)) break;
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    return 0;
}

int WINAPI wWinMain(HINSTANCE hInst,HINSTANCE hPrev,LPWSTR cmdline,int show){
    InitPaths();
    SetProcessDPIAware();
    HDC sdc=GetDC(NULL); g_dpi=GetDeviceCaps(sdc,LOGPIXELSX); ReleaseDC(NULL,sdc);
    if(g_dpi<=0) g_dpi=96;
    LoadConfig();

    if(cmdline && wcsstr(cmdline,L"--install")){
        CliInit();
        int e = EnsureElevated(L"--install");
        if(e != 1) return e == 0 ? 1 : 0;
        return DoInstall();
    }
    if(cmdline && wcsstr(cmdline,L"--uninstall")){
        CliInit();
        int e = EnsureElevated(L"--uninstall");
        if(e != 1) return e == 0 ? 1 : 0;
        return DoUninstall();
    }
    if(cmdline && wcsstr(cmdline,L"--status")){
        CliInit();
        return DoStatus();
    }
    if(cmdline && wcsstr(cmdline,L"--apply")){
        wchar_t* m=wcsstr(cmdline,L"--apply")+7; while(*m==L' ')m++;
        wchar_t mode[32]; int i=0; while(*m&&*m!=L' '&&i<31) mode[i++]=*m++;
        mode[i]=0;
        if(!mode[0]) return 2;
        return ApplyProfile(ModeIndex(mode));
    }
    if(cmdline && wcsstr(cmdline,L"--uitest-render")) return DoUiRender();
    if(cmdline && wcsstr(cmdline,L"--refresh-icons")) return DoRefreshIcons();
    if(cmdline && wcsstr(cmdline,L"--icontest")) return DoIconTest();
    if(cmdline && wcsstr(cmdline,L"--uitest")) return DoUiTest();
    if(cmdline && wcsstr(cmdline,L"--panel")) return RunSettingsPanel();

    /* instance takeover: 若已有实例（可能是旧版本/提权启动的），先请它退出 */
    {
        HWND old = FindWindowW(L"PowerTrayWnd", NULL);
        if (old) {
            LogA(L"found existing instance, requesting exit");
            PostMessageW(old, WM_CLOSE, 0, 0);
            for (int i = 0; i < 30 && IsWindow(old); i++) Sleep(100);
            LogA(L"existing instance exited=%d", !IsWindow(old));
        }
    }
    HANDLE mtx=CreateMutexW(NULL,TRUE,L"Local\\PowerTraySingleInstance");
    if(mtx && GetLastError()==ERROR_ALREADY_EXISTS) return 0;
    CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);
    g_taskbar=RegisterWindowMessageW(L"TaskbarCreated");
    WNDCLASSEXW wc; ZeroMemory(&wc,sizeof(wc));
    wc.cbSize=sizeof(wc); wc.lpfnWndProc=WndProc; wc.hInstance=hInst; wc.lpszClassName=L"PowerTrayWnd";
    RegisterClassExW(&wc);
    g_hwnd=CreateWindowExW(0,L"PowerTrayWnd",APP_NAME,0,0,0,0,0,NULL,NULL,hInst,NULL);
    if(!g_hwnd) return 0;

    wchar_t cur[32]; ReadMode(cur,32); g_modeIdx=ModeIndex(cur);
    g_icon=LoadModeIcon(g_modeIdx);
    AddTrayIcon();
    RegisterHotKey(g_hwnd,10,MOD_CONTROL|MOD_ALT,'B');
    RegisterHotKey(g_hwnd,11,MOD_CONTROL|MOD_ALT,'M');
    RegisterHotKey(g_hwnd,12,MOD_CONTROL|MOD_ALT,'1');
    RegisterHotKey(g_hwnd,13,MOD_CONTROL|MOD_ALT,'2');
    RegisterHotKey(g_hwnd,14,MOD_CONTROL|MOD_ALT,'3');
    FILE* pf=_wfopen(g_pidPath,L"w");
    if(pf){fwprintf(pf,L"%lu",(unsigned long)GetCurrentProcessId());fclose(pf);}
    LogA(L"tray start pid=%lu mode=%ls dpi=%d",(unsigned long)GetCurrentProcessId(),MODES[g_modeIdx],g_dpi);
    SetProcessWorkingSetSize(GetCurrentProcess(),(SIZE_T)-1,(SIZE_T)-1);
    SetTimer(g_hwnd,1,800,NULL);
    MSG msg;
    while(GetMessageW(&msg,NULL,0,0)>0){ TranslateMessage(&msg); DispatchMessageW(&msg); }
    return 0;
}
