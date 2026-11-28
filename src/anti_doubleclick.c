/*
 * ANTI//DOUBLECLICK — фильтр дребезга кнопок мыши для Windows.
 * Чистый C + WinAPI, без CRT и зависимостей.
 *
 * Принцип: отпускание кнопки придерживается на N мс. Если за это время
 * пришло новое нажатие той же кнопки — это дребезг: оба события выбрасываются,
 * и для системы кнопка просто остаётся зажатой. Иначе отпускание отправляется.
 *
 * Сборка (clang + lld):
 *   clang --target=x86_64-pc-windows-msvc -O2 -ffreestanding -fno-builtin -fno-stack-protector \
 *         -mno-stack-arg-probe -c anti_doubleclick.c -o app.obj
 *   lld-link app.obj app.res user32.lib gdi32.lib kernel32.lib shell32.lib advapi32.lib \
 *         /subsystem:windows /entry:WinMainCRTStartup /nodefaultlib /out:AntiDoubleClick.exe
 */

/* ===================== минимальные объявления WinAPI ===================== */
typedef unsigned short WCHAR; typedef const WCHAR *LPCWSTR; typedef WCHAR *LPWSTR;
typedef unsigned long DWORD; typedef unsigned short WORD; typedef unsigned char BYTE;
typedef int BOOL; typedef unsigned int UINT; typedef long LONG;
typedef unsigned long long ULONG_PTR, WPARAM, size_t; typedef long long LONG_PTR, LPARAM, LRESULT;
typedef void *HANDLE, *HWND, *HINSTANCE, *HICON, *HCURSOR, *HBRUSH, *HDC, *HGDIOBJ, *HBITMAP,
             *HFONT, *HPEN, *HMENU, *HHOOK, *HRGN, *HKEY, *HMODULE;
typedef DWORD COLORREF; typedef WORD ATOM;
#define NULL ((void*)0)
#define TRUE 1
#define FALSE 0

typedef LRESULT (*WNDPROC)(HWND, UINT, WPARAM, LPARAM);
typedef LRESULT (*HOOKPROC)(int, WPARAM, LPARAM);

typedef struct { LONG x, y; } POINT;
typedef struct { LONG left, top, right, bottom; } RECT;
typedef struct { HWND hwnd; UINT message; WPARAM wParam; LPARAM lParam; DWORD time; POINT pt; DWORD lPrivate; } MSG;
typedef struct { UINT cbSize, style; WNDPROC lpfnWndProc; int cbClsExtra, cbWndExtra; HINSTANCE hInstance;
                 HICON hIcon; HCURSOR hCursor; HBRUSH hbrBackground; LPCWSTR lpszMenuName, lpszClassName; HICON hIconSm; } WNDCLASSEXW;
typedef struct { HDC hdc; BOOL fErase; RECT rcPaint; BOOL fRestore, fIncUpdate; BYTE rgbReserved[32]; } PAINTSTRUCT;
typedef struct { POINT pt; DWORD mouseData, flags, time; ULONG_PTR dwExtraInfo; } MSLLHOOKSTRUCT;
typedef struct { LONG dx, dy; DWORD mouseData, dwFlags, time; ULONG_PTR dwExtraInfo; } MOUSEINPUT;
typedef struct { DWORD type; MOUSEINPUT mi; } INPUT;
typedef struct { DWORD cbSize, dwFlags; HWND hwndTrack; DWORD dwHoverTime; } TRACKMOUSEEVENT;
typedef struct { WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds; } SYSTEMTIME;
typedef struct { DWORD Data1; WORD Data2, Data3; BYTE Data4[8]; } GUID;
typedef struct {
    DWORD cbSize; HWND hWnd; UINT uID, uFlags, uCallbackMessage; HICON hIcon; WCHAR szTip[128];
    DWORD dwState, dwStateMask; WCHAR szInfo[256]; UINT uTimeout; WCHAR szInfoTitle[64]; DWORD dwInfoFlags;
    GUID guidItem; HICON hBalloonIcon;
} NOTIFYICONDATAW;

/* kernel32 */
HMODULE GetModuleHandleW(LPCWSTR); void ExitProcess(UINT); HANDLE CreateMutexW(void*, BOOL, LPCWSTR);
DWORD GetLastError(void); DWORD GetModuleFileNameW(HMODULE, LPWSTR, DWORD); int lstrlenW(LPCWSTR);
void GetLocalTime(SYSTEMTIME*); LPWSTR GetCommandLineW(void);
/* user32 */
ATOM RegisterClassExW(const WNDCLASSEXW*);
HWND CreateWindowExW(DWORD, LPCWSTR, LPCWSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, void*);
LRESULT DefWindowProcW(HWND, UINT, WPARAM, LPARAM); BOOL GetMessageW(MSG*, HWND, UINT, UINT);
BOOL TranslateMessage(const MSG*); LRESULT DispatchMessageW(const MSG*); void PostQuitMessage(int);
BOOL ShowWindow(HWND, int); BOOL InvalidateRect(HWND, const RECT*, BOOL);
HDC BeginPaint(HWND, PAINTSTRUCT*); BOOL EndPaint(HWND, const PAINTSTRUCT*); BOOL GetClientRect(HWND, RECT*);
HHOOK SetWindowsHookExW(int, HOOKPROC, HINSTANCE, DWORD); BOOL UnhookWindowsHookEx(HHOOK);
LRESULT CallNextHookEx(HHOOK, int, WPARAM, LPARAM); UINT SendInput(UINT, INPUT*, int);
ULONG_PTR SetTimer(HWND, ULONG_PTR, UINT, void*); BOOL KillTimer(HWND, ULONG_PTR);
HCURSOR LoadCursorW(HINSTANCE, LPCWSTR); HANDLE LoadImageW(HINSTANCE, LPCWSTR, UINT, int, int, UINT);
int SetWindowRgn(HWND, HRGN, BOOL); BOOL DestroyWindow(HWND); BOOL SetForegroundWindow(HWND);
BOOL GetCursorPos(POINT*); HMENU CreatePopupMenu(void); BOOL AppendMenuW(HMENU, UINT, ULONG_PTR, LPCWSTR);
BOOL TrackPopupMenu(HMENU, UINT, int, int, int, HWND, const RECT*); BOOL DestroyMenu(HMENU);
HWND SetCapture(HWND); BOOL ReleaseCapture(void); int FillRect(HDC, const RECT*, HBRUSH);
HWND FindWindowW(LPCWSTR, LPCWSTR); BOOL SetProcessDPIAware(void); HDC GetDC(HWND); int ReleaseDC(HWND, HDC);
int wsprintfW(LPWSTR, LPCWSTR, ...); UINT RegisterWindowMessageW(LPCWSTR); int GetSystemMetrics(int);
BOOL ScreenToClient(HWND, POINT*); int DrawTextW(HDC, LPCWSTR, int, RECT*, UINT);
BOOL TrackMouseEvent(TRACKMOUSEEVENT*); BOOL PostMessageW(HWND, UINT, WPARAM, LPARAM);
BOOL IsWindowVisible(HWND); BOOL IsIconic(HWND); HCURSOR SetCursor(HCURSOR); int MessageBoxW(HWND, LPCWSTR, LPCWSTR, UINT);
/* gdi32 */
HDC CreateCompatibleDC(HDC); HBITMAP CreateCompatibleBitmap(HDC, int, int); HGDIOBJ SelectObject(HDC, HGDIOBJ);
BOOL DeleteObject(HGDIOBJ); BOOL DeleteDC(HDC); BOOL BitBlt(HDC, int, int, int, int, HDC, int, int, DWORD);
HBRUSH CreateSolidBrush(COLORREF); HPEN CreatePen(int, int, COLORREF);
HFONT CreateFontW(int, int, int, int, int, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, LPCWSTR);
COLORREF SetTextColor(HDC, COLORREF); int SetBkMode(HDC, int); BOOL Polygon(HDC, const POINT*, int);
HRGN CreatePolygonRgn(const POINT*, int, int); int GetDeviceCaps(HDC, int); HGDIOBJ GetStockObject(int);
/* shell32 */
BOOL Shell_NotifyIconW(DWORD, NOTIFYICONDATAW*);
/* advapi32 */
LONG RegCreateKeyExW(HKEY, LPCWSTR, DWORD, LPWSTR, DWORD, DWORD, void*, HKEY*, DWORD*);
LONG RegSetValueExW(HKEY, LPCWSTR, DWORD, DWORD, const BYTE*, DWORD);
LONG RegQueryValueExW(HKEY, LPCWSTR, DWORD*, DWORD*, BYTE*, DWORD*);
LONG RegDeleteValueW(HKEY, LPCWSTR); LONG RegCloseKey(HKEY); LONG RegOpenKeyExW(HKEY, LPCWSTR, DWORD, DWORD, HKEY*);

#define HKEY_CURRENT_USER ((HKEY)(LONG_PTR)((LONG)0x80000001))
#define KEY_READ 0x20019
#define KEY_WRITE 0x20006
#define REG_SZ 1
#define REG_DWORD 4

#define WM_CREATE 0x0001
#define WM_DESTROY 0x0002
#define WM_PAINT 0x000F
#define WM_CLOSE 0x0010
#define WM_QUERYENDSESSION 0x0011
#define WM_ERASEBKGND 0x0014
#define WM_ENDSESSION 0x0016
#define WM_SETCURSOR 0x0020
#define WM_NCHITTEST 0x0084
#define WM_TIMER 0x0113
#define WM_MOUSEMOVE 0x0200
#define WM_LBUTTONDOWN 0x0201
#define WM_LBUTTONUP 0x0202
#define WM_RBUTTONDOWN 0x0204
#define WM_RBUTTONUP 0x0205
#define WM_MBUTTONDOWN 0x0207
#define WM_MBUTTONUP 0x0208
#define WM_MOUSEWHEEL 0x020A
#define WM_XBUTTONDOWN 0x020B
#define WM_XBUTTONUP 0x020C
#define WM_MOUSELEAVE 0x02A3
#define WM_APP 0x8000
#define WM_TRAY (WM_APP + 1)
#define WM_APP_SHOW (WM_APP + 2)
#define WM_APP_BOUNCE (WM_APP + 3)
#define WM_APP_MISS (WM_APP + 4)
#define MY_MAGIC 0x2077D0B1u   /* метка наших собственных событий */

#define WH_MOUSE_LL 14
#define HC_ACTION 0
#define LLMHF_INJECTED 1
#define HTCLIENT 1
#define HTCAPTION 2
#define WS_POPUP 0x80000000UL
#define WS_MINIMIZEBOX 0x00020000UL
#define WS_SYSMENU 0x00080000UL
#define WS_EX_APPWINDOW 0x00040000UL
#define SW_HIDE 0
#define SW_SHOW 5
#define SW_MINIMIZE 6
#define SW_RESTORE 9
#define TRANSPARENT 1
#define NULL_BRUSH 5
#define NULL_PEN 8
#define PS_SOLID 0
#define SRCCOPY 0x00CC0020
#define DT_LEFT 0
#define DT_CENTER 1
#define DT_RIGHT 2
#define DT_VCENTER 4
#define DT_SINGLELINE 0x20
#define DT_NOPREFIX 0x800
#define NIM_ADD 0
#define NIM_MODIFY 1
#define NIM_DELETE 2
#define NIF_MESSAGE 1
#define NIF_ICON 2
#define NIF_TIP 4
#define NIF_INFO 0x10
#define NIIF_INFO 1
#define MF_STRING 0
#define MF_CHECKED 8
#define MF_SEPARATOR 0x800
#define TPM_RIGHTBUTTON 2
#define TPM_RETURNCMD 0x100
#define TME_LEAVE 2
#define MOUSEEVENTF_LEFTUP 0x0004
#define MOUSEEVENTF_RIGHTUP 0x0010
#define MOUSEEVENTF_MIDDLEUP 0x0040
#define MOUSEEVENTF_XUP 0x0100
#define ERROR_ALREADY_EXISTS 183
#define LOGPIXELSY 90
#define IMAGE_ICON 1
#define SM_CXSCREEN 0
#define SM_CYSCREEN 1
#define SM_CXICON 11
#define SM_CYICON 12
#define SM_CXSMICON 49
#define SM_CYSMICON 50
#define MB_ICONERROR 0x10

#define MAKEINTRESOURCEW(i) ((LPCWSTR)(ULONG_PTR)(WORD)(i))
#define LOWORD(x) ((WORD)((ULONG_PTR)(x) & 0xFFFF))
#define HIWORD(x) ((WORD)(((ULONG_PTR)(x) >> 16) & 0xFFFF))
#define GET_X(lp) ((int)(short)LOWORD(lp))
#define GET_Y(lp) ((int)(short)HIWORD(lp))
#define RGB(r, g, b) ((COLORREF)((r) | ((g) << 8) | ((b) << 16)))

/* компилятор может сам вставить вызовы memset/memcpy */
void *memset(void *d, int c, size_t n) { volatile BYTE *p = d; while (n--) *p++ = (BYTE)c; return d; }
void *memcpy(void *d, const void *s, size_t n) { volatile BYTE *p = d; const BYTE *q = s; while (n--) *p++ = *q++; return d; }

/* ============================== состояние ============================== */
#define CLASSNAME L"AntiDoubleClick.Window"
#define REG_APP   L"Software\\AntiDoubleClick"
#define REG_RUN   L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
#define TIMER_ANIM 1
#define TIMER_TRAY 2
#define TIMER_UP0 10
#define BASE_W 460
#define BASE_H 624
#define THR_MIN 20
#define THR_MAX 150
#define THR_STEPS 27   /* (150-20)/5 + 1 */

static HINSTANCE g_inst; static HWND g_hwnd; static HHOOK g_hook;
static HICON g_icon, g_iconSm; static int g_dpi = 96;
static HFONT fTitle, fBig, fMid, fBtn, fMono, fMonoS;

static volatile int g_enabled = 1;
static int g_thr = 80;
static DWORD g_mask = 7;                    /* L R M */
static DWORD g_total = 0;
static int g_lastMs = -1;
static int g_autostart = 0;
static int g_pending[5]; static DWORD g_upTime[5], g_realUp[5]; static int g_hasUp[5];

static int g_hover, g_tracking, g_dragging, g_hintShown;
static int g_tick, g_blink, g_glitch, g_flash;
static unsigned g_seed = 0x2077C0DE;
static UINT g_msgTaskbar;
static NOTIFYICONDATAW g_nid;
static WCHAR g_log[4][96];

static const LPCWSTR BTN_LOG[5] = { L"ЛЕВАЯ", L"ПРАВАЯ", L"СРЕДНЯЯ", L"X1", L"X2" };
static const LPCWSTR BTN_UI[5]  = { L"ЛЕВАЯ", L"ПРАВАЯ", L"СРЕДН.", L"X1", L"X2" };

/* палитра */
#define C_BG     RGB(9, 9, 13)
#define C_SCAN   RGB(6, 6, 9)
#define C_GRID   RGB(19, 19, 27)
#define C_PANEL  RGB(16, 16, 23)
#define C_YEL    RGB(252, 238, 10)
#define C_YELHI  RGB(255, 248, 120)
#define C_YELDIM RGB(120, 112, 8)
#define C_YELOFF RGB(42, 40, 8)
#define C_CYAN   RGB(0, 240, 255)
#define C_CYANBG RGB(0, 44, 52)
#define C_RED    RGB(255, 0, 60)
#define C_REDBG  RGB(42, 0, 12)
#define C_GRAY   RGB(96, 96, 110)
#define C_BLACK  RGB(8, 8, 10)

/* раскладка (в базовых пикселях при 96 dpi) */
typedef struct { int l, t, r, b; } BR;
static const BR R_MIN = {380, 6, 412, 30}, R_CLOSE = {420, 6, 452, 30};
static const BR R_TOGGLE = {20, 140, 440, 196};
static const BR R_SLIDER = {20, 350, 440, 378};
static const BR R_AUTO = {20, 474, 330, 498};
static BR BtnRect(int i) { BR r = {20 + i * 86, 426, 20 + i * 86 + 76, 462}; return r; }

enum { H_NONE, H_MIN, H_CLOSE, H_TOGGLE, H_SLIDER, H_AUTO, H_BTN0 = 10 };

#define S(v) ((v) * g_dpi / 96)

static unsigned Rnd(void) { g_seed = g_seed * 1103515245u + 12345u; return (g_seed >> 16) & 0x7FFF; }
static void Wcpy(WCHAR *d, LPCWSTR s, int max) { int i = 0; while (s[i] && i < max - 1) { d[i] = s[i]; i++; } d[i] = 0; }
static int In(BR r, int x, int y) { return x >= r.l && x < r.r && y >= r.t && y < r.b; }
static int HasArg(LPCWSTR a) {
    LPCWSTR s = GetCommandLineW();
    for (; *s; s++) { int i = 0; while (a[i] && s[i] == a[i]) i++; if (!a[i]) return 1; }
    return 0;
}

/* ============================== настройки ============================== */
static DWORD RegGetDw(HKEY k, LPCWSTR name, DWORD def) {
    DWORD v, sz = sizeof v, type;
    if (RegQueryValueExW(k, name, NULL, &type, (BYTE*)&v, &sz) == 0 && type == REG_DWORD) return v;
    return def;
}
static void LoadSettings(void) {
    HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, REG_APP, 0, KEY_READ, &k) == 0) {
        g_thr = (int)RegGetDw(k, L"Threshold", 80);
        g_mask = RegGetDw(k, L"Buttons", 7) & 0x1F;
        g_enabled = RegGetDw(k, L"Enabled", 1) ? 1 : 0;
        g_total = RegGetDw(k, L"Total", 0);
        RegCloseKey(k);
    }
    if (g_thr < THR_MIN) g_thr = THR_MIN;
    if (g_thr > THR_MAX) g_thr = THR_MAX;
    g_autostart = 0;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, REG_RUN, 0, KEY_READ, &k) == 0) {
        DWORD type, sz = 0;
        if (RegQueryValueExW(k, L"AntiDoubleClick", NULL, &type, NULL, &sz) == 0) g_autostart = 1;
        RegCloseKey(k);
    }
}
static void SaveSettings(void) {
    HKEY k; DWORD v;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, REG_APP, 0, NULL, 0, KEY_WRITE, NULL, &k, NULL) == 0) {
        v = (DWORD)g_thr; RegSetValueExW(k, L"Threshold", 0, REG_DWORD, (BYTE*)&v, 4);
        v = g_mask;       RegSetValueExW(k, L"Buttons", 0, REG_DWORD, (BYTE*)&v, 4);
        v = g_enabled;    RegSetValueExW(k, L"Enabled", 0, REG_DWORD, (BYTE*)&v, 4);
        v = g_total;      RegSetValueExW(k, L"Total", 0, REG_DWORD, (BYTE*)&v, 4);
        RegCloseKey(k);
    }
}
static void SetAutostart(int on) {
    HKEY k;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, REG_RUN, 0, NULL, 0, KEY_WRITE, NULL, &k, NULL) != 0) return;
    if (on) {
        WCHAR path[520], cmd[600];
        GetModuleFileNameW(NULL, path, 520);
        wsprintfW(cmd, L"\"%s\" /tray", path);
        RegSetValueExW(k, L"AntiDoubleClick", 0, REG_SZ, (BYTE*)cmd, (DWORD)(lstrlenW(cmd) + 1) * 2);
    } else {
        RegDeleteValueW(k, L"AntiDoubleClick");
    }
    RegCloseKey(k);
    g_autostart = on;
}

/* ================================ лог ================================= */
static void AddLog(LPCWSTR s) {
    SYSTEMTIME t; int i;
    for (i = 3; i > 0; i--) Wcpy(g_log[i], g_log[i - 1], 96);
    GetLocalTime(&t);
    wsprintfW(g_log[0], L"%02d:%02d:%02d  %s", t.wHour, t.wMinute, t.wSecond, s);
}

/* ================================ трей ================================ */
static BOOL Tray(DWORD msg) {
    g_nid.cbSize = sizeof g_nid; g_nid.hWnd = g_hwnd; g_nid.uID = 1;
    g_nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    g_nid.uCallbackMessage = WM_TRAY; g_nid.hIcon = g_iconSm;
    wsprintfW(g_nid.szTip, L"Anti-DoubleClick: %s | перехвачено: %lu",
              g_enabled ? L"активен" : L"выключен", g_total);
    return Shell_NotifyIconW(msg, &g_nid);
}
static void TrayBalloon(LPCWSTR title, LPCWSTR text) {
    Tray(NIM_MODIFY);
    g_nid.uFlags = NIF_INFO; g_nid.dwInfoFlags = NIIF_INFO;
    Wcpy(g_nid.szInfoTitle, title, 64); Wcpy(g_nid.szInfo, text, 256);
    Shell_NotifyIconW(NIM_MODIFY, &g_nid);
    g_nid.szInfo[0] = 0;
}

/* ============================ ядро фильтра ============================ */
static void SendUp(int b) {
    static const DWORD fl[5] = { MOUSEEVENTF_LEFTUP, MOUSEEVENTF_RIGHTUP, MOUSEEVENTF_MIDDLEUP, MOUSEEVENTF_XUP, MOUSEEVENTF_XUP };
    INPUT in; memset(&in, 0, sizeof in);
    in.type = 0; in.mi.dwExtraInfo = MY_MAGIC; in.mi.dwFlags = fl[b]; in.mi.mouseData = b == 3 ? 1 : b == 4 ? 2 : 0;
    SendInput(1, &in, sizeof in);
}
static void Flush(int b) {
    if (g_pending[b]) { g_pending[b] = 0; KillTimer(g_hwnd, TIMER_UP0 + b); SendUp(b); }
}
static void FlushAll(void) { int b; for (b = 0; b < 5; b++) Flush(b); }

static void OnMiss(int b, int ms, int soft) {
    WCHAR m[96];
    wsprintfW(m, L"[%s] ПОВТОР ЧЕРЕЗ %d MS > ОКНА, ПРОПУЩЕН%s", BTN_LOG[b], ms, soft ? L" (П)" : L"");
    AddLog(m);
    if (IsWindowVisible(g_hwnd)) InvalidateRect(g_hwnd, NULL, FALSE);
}
static void OnBounce(int b, int ms, int soft) {
    WCHAR m[80];
    g_total++; g_lastMs = ms; g_flash = 5;
    wsprintfW(m, L"[%s] ДРЕБЕЗГ %d MS >> ЗАБЛОКИРОВАН%s", BTN_LOG[b], ms, soft ? L" (П)" : L"");
    AddLog(m);
    Tray(NIM_MODIFY);
    if (IsWindowVisible(g_hwnd)) InvalidateRect(g_hwnd, NULL, FALSE);
}

static LRESULT HookProc(int code, WPARAM wp, LPARAM lp) {
    if (code == HC_ACTION && g_enabled) {
        MSLLHOOKSTRUCT *m = (MSLLHOOKSTRUCT*)lp;
        if (m->dwExtraInfo != MY_MAGIC) {              /* свои события пропускаем, чужие программные — фильтруем */
            int soft = (m->flags & LLMHF_INJECTED) ? 1 : 0;
            int b = -1, down = 0;
            switch (wp) {
            case WM_LBUTTONDOWN: down = 1; /* fallthrough */ case WM_LBUTTONUP: b = 0; break;
            case WM_RBUTTONDOWN: down = 1; /* fallthrough */ case WM_RBUTTONUP: b = 1; break;
            case WM_MBUTTONDOWN: down = 1; /* fallthrough */ case WM_MBUTTONUP: b = 2; break;
            case WM_XBUTTONDOWN: down = 1; /* fallthrough */
            case WM_XBUTTONUP: b = HIWORD(m->mouseData) == 1 ? 3 : 4; break;
            }
            if (b >= 0 && ((g_mask >> b) & 1)) {
                if (down) {
                    int gap = (int)(m->time - g_realUp[b]);
                    if (g_pending[b]) {                         /* дребезг: склеиваем */
                        g_pending[b] = 0;
                        KillTimer(g_hwnd, TIMER_UP0 + b);
                        PostMessageW(g_hwnd, WM_APP_BOUNCE, (WPARAM)(b | (soft << 8)), (LPARAM)gap);
                        return 1;
                    }
                    if (g_hasUp[b] && gap >= 0 && gap < 400)   /* быстрый повтор, но уже за окном */
                        PostMessageW(g_hwnd, WM_APP_MISS, (WPARAM)(b | (soft << 8)), (LPARAM)gap);
                } else {
                    if (g_pending[b]) { KillTimer(g_hwnd, TIMER_UP0 + b); SendUp(b); }
                    g_realUp[b] = m->time; g_hasUp[b] = 1;
                    g_pending[b] = 1; g_upTime[b] = m->time;
                    SetTimer(g_hwnd, TIMER_UP0 + b, (UINT)g_thr, NULL);
                    return 1;                                   /* придерживаем отпускание */
                }
            }
        }
    }
    return CallNextHookEx(g_hook, code, wp, lp);
}

/* ============================== отрисовка ============================== */
static void Fill(HDC dc, int x, int y, int w, int h, COLORREF c) {
    RECT r = { S(x), S(y), S(x + w), S(y + h) }; HBRUSH b = CreateSolidBrush(c);
    FillRect(dc, &r, b); DeleteObject(b);
}
static void FillPx(HDC dc, int x, int y, int w, int h, COLORREF c) {
    RECT r = { x, y, x + w, y + h }; HBRUSH b = CreateSolidBrush(c);
    FillRect(dc, &r, b); DeleteObject(b);
}
/* панель со скошенными углами: верхний-левый и нижний-правый */
static void Box(HDC dc, int x, int y, int w, int h, int cut, int filled, COLORREF fill, int pw, COLORREF line) {
    int X = S(x), Y = S(y), W = S(w), H = S(h), C = S(cut);
    POINT p[6] = { {X + C, Y}, {X + W, Y}, {X + W, Y + H - C}, {X + W - C, Y + H}, {X, Y + H}, {X, Y + C} };
    HPEN pen = pw ? CreatePen(PS_SOLID, S(pw) > 0 ? S(pw) : 1, line) : NULL;
    HBRUSH br = filled ? CreateSolidBrush(fill) : NULL;
    HGDIOBJ op = SelectObject(dc, pen ? (HGDIOBJ)pen : GetStockObject(NULL_PEN));
    HGDIOBJ ob = SelectObject(dc, br ? (HGDIOBJ)br : GetStockObject(NULL_BRUSH));
    Polygon(dc, p, 6);
    SelectObject(dc, op); SelectObject(dc, ob);
    if (pen) DeleteObject(pen);
    if (br) DeleteObject(br);
}
static void Txt(HDC dc, HFONT f, COLORREF c, int x, int y, int w, int h, LPCWSTR s, UINT fmt) {
    RECT r = { S(x), S(y), S(x + w), S(y + h) };
    HGDIOBJ o = SelectObject(dc, f); SetTextColor(dc, c);
    DrawTextW(dc, s, -1, &r, fmt | DT_SINGLELINE | DT_NOPREFIX | DT_VCENTER);
    SelectObject(dc, o);
}

static void Paint(HWND h) {
    PAINTSTRUCT ps; RECT rc; int W, H, i, x, y;
    WCHAR buf[96];
    HDC wdc = BeginPaint(h, &ps);
    GetClientRect(h, &rc); W = rc.right; H = rc.bottom;
    HDC dc = CreateCompatibleDC(wdc);
    HBITMAP bm = CreateCompatibleBitmap(wdc, W, H);
    HGDIOBJ obm = SelectObject(dc, bm);
    SetBkMode(dc, TRANSPARENT);

    /* фон: сетка + сканлайны */
    FillPx(dc, 0, 0, W, H, C_BG);
    for (x = 0; x < BASE_W; x += 24) Fill(dc, x, 36, 1, BASE_H - 36, C_GRID);
    for (y = 36; y < BASE_H; y += 24) Fill(dc, 0, y, BASE_W, 1, C_GRID);
    for (y = 0; y < H; y += 3) FillPx(dc, 0, y, W, 1, C_SCAN);

    /* заголовок окна */
    Txt(dc, fMonoS, C_YEL, 26, 6, 300, 24, L"SYS://INPUT_FILTER   v1.1   [ONLINE]", DT_LEFT);
    Box(dc, R_MIN.l, R_MIN.t, 32, 24, 6, g_hover == H_MIN, C_YEL, 1, C_YEL);
    Txt(dc, fBtn, g_hover == H_MIN ? C_BLACK : C_YEL, R_MIN.l, R_MIN.t - 2, 32, 24, L"_", DT_CENTER);
    Box(dc, R_CLOSE.l, R_CLOSE.t, 32, 24, 6, g_hover == H_CLOSE, C_RED, 1, C_RED);
    Txt(dc, fBtn, g_hover == H_CLOSE ? C_BLACK : C_RED, R_CLOSE.l, R_CLOSE.t, 32, 24, L"X", DT_CENTER);
    Fill(dc, 0, 36, BASE_W, 1, C_YELDIM);
    Fill(dc, 18, 34, 170, 3, C_YEL);
    Fill(dc, 196, 34, 14, 3, C_RED);

    /* большой заголовок с глитчем */
    if (g_glitch) {
        int o = (int)(Rnd() % 9) - 4;
        Txt(dc, fTitle, C_RED, 18 + o, 44, 430, 56, L"ANTI//DOUBLECLICK", DT_LEFT);
        Txt(dc, fTitle, C_CYAN, 22 - o, 46, 430, 56, L"ANTI//DOUBLECLICK", DT_LEFT);
        Txt(dc, fTitle, C_YEL, 20, 44, 430, 56, L"ANTI//DOUBLECLICK", DT_LEFT);
        for (i = 0; i < 3; i++)
            Fill(dc, 20 + (int)(Rnd() % 220), 48 + (int)(Rnd() % 46), 30 + (int)(Rnd() % 170), 2 + (int)(Rnd() % 3), (i & 1) ? C_CYAN : C_RED);
    } else {
        Txt(dc, fTitle, RGB(0, 110, 120), 23, 47, 430, 56, L"ANTI//DOUBLECLICK", DT_LEFT);
        Txt(dc, fTitle, C_YEL, 20, 44, 430, 56, L"ANTI//DOUBLECLICK", DT_LEFT);
    }
    wsprintfW(buf, L"// ФИЛЬТР ДРЕБЕЗГА КНОПОК МЫШИ%s", g_blink ? L"_" : L"");
    Txt(dc, fMono, C_CYAN, 22, 98, 420, 20, buf, DT_LEFT);
    Fill(dc, 20, 124, 300, 2, C_YEL);
    Fill(dc, 326, 122, 10, 6, C_YEL); Fill(dc, 340, 122, 10, 6, C_YEL); Fill(dc, 354, 122, 10, 6, C_RED);
    Txt(dc, fMonoS, C_YELDIM, 368, 116, 72, 18, L"0x2A7F", DT_RIGHT);

    /* главный переключатель */
    if (g_enabled) {
        Box(dc, 20, 140, 420, 56, 14, 1, g_hover == H_TOGGLE ? C_YELHI : C_YEL, 0, 0);
        Txt(dc, fMid, C_BLACK, 40, 140, 300, 56, L">> ФИЛЬТР АКТИВЕН", DT_LEFT);
        Txt(dc, fMonoS, C_BLACK, 280, 140, 145, 56, L"[ ВЫКЛЮЧИТЬ ]", DT_RIGHT);
    } else {
        Box(dc, 20, 140, 420, 56, 14, 1, g_hover == H_TOGGLE ? RGB(70, 0, 20) : C_REDBG, 2, C_RED);
        Txt(dc, fMid, C_RED, 40, 140, 300, 56, L"// ФИЛЬТР ОТКЛЮЧЁН", DT_LEFT);
        Txt(dc, fMonoS, C_RED, 280, 140, 145, 56, L"[ ВКЛЮЧИТЬ ]", DT_RIGHT);
    }

    /* статистика */
    Box(dc, 20, 212, 200, 96, 12, 1, C_PANEL, 1, g_flash ? C_RED : C_YELDIM);
    Fill(dc, 204, 218, 8, 4, g_flash ? C_RED : C_YEL);
    Txt(dc, fMonoS, C_YELDIM, 34, 218, 180, 18, L"ПЕРЕХВАЧЕНО", DT_LEFT);
    wsprintfW(buf, L"%lu", g_total);
    Txt(dc, fBig, g_flash ? C_RED : C_CYAN, 32, 238, 180, 62, buf, DT_LEFT);

    Box(dc, 240, 212, 200, 96, 12, 1, C_PANEL, 1, C_YELDIM);
    Fill(dc, 424, 218, 8, 4, C_YEL);
    Txt(dc, fMonoS, C_YELDIM, 254, 218, 180, 18, L"ПОСЛЕДНИЙ ДРЕБЕЗГ", DT_LEFT);
    if (g_lastMs >= 0) wsprintfW(buf, L"%d MS", g_lastMs); else Wcpy(buf, L"---", 96);
    Txt(dc, fBig, C_YEL, 252, 238, 180, 62, buf, DT_LEFT);

    /* слайдер порога */
    Txt(dc, fMono, C_YEL, 20, 322, 250, 24, L"ОКНО ДРЕБЕЗГА", DT_LEFT);
    wsprintfW(buf, L"%d MS", g_thr);
    Txt(dc, fMid, g_hover == H_SLIDER || g_dragging ? C_CYAN : C_YEL, 260, 318, 180, 30, buf, DT_RIGHT);
    for (i = 0; i < THR_STEPS; i++) {
        int x0 = 20 + i * 420 / THR_STEPS, x1 = 20 + (i + 1) * 420 / THR_STEPS - 3;
        int v = THR_MIN + 5 * i;
        COLORREF c = v < g_thr ? C_YEL : v == g_thr ? C_CYAN : C_YELOFF;
        Fill(dc, x0, v == g_thr ? 348 : 352, x1 - x0, v == g_thr ? 30 : 22, c);
    }
    Txt(dc, fMonoS, C_GRAY, 20, 380, 200, 18, L"< МЕНЬШЕ ЗАДЕРЖКА", DT_LEFT);
    Txt(dc, fMonoS, C_GRAY, 240, 380, 200, 18, L"БОЛЬШЕ ЗАЩИТА >", DT_RIGHT);

    /* кнопки */
    Txt(dc, fMono, C_YEL, 20, 402, 300, 22, L"КНОПКИ МЫШИ", DT_LEFT);
    for (i = 0; i < 5; i++) {
        BR r = BtnRect(i); int on = (g_mask >> i) & 1, hv = g_hover == H_BTN0 + i;
        Box(dc, r.l, r.t, 76, 36, 8, 1, on ? C_CYANBG : (hv ? RGB(28, 28, 36) : C_PANEL), 1, on ? C_CYAN : (hv ? C_YEL : C_GRAY));
        Txt(dc, fBtn, on ? C_CYAN : (hv ? C_YEL : C_GRAY), r.l, r.t, 76, 36, BTN_UI[i], DT_CENTER);
    }

    /* автозапуск */
    Box(dc, 20, 478, 16, 16, 4, 0, 0, 1, g_autostart ? C_CYAN : (g_hover == H_AUTO ? C_YEL : C_GRAY));
    if (g_autostart) Fill(dc, 24, 482, 9, 9, C_CYAN);
    Txt(dc, fMono, g_autostart ? C_CYAN : (g_hover == H_AUTO ? C_YEL : C_GRAY), 46, 474, 300, 24,
        L"АВТОЗАПУСК С WINDOWS (В ТРЕЕ)", DT_LEFT);

    /* журнал */
    Box(dc, 20, 506, 420, 86, 10, 1, C_PANEL, 1, C_YELDIM);
    Txt(dc, fMonoS, C_YEL, 34, 509, 300, 16, L"// ЖУРНАЛ СОБЫТИЙ", DT_LEFT);
    for (i = 0; i < 4; i++) {
        static const COLORREF lc[4] = { C_YEL, RGB(170, 160, 40), RGB(120, 112, 30), RGB(80, 76, 24) };
        Txt(dc, fMonoS, lc[i], 34, 526 + i * 15, 400, 15, g_log[i], DT_LEFT);
    }

    /* подвал */
    Txt(dc, fMonoS, C_GRAY, 20, 598, 420, 18, L"[X] = В ТРЕЙ   //   ВЫХОД: ПКМ ПО ИКОНКЕ В ТРЕЕ", DT_CENTER);

    /* рамка окна */
    Box(dc, 1, 1, BASE_W - 3, BASE_H - 3, 17, 0, 0, 2, C_YEL);
    Fill(dc, BASE_W - 70, BASE_H - 5, 40, 3, C_CYAN);

    BitBlt(wdc, 0, 0, W, H, dc, 0, 0, SRCCOPY);
    SelectObject(dc, obm); DeleteObject(bm); DeleteDC(dc);
    EndPaint(h, &ps);
}

/* ============================ взаимодействие ============================ */
static int HitId(int x, int y) {
    int i;
    if (In(R_MIN, x, y)) return H_MIN;
    if (In(R_CLOSE, x, y)) return H_CLOSE;
    if (In(R_TOGGLE, x, y)) return H_TOGGLE;
    if (In(R_SLIDER, x, y)) return H_SLIDER;
    if (In(R_AUTO, x, y)) return H_AUTO;
    for (i = 0; i < 5; i++) if (In(BtnRect(i), x, y)) return H_BTN0 + i;
    return H_NONE;
}
static void SetThrFromX(int bx) {
    int i = (bx - R_SLIDER.l) * THR_STEPS / (R_SLIDER.r - R_SLIDER.l);
    if (i < 0) i = 0;
    if (i >= THR_STEPS) i = THR_STEPS - 1;
    if (g_thr != THR_MIN + 5 * i) { g_thr = THR_MIN + 5 * i; InvalidateRect(g_hwnd, NULL, FALSE); }
}
static void SetEnabled(int on) {
    if (!on) FlushAll();
    g_enabled = on;
    AddLog(on ? L"ФИЛЬТР ВКЛЮЧЁН" : L"ФИЛЬТР ОТКЛЮЧЁН");
    Tray(NIM_MODIFY); SaveSettings();
    InvalidateRect(g_hwnd, NULL, FALSE);
}
static void ShowMain(void) {
    ShowWindow(g_hwnd, SW_SHOW);
    if (IsIconic(g_hwnd)) ShowWindow(g_hwnd, SW_RESTORE);
    SetForegroundWindow(g_hwnd);
    SetTimer(g_hwnd, TIMER_ANIM, 110, NULL);
}
static void HideToTray(void) {
    ShowWindow(g_hwnd, SW_HIDE);
    KillTimer(g_hwnd, TIMER_ANIM);
    SaveSettings();
    if (!g_hintShown) { g_hintShown = 1; TrayBalloon(L"ANTI//DOUBLECLICK", L"Фильтр работает в трее. Выход — правый клик по иконке."); }
}
static void TrayMenu(HWND h) {
    POINT p; int cmd; HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING, 1, L"Открыть");
    AppendMenuW(m, MF_STRING | (g_enabled ? MF_CHECKED : 0), 2, L"Фильтр включён");
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING, 3, L"Выход");
    GetCursorPos(&p); SetForegroundWindow(h);
    cmd = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0, h, NULL);
    PostMessageW(h, 0, 0, 0);
    DestroyMenu(m);
    if (cmd == 1) ShowMain();
    else if (cmd == 2) SetEnabled(!g_enabled);
    else if (cmd == 3) DestroyWindow(h);
}

static LRESULT WndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    int bx, by, id;
    switch (msg) {
    case WM_CREATE: {
        int W = S(BASE_W), H = S(BASE_H), C = S(18);
        POINT p[6] = { {C, 0}, {W, 0}, {W, H - C}, {W - C, H}, {0, H}, {0, C} };
        g_hwnd = h;
        SetWindowRgn(h, CreatePolygonRgn(p, 6, 2), TRUE);
        if (!Tray(NIM_ADD)) SetTimer(h, TIMER_TRAY, 3000, NULL);   /* панель задач ещё не готова */
        return 0;
    }
    case WM_NCHITTEST: {
        LRESULT r = DefWindowProcW(h, msg, wp, lp);
        if (r == HTCLIENT) {
            POINT p = { GET_X(lp), GET_Y(lp) }; ScreenToClient(h, &p);
            bx = p.x * 96 / g_dpi; by = p.y * 96 / g_dpi;
            if (by < 36 && !In(R_MIN, bx, by) && !In(R_CLOSE, bx, by)) return HTCAPTION;
        }
        return r;
    }
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT && g_hover != H_NONE) { SetCursor(LoadCursorW(NULL, MAKEINTRESOURCEW(32649))); return TRUE; }
        break;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: Paint(h); return 0;
    case WM_MOUSEMOVE:
        bx = GET_X(lp) * 96 / g_dpi; by = GET_Y(lp) * 96 / g_dpi;
        if (g_dragging) SetThrFromX(bx);
        id = HitId(bx, by);
        if (id != g_hover) { g_hover = id; InvalidateRect(h, NULL, FALSE); }
        if (!g_tracking) { TRACKMOUSEEVENT t = { sizeof t, TME_LEAVE, h, 0 }; TrackMouseEvent(&t); g_tracking = 1; }
        return 0;
    case WM_MOUSELEAVE:
        g_tracking = 0;
        if (!g_dragging) { g_hover = H_NONE; InvalidateRect(h, NULL, FALSE); }
        return 0;
    case WM_LBUTTONDOWN:
        bx = GET_X(lp) * 96 / g_dpi; by = GET_Y(lp) * 96 / g_dpi;
        id = HitId(bx, by);
        if (id == H_MIN) ShowWindow(h, SW_MINIMIZE);
        else if (id == H_CLOSE) HideToTray();
        else if (id == H_TOGGLE) SetEnabled(!g_enabled);
        else if (id == H_SLIDER) { g_dragging = 1; SetCapture(h); SetThrFromX(bx); }
        else if (id == H_AUTO) { SetAutostart(!g_autostart); AddLog(g_autostart ? L"АВТОЗАПУСК ВКЛЮЧЁН" : L"АВТОЗАПУСК ОТКЛЮЧЁН"); }
        else if (id >= H_BTN0) {
            int b = id - H_BTN0;
            if ((g_mask >> b) & 1) Flush(b);
            g_mask ^= 1u << b; SaveSettings();
        }
        InvalidateRect(h, NULL, FALSE);
        return 0;
    case WM_LBUTTONUP:
        if (g_dragging) {
            WCHAR m[64];
            g_dragging = 0; ReleaseCapture(); SaveSettings();
            wsprintfW(m, L"ОКНО ДРЕБЕЗГА = %d MS", g_thr); AddLog(m);
            InvalidateRect(h, NULL, FALSE);
        }
        return 0;
    case WM_MOUSEWHEEL: {
        int d = (short)HIWORD(wp) > 0 ? 5 : -5, v = g_thr + d;
        if (v >= THR_MIN && v <= THR_MAX) { g_thr = v; SaveSettings(); InvalidateRect(h, NULL, FALSE); }
        return 0;
    }
    case WM_TIMER:
        if (wp == TIMER_TRAY) {
            if (Tray(NIM_ADD)) KillTimer(h, TIMER_TRAY);
        } else if (wp == TIMER_ANIM) {
            if (!IsWindowVisible(h) || IsIconic(h)) return 0;
            g_tick++;
            if (g_tick % 5 == 0) g_blink = !g_blink;
            if (g_glitch) g_glitch--; else if (Rnd() % 45 == 0) g_glitch = 2 + Rnd() % 3;
            if (g_flash) g_flash--;
            InvalidateRect(h, NULL, FALSE);
        } else if (wp >= TIMER_UP0 && wp < TIMER_UP0 + 5) {
            int b = (int)(wp - TIMER_UP0);
            KillTimer(h, wp);
            if (g_pending[b]) { g_pending[b] = 0; SendUp(b); }
        }
        return 0;
    case WM_TRAY:
        if (LOWORD(lp) == WM_LBUTTONUP) ShowMain();
        else if (LOWORD(lp) == WM_RBUTTONUP) TrayMenu(h);
        return 0;
    case WM_APP_SHOW: ShowMain(); return 0;
    case WM_APP_BOUNCE: OnBounce((int)(wp & 0xFF), (int)lp, (int)((wp >> 8) & 1)); return 0;
    case WM_APP_MISS: OnMiss((int)(wp & 0xFF), (int)lp, (int)((wp >> 8) & 1)); return 0;
    case WM_CLOSE: HideToTray(); return 0;
    case WM_QUERYENDSESSION: SaveSettings(); return TRUE;
    case WM_ENDSESSION: if (wp) { FlushAll(); SaveSettings(); } return 0;
    case WM_DESTROY:
        FlushAll();
        if (g_hook) UnhookWindowsHookEx(g_hook);
        Tray(NIM_DELETE);
        SaveSettings();
        PostQuitMessage(0);
        return 0;
    }
    if (msg == g_msgTaskbar && g_msgTaskbar) { Tray(NIM_ADD); return 0; }
    return DefWindowProcW(h, msg, wp, lp);
}

/* ================================ запуск ================================ */
static HFONT Font(int px, int weight, LPCWSTR face) {
    return CreateFontW(-S(px), 0, 0, 0, weight, 0, 0, 0, 1 /*DEFAULT_CHARSET*/, 0, 0, 5 /*CLEARTYPE*/, 0, face);
}

static int Main(void) {
    MSG msg; WNDCLASSEXW wc; HDC sdc;
    CreateMutexW(NULL, FALSE, L"AntiDoubleClick.SingleInstance");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND w = FindWindowW(CLASSNAME, NULL);
        if (w) PostMessageW(w, WM_APP_SHOW, 0, 0);
        return 0;
    }
    SetProcessDPIAware();
    sdc = GetDC(NULL); g_dpi = GetDeviceCaps(sdc, LOGPIXELSY); ReleaseDC(NULL, sdc);
    if (g_dpi < 96) g_dpi = 96;
    g_inst = GetModuleHandleW(NULL);
    LoadSettings();
    if (g_autostart) SetAutostart(1);   /* обновить путь, если exe переместили */

    fTitle = Font(46, 700, L"Bahnschrift SemiBold Condensed");
    fBig   = Font(44, 600, L"Bahnschrift SemiBold Condensed");
    fMid   = Font(24, 600, L"Bahnschrift SemiBold Condensed");
    fBtn   = Font(17, 600, L"Bahnschrift SemiBold Condensed");
    fMono  = Font(14, 400, L"Consolas");
    fMonoS = Font(12, 400, L"Consolas");
    g_icon   = LoadImageW(g_inst, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), 0);
    g_iconSm = LoadImageW(g_inst, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);

    memset(&wc, 0, sizeof wc);
    wc.cbSize = sizeof wc; wc.lpfnWndProc = WndProc; wc.hInstance = g_inst;
    wc.hIcon = g_icon; wc.hIconSm = g_iconSm; wc.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
    wc.lpszClassName = CLASSNAME;
    RegisterClassExW(&wc);

    g_msgTaskbar = RegisterWindowMessageW(L"TaskbarCreated");
    AddLog(L"СИСТЕМА ОНЛАЙН // ХУК МЫШИ УСТАНОВЛЕН");

    CreateWindowExW(WS_EX_APPWINDOW, CLASSNAME, L"Anti-DoubleClick", WS_POPUP | WS_MINIMIZEBOX | WS_SYSMENU,
                    (GetSystemMetrics(SM_CXSCREEN) - S(BASE_W)) / 2, (GetSystemMetrics(SM_CYSCREEN) - S(BASE_H)) / 2,
                    S(BASE_W), S(BASE_H), NULL, NULL, g_inst, NULL);
    if (!g_hwnd) return 1;

    g_hook = SetWindowsHookExW(WH_MOUSE_LL, HookProc, g_inst, 0);
    if (!g_hook) {
        MessageBoxW(g_hwnd, L"Не удалось установить хук мыши.", L"ANTI//DOUBLECLICK", MB_ICONERROR);
        DestroyWindow(g_hwnd);
        return 1;
    }

    if (!HasArg(L"/tray")) ShowMain();
    else g_hintShown = 1;

    while (GetMessageW(&msg, NULL, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return 0;
}

void WinMainCRTStartup(void) { ExitProcess((UINT)Main()); }
