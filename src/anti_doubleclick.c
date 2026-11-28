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
typedef struct { DWORD cb; LPWSTR lpReserved, lpDesktop, lpTitle; DWORD dwX, dwY, dwXSize, dwYSize, dwXCountChars,
                 dwYCountChars, dwFillAttribute, dwFlags; WORD wShowWindow, cbReserved2; BYTE *lpReserved2;
                 HANDLE hStdInput, hStdOutput, hStdError; } STARTUPINFOW;
typedef struct { HANDLE hProcess, hThread; DWORD dwProcessId, dwThreadId; } PROCESS_INFORMATION;
typedef DWORD (*THREADPROC)(void*);
void *HeapAlloc(HANDLE, DWORD, size_t); void *HeapReAlloc(HANDLE, DWORD, void*, size_t); BOOL HeapFree(HANDLE, DWORD, void*);
HANDLE GetProcessHeap(void); HANDLE CreateThread(void*, size_t, THREADPROC, void*, DWORD, DWORD*);
HANDLE CreateFileW(LPCWSTR, DWORD, DWORD, void*, DWORD, DWORD, HANDLE); BOOL WriteFile(HANDLE, const void*, DWORD, DWORD*, void*);
BOOL CloseHandle(HANDLE); BOOL DeleteFileW(LPCWSTR); BOOL MoveFileExW(LPCWSTR, LPCWSTR, DWORD); void Sleep(DWORD);
DWORD GetFileAttributesW(LPCWSTR); HANDLE OpenProcess(DWORD, BOOL, DWORD); HANDLE GetCurrentProcess(void); DWORD GetTickCount(void);
BOOL CreateProcessW(LPCWSTR, LPWSTR, void*, void*, BOOL, DWORD, void*, LPCWSTR, STARTUPINFOW*, PROCESS_INFORMATION*);
/* winhttp */
typedef void *HINTERNET;
typedef struct { DWORD dwStructSize; LPWSTR lpszScheme; DWORD dwSchemeLength; int nScheme; LPWSTR lpszHostName;
                 DWORD dwHostNameLength; WORD nPort; LPWSTR lpszUserName; DWORD dwUserNameLength; LPWSTR lpszPassword;
                 DWORD dwPasswordLength; LPWSTR lpszUrlPath; DWORD dwUrlPathLength; LPWSTR lpszExtraInfo; DWORD dwExtraInfoLength; } URL_COMPONENTS;
HINTERNET WinHttpOpen(LPCWSTR, DWORD, LPCWSTR, LPCWSTR, DWORD); HINTERNET WinHttpConnect(HINTERNET, LPCWSTR, WORD, DWORD);
HINTERNET WinHttpOpenRequest(HINTERNET, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR*, DWORD);
BOOL WinHttpAddRequestHeaders(HINTERNET, LPCWSTR, DWORD, DWORD);
BOOL WinHttpSendRequest(HINTERNET, LPCWSTR, DWORD, void*, DWORD, DWORD, ULONG_PTR); BOOL WinHttpReceiveResponse(HINTERNET, void*);
BOOL WinHttpQueryHeaders(HINTERNET, DWORD, LPCWSTR, void*, DWORD*, DWORD*); BOOL WinHttpReadData(HINTERNET, void*, DWORD, DWORD*);
BOOL WinHttpCloseHandle(HINTERNET); BOOL WinHttpCrackUrl(LPCWSTR, DWORD, DWORD, URL_COMPONENTS*);
BOOL WinHttpSetTimeouts(HINTERNET, int, int, int, int);
/* bcrypt */
LONG BCryptOpenAlgorithmProvider(void**, LPCWSTR, LPCWSTR, DWORD); LONG BCryptCreateHash(void*, void**, BYTE*, DWORD, BYTE*, DWORD, DWORD);
LONG BCryptHashData(void*, BYTE*, DWORD, DWORD); LONG BCryptFinishHash(void*, BYTE*, DWORD, DWORD);
LONG BCryptDestroyHash(void*); LONG BCryptCloseAlgorithmProvider(void*, DWORD);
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
BOOL IsWindowVisible(HWND); BOOL IsIconic(HWND); short GetAsyncKeyState(int); HWND GetForegroundWindow(void);
DWORD GetWindowThreadProcessId(HWND, DWORD*); HCURSOR SetCursor(HCURSOR); int MessageBoxW(HWND, LPCWSTR, LPCWSTR, UINT);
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
BOOL OpenProcessToken(HANDLE, DWORD, HANDLE*); BOOL GetTokenInformation(HANDLE, int, void*, DWORD, DWORD*);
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
#define WM_KEYDOWN 0x0100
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
#define WM_APP_UPD (WM_APP + 5)
#define WM_APP_CAL (WM_APP + 6)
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
#define MB_YESNO 4
#define MB_ICONQUESTION 0x20
#define IDYES 6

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
#define APP_VER_MAJ 1
#define APP_VER_MIN 4
#define APP_VER_PAT 0
#define APP_VER_STR L"1.4"
#define UPD_API   L"https://api.github.com/repos/SevereClaw/AntiDoubleClick/releases/latest"
#define UPD_ASSET "/AntiDoubleClick.exe"
#define CLASSNAME L"AntiDoubleClick.Window"
#define REG_APP   L"Software\\AntiDoubleClick"
#define REG_RUN   L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
#define TIMER_ANIM 1
#define TIMER_TRAY 2
#define TIMER_UPD 3
#define TIMER_WD 4
#define WM_APP_STUCK (WM_APP + 7)
#define UPD_PERIOD (6u * 60 * 60 * 1000)   /* проверка раз в 6 часов */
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
static int g_thrB[5] = { 80, 80, 80, 80, 80 };   /* окно дребезга на каждую кнопку */
static int g_sel = 0;                             /* кнопка, которую настраивает ползунок */
static int g_autoupd = 1;
static volatile LONG g_updBusy;
static HANDLE g_mutex;

/* автонастройка */
enum { CAL_OFF, CAL_SINGLE, CAL_DOUBLE, CAL_DONE };
#define CAL_SINGLES 20
#define CAL_DOUBLES 6
static volatile int g_cal; static volatile int g_calBtn;
static int g_calCount, g_calBounces, g_calBounceMax, g_calBl, g_calHumanMin, g_calFlash, g_calResult, g_calWarn;
static int g_calGaps[CAL_DOUBLES + 8], g_calNGaps, g_calHasUp; static DWORD g_calLastUp;
static DWORD g_mask = 7;                    /* L R M */
static DWORD g_total = 0;
static int g_lastMs = -1;
static int g_autostart = 0;
static int g_pending[5]; static DWORD g_upTime[5], g_realUp[5]; static int g_hasUp[5];
/* резервный режим (активно админ-окно): отпускание не держим, выкидываем следующее лишнее нажатие */
static int g_winB[5], g_swallowUp[5]; static DWORD g_winT[5];
/* сторож залипания */
static volatile int g_rawDown[5]; static volatile LONG g_rawSeq[5];
static int g_wdPrevSys[5], g_wdSeq[5], g_wdStuck[5], g_wdFixes[5], g_wdIgnore[5];
static int g_selfElevated, g_fgCacheElev; static HWND g_fgCacheHwnd; static DWORD g_fgCacheTick;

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
static const BR R_SLIDER = {20, 426, 440, 454};
static const BR R_AUTO = {20, 479, 152, 503}, R_AUPD = {160, 479, 330, 503}, R_CHECK = {340, 478, 440, 504};
static BR BtnRect(int i) { BR r = {20 + i * 86, 344, 20 + i * 86 + 76, 392}; return r; }
static BR ChkRect(int i) { BR b = BtnRect(i), r = {b.r - 28, b.t + 22, b.r, b.b}; return r; }

static const BR R_AUTOCAL = {300, 316, 440, 340};
static const BR R_CALZONE = {36, 226, 424, 376}, R_CAL_CANCEL = {36, 446, 156, 488}, R_CAL_APPLY = {264, 446, 424, 488};

enum { H_NONE, H_MIN, H_CLOSE, H_TOGGLE, H_SLIDER, H_AUTO, H_AUPD, H_CHECK, H_BTN0 = 10, H_CHK0 = 20,
       H_AUTOCAL = 30, H_CAL_CANCEL, H_CAL_APPLY };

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
        int i, def = (int)RegGetDw(k, L"Threshold", 80);       /* значение из v1.0/v1.1 */
        WCHAR nm[8];
        for (i = 0; i < 5; i++) { wsprintfW(nm, L"Thr%d", i); g_thrB[i] = (int)RegGetDw(k, nm, (DWORD)def); }
        g_autoupd = RegGetDw(k, L"AutoUpdate", 1) ? 1 : 0;
        g_mask = RegGetDw(k, L"Buttons", 7) & 0x1F;
        g_enabled = RegGetDw(k, L"Enabled", 1) ? 1 : 0;
        g_total = RegGetDw(k, L"Total", 0);
        RegCloseKey(k);
    }
    {
        int i;
        for (i = 0; i < 5; i++) {
            if (g_thrB[i] < THR_MIN) g_thrB[i] = THR_MIN;
            if (g_thrB[i] > THR_MAX) g_thrB[i] = THR_MAX;
            g_thrB[i] -= (g_thrB[i] - THR_MIN) % 5;
        }
    }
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
        int i; WCHAR nm[8];
        for (i = 0; i < 5; i++) { wsprintfW(nm, L"Thr%d", i); v = (DWORD)g_thrB[i]; RegSetValueExW(k, nm, 0, REG_DWORD, (BYTE*)&v, 4); }
        v = g_autoupd;    RegSetValueExW(k, L"AutoUpdate", 0, REG_DWORD, (BYTE*)&v, 4);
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
static void FlushAll(void) { int b; for (b = 0; b < 5; b++) { Flush(b); g_winB[b] = 0; g_swallowUp[b] = 0; } }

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

/* Windows (UIPI) молча блокирует наши программные события для окон с правами выше наших.
 * Значит, при таком активном окне придерживать отпускание нельзя: вернуть его не получится. */
static int TokenElevated(HANDLE proc) {
    HANDLE tok; DWORD elev = 0, len = 0; int r = -1;
    if (OpenProcessToken(proc, 8 /*TOKEN_QUERY*/, &tok)) {
        if (GetTokenInformation(tok, 20 /*TokenElevation*/, &elev, sizeof elev, &len)) r = elev ? 1 : 0;
        CloseHandle(tok);
    }
    return r;
}
static int ForegroundBlocksInput(void) {
    HWND fg; DWORD pid = 0; HANDLE p; int e;
    if (g_selfElevated) return 0;
    fg = GetForegroundWindow();
    if (!fg) return 0;
    if (fg == g_fgCacheHwnd && GetTickCount() - g_fgCacheTick < 1000) return g_fgCacheElev;
    GetWindowThreadProcessId(fg, &pid);
    p = OpenProcess(0x1000 /*QUERY_LIMITED_INFORMATION*/, FALSE, pid);
    if (!p) e = 1;                               /* не можем даже посмотреть — считаем защищённым */
    else { e = TokenElevated(p); if (e < 0) e = 1; CloseHandle(p); }
    g_fgCacheHwnd = fg; g_fgCacheTick = GetTickCount(); g_fgCacheElev = e;
    return e;
}

static LRESULT HookProc(int code, WPARAM wp, LPARAM lp) {
    if (code == HC_ACTION) {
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
            if (b >= 0) {                                  /* реальное состояние кнопки — для сторожа */
                g_rawDown[b] = down;
                if (down) g_rawSeq[b]++;
            }
            if (b >= 0 && g_cal && b == g_calBtn) {         /* автонастройка: сырые события, без фильтра */
                if (g_cal != CAL_DONE) PostMessageW(g_hwnd, WM_APP_CAL, (WPARAM)down, (LPARAM)m->time);
                return CallNextHookEx(g_hook, code, wp, lp);
            }
            if (b >= 0 && g_enabled && ((g_mask >> b) & 1)) {
                if (down) {
                    int gap = (int)(m->time - g_realUp[b]);
                    if (g_pending[b]) {                         /* дребезг: склеиваем */
                        g_pending[b] = 0;
                        KillTimer(g_hwnd, TIMER_UP0 + b);
                        PostMessageW(g_hwnd, WM_APP_BOUNCE, (WPARAM)(b | (soft << 8)), (LPARAM)gap);
                        return 1;
                    }
                    if (g_winB[b] && (DWORD)(m->time - g_winT[b]) <= (DWORD)g_thrB[b]) {
                        g_winB[b] = 0; g_swallowUp[b] = 1;     /* резервный режим: выкидываем лишнее нажатие */
                        PostMessageW(g_hwnd, WM_APP_BOUNCE, (WPARAM)(b | (soft << 8)), (LPARAM)gap);
                        return 1;
                    }
                    g_winB[b] = 0;
                    if (g_hasUp[b] && gap >= 0 && gap < 400)   /* быстрый повтор, но уже за окном */
                        PostMessageW(g_hwnd, WM_APP_MISS, (WPARAM)(b | (soft << 8)), (LPARAM)gap);
                } else {
                    if (g_swallowUp[b]) {                       /* отпускание выкинутого нажатия */
                        g_swallowUp[b] = 0;
                        g_winB[b] = 1; g_winT[b] = m->time;     /* дребезг может повториться */
                        return 1;
                    }
                    if (g_pending[b]) { KillTimer(g_hwnd, TIMER_UP0 + b); SendUp(b); }
                    g_realUp[b] = m->time; g_hasUp[b] = 1;
                    if (ForegroundBlocksInput()) {              /* админ-окно: отпускание пропускаем сразу */
                        g_winB[b] = 1; g_winT[b] = m->time;
                        return CallNextHookEx(g_hook, code, wp, lp);
                    }
                    g_pending[b] = 1; g_upTime[b] = m->time;
                    SetTimer(g_hwnd, TIMER_UP0 + b, (UINT)g_thrB[b], NULL);
                    return 1;                                   /* придерживаем отпускание */
                }
            }
        }
    }
    return CallNextHookEx(g_hook, code, wp, lp);
}

/* ============================ сторож залипания ============================ */
/* Раз в 250 мс сверяем: мышь по факту отпущена (хук видел отпускание), а Windows считает кнопку
 * зажатой дольше полсекунды — значит, отпускание потерялось. Отправляем его сами.
 * Если Windows нажала кнопку, а хук этого не видел, — хук сняли: ставим заново. */
static void Rehook(void) {
    if (g_hook) UnhookWindowsHookEx(g_hook);
    g_hook = SetWindowsHookExW(WH_MOUSE_LL, HookProc, g_inst, 0);
}
static void Watchdog(void) {
    static const int vk[5] = { 1, 2, 4, 5, 6 };
    int b, rehook = 0;
    if (GetSystemMetrics(23 /*SM_SWAPBUTTON*/)) return;   /* у левшей другая раскладка кнопок — не трогаем */
    for (b = 0; b < 5; b++) {
        int sys = (GetAsyncKeyState(vk[b]) & 0x8000) ? 1 : 0;
        int seq = (int)g_rawSeq[b];
        if (sys && !g_wdPrevSys[b] && seq == g_wdSeq[b]) { rehook = 1; g_wdIgnore[b] = 1; }  /* нажатие мимо хука */
        if (!sys) g_wdIgnore[b] = 0;
        if (sys && !g_rawDown[b] && !g_pending[b] && !g_swallowUp[b] && !g_wdIgnore[b]) {
            if (++g_wdStuck[b] >= 2 && g_wdFixes[b] < 3) {
                g_wdFixes[b]++; g_wdStuck[b] = 0;
                SendUp(b);
                PostMessageW(g_hwnd, WM_APP_STUCK, (WPARAM)b, 0);
            }
        } else {
            g_wdStuck[b] = 0;
            if (!sys) g_wdFixes[b] = 0;
        }
        g_wdPrevSys[b] = sys; g_wdSeq[b] = seq;
    }
    if (rehook) { Rehook(); AddLog(L"ХУК МЫШИ ПЕРЕУСТАНОВЛЕН"); if (IsWindowVisible(g_hwnd)) InvalidateRect(g_hwnd, NULL, FALSE); }
}

/* ============================ автообновление ============================ */
/* Источник: GitHub Releases, последний релиз, файл AntiDoubleClick.exe.
 * Сеть и проверки идут в отдельном потоке; замена exe и перезапуск — в основном. */
enum { UPD_STARTUP, UPD_AUTO, UPD_MANUAL, UPD_DOWNLOAD };
enum { UR_UPTODATE = 1, UR_FOUND, UR_READY, UR_ERR_NET, UR_ERR_NOREL, UR_ERR_ASSET, UR_ERR_VERIFY, UR_ERR_WRITE, UR_SKIP };

typedef struct { BYTE *p; DWORD n; } BUF;
static char g_updUrl[600], g_updHash[72];
static DWORD g_updSize;
static WCHAR g_updTag[40];
static DWORD g_httpStatus;

static void BufFree(BUF *b) { if (b->p) HeapFree(GetProcessHeap(), 0, b->p); b->p = NULL; b->n = 0; }

static int HttpGet(LPCWSTR url, LPCWSTR accept, BUF *out, DWORD maxBytes) {
    URL_COMPONENTS uc; WCHAR host[256], hdr[160]; HINTERNET s = NULL, c = NULL, r = NULL;
    DWORD status = 0, sz = sizeof status, cap = 0; int ok = 0; HANDLE heap = GetProcessHeap();
    out->p = NULL; out->n = 0; g_httpStatus = 0;
    memset(&uc, 0, sizeof uc); uc.dwStructSize = sizeof uc;
    uc.dwSchemeLength = uc.dwHostNameLength = uc.dwUrlPathLength = uc.dwExtraInfoLength = (DWORD)-1;
    if (!WinHttpCrackUrl(url, 0, 0, &uc) || uc.dwHostNameLength == 0 || uc.dwHostNameLength >= 256) return 0;
    memcpy(host, uc.lpszHostName, uc.dwHostNameLength * 2); host[uc.dwHostNameLength] = 0;
    s = WinHttpOpen(L"AntiDoubleClick/" APP_VER_STR, 4 /*AUTOMATIC_PROXY*/, NULL, NULL, 0);
    if (!s) s = WinHttpOpen(L"AntiDoubleClick/" APP_VER_STR, 0 /*DEFAULT_PROXY*/, NULL, NULL, 0);
    if (!s) goto done;
    WinHttpSetTimeouts(s, 10000, 10000, 15000, 30000);
    c = WinHttpConnect(s, host, uc.nPort, 0);
    if (!c) goto done;
    r = WinHttpOpenRequest(c, L"GET", uc.lpszUrlPath, NULL, NULL, NULL, uc.nScheme == 2 ? 0x00800000 /*SECURE*/ : 0);
    if (!r) goto done;
    wsprintfW(hdr, L"Accept: %s", accept);
    WinHttpAddRequestHeaders(r, hdr, (DWORD)-1, 0x20000000 /*ADD*/);
    if (!WinHttpSendRequest(r, NULL, 0, NULL, 0, 0, 0) || !WinHttpReceiveResponse(r, NULL)) goto done;
    WinHttpQueryHeaders(r, 19 /*STATUS_CODE*/ | 0x20000000 /*FLAG_NUMBER*/, NULL, &status, &sz, NULL);
    g_httpStatus = status;
    if (status != 200) goto done;
    for (;;) {
        DWORD got = 0;
        if (out->n + 65537 > cap) {
            void *np;
            cap = cap ? cap * 2 : 131072;
            if (cap > maxBytes + 131072) goto done;
            np = out->p ? HeapReAlloc(heap, 0, out->p, cap) : HeapAlloc(heap, 0, cap);
            if (!np) goto done;
            out->p = np;
        }
        if (!WinHttpReadData(r, out->p + out->n, 65536, &got)) goto done;
        if (!got) break;
        out->n += got;
        if (out->n > maxBytes) goto done;
    }
    out->p[out->n] = 0;                       /* для разбора JSON как строки */
    ok = 1;
done:
    if (r) WinHttpCloseHandle(r);
    if (c) WinHttpCloseHandle(c);
    if (s) WinHttpCloseHandle(s);
    if (!ok) BufFree(out);
    return ok;
}

/* --- мини-разбор JSON ответа GitHub --- */
static const char *FindIn(const char *h, const char *end, const char *n) {
    for (; *h && (!end || h < end); h++) { int i = 0; while (n[i] && h[i] == n[i]) i++; if (!n[i]) return h; }
    return NULL;
}
static const char *RFind(const char *start, const char *h, const char *n) {
    for (; h >= start; h--) { int i = 0; while (n[i] && h[i] == n[i]) i++; if (!n[i]) return h; }
    return NULL;
}
static const char *ValAfter(const char *key) {     /* указатель на значение после "key": */
    while (*key && *key != ':') key++;
    if (*key) key++;
    while (*key == ' ' || *key == '\t' || *key == '\r' || *key == '\n') key++;
    return key;
}
static int ParseVer(const char *s, int v[3]) {
    int i;
    if (*s == 'v' || *s == 'V') s++;
    for (i = 0; i < 3; i++) {
        if (*s < '0' || *s > '9') { if (i == 0) return 0; v[i] = 0; continue; }
        v[i] = 0; while (*s >= '0' && *s <= '9') v[i] = v[i] * 10 + (*s++ - '0');
        if (*s == '.') s++;
    }
    return 1;
}

static int DoCheck(void) {
    BUF b; const char *j, *t, *q, *as, *ae, *k;
    int v[3], newer, i;
    char tag[40];
    if (!HttpGet(UPD_API, L"application/vnd.github+json", &b, 4u << 20))
        return g_httpStatus == 404 ? UR_ERR_NOREL : UR_ERR_NET;
    j = (const char*)b.p;
    t = FindIn(j, NULL, "\"tag_name\"");
    if (!t) { BufFree(&b); return UR_ERR_NOREL; }
    t = ValAfter(t);
    if (*t == '"') t++;
    for (i = 0; t[i] && t[i] != '"' && i < 39; i++) { tag[i] = t[i]; g_updTag[i] = (WCHAR)(BYTE)t[i]; }
    tag[i] = 0; g_updTag[i] = 0;
    if (!ParseVer(tag, v)) { BufFree(&b); return UR_ERR_NOREL; }
    newer = v[0] != APP_VER_MAJ ? v[0] > APP_VER_MAJ : v[1] != APP_VER_MIN ? v[1] > APP_VER_MIN : v[2] > APP_VER_PAT;
    if (!newer) { BufFree(&b); return UR_UPTODATE; }

    /* ищем ассет .../AntiDoubleClick.exe */
    g_updUrl[0] = 0; g_updHash[0] = 0; g_updSize = 0;
    for (q = j; (q = FindIn(q, NULL, "\"browser_download_url\"")) != NULL; ) {
        const char *u = ValAfter(q), *e;
        int n, an = (int)sizeof(UPD_ASSET) - 1, ok;
        if (*u == '"') u++;
        for (e = u; *e && *e != '"'; e++) {}
        n = (int)(e - u);
        ok = n > an && n < (int)sizeof g_updUrl;
        for (i = 0; ok && i < an; i++) if (u[n - an + i] != UPD_ASSET[i]) ok = 0;
        if (ok) {
            for (i = 0; i < n; i++) g_updUrl[i] = u[i];
            g_updUrl[n] = 0;
            /* границы объекта ассета: от его "url" (.../releases/assets/ID) до следующего ассета */
            as = RFind(j, q, "/releases/assets/");
            if (!as) as = j;
            ae = FindIn(e, NULL, "/releases/assets/");
            k = FindIn(as, ae, "\"size\"");
            if (k) { const char *d = ValAfter(k); while (*d >= '0' && *d <= '9') g_updSize = g_updSize * 10 + (DWORD)(*d++ - '0'); }
            k = FindIn(as, ae, "\"digest\"");
            if (k) {
                const char *d = ValAfter(k);
                if (d[0] == '"' && FindIn(d + 1, d + 8, "sha256:") == d + 1) {
                    d += 8;
                    for (i = 0; i < 64 && d[i] && d[i] != '"'; i++) g_updHash[i] = (char)(d[i] | 0x20);
                    g_updHash[i] = 0;
                    if (i != 64) g_updHash[0] = 0;
                }
            }
            break;
        }
        q = e;
    }
    BufFree(&b);
    return g_updUrl[0] ? UR_FOUND : UR_ERR_ASSET;
}

static int Sha256Hex(const BYTE *p, DWORD n, char out[65]) {
    void *alg = NULL, *h = NULL; BYTE d[32]; int i, ok = 0;
    static const char hx[] = "0123456789abcdef";
    if (BCryptOpenAlgorithmProvider(&alg, L"SHA256", NULL, 0) != 0) return 0;
    if (BCryptCreateHash(alg, &h, NULL, 0, NULL, 0, 0) == 0 &&
        BCryptHashData(h, (BYTE*)p, n, 0) == 0 && BCryptFinishHash(h, d, 32, 0) == 0) {
        for (i = 0; i < 32; i++) { out[i * 2] = hx[d[i] >> 4]; out[i * 2 + 1] = hx[d[i] & 15]; }
        out[64] = 0; ok = 1;
    }
    if (h) BCryptDestroyHash(h);
    BCryptCloseAlgorithmProvider(alg, 0);
    return ok;
}

static int DoDownload(void) {
    WCHAR url[600], self[520], nw[540]; BUF b; int i; HANDLE f; DWORD wr = 0;
    for (i = 0; g_updUrl[i] && i < 599; i++) url[i] = (WCHAR)(BYTE)g_updUrl[i];
    url[i] = 0;
    if (!HttpGet(url, L"application/octet-stream", &b, 64u << 20)) return UR_ERR_NET;
    /* проверки: заголовок PE, размер, SHA-256 (если GitHub его дал) */
    if (b.n < 1024 || b.p[0] != 'M' || b.p[1] != 'Z' || (g_updSize && b.n != g_updSize)) { BufFree(&b); return UR_ERR_VERIFY; }
    if (g_updHash[0]) {
        char hx[65], k;
        if (!Sha256Hex(b.p, b.n, hx)) { BufFree(&b); return UR_ERR_VERIFY; }
        for (i = 0; i < 64; i++) { k = g_updHash[i]; if (hx[i] != k) { BufFree(&b); return UR_ERR_VERIFY; } }
    }
    GetModuleFileNameW(NULL, self, 520);
    wsprintfW(nw, L"%s.new", self);
    f = CreateFileW(nw, 0x40000000 /*GENERIC_WRITE*/, 0, NULL, 2 /*CREATE_ALWAYS*/, 0x80, NULL);
    if (f == (HANDLE)(LONG_PTR)-1) { BufFree(&b); return UR_ERR_WRITE; }
    i = WriteFile(f, b.p, b.n, &wr, NULL) && wr == b.n;
    CloseHandle(f);
    BufFree(&b);
    if (!i) { DeleteFileW(nw); return UR_ERR_WRITE; }
    return UR_READY;
}

static DWORD UpdThread(void *arg) {
    int mode = (int)(LONG_PTR)arg, code;
    if (mode == UPD_STARTUP) {
        WCHAR self[520], old[540]; int i;
        GetModuleFileNameW(NULL, self, 520);
        wsprintfW(old, L"%s.old", self);
        for (i = 0; i < 30 && GetFileAttributesW(old) != (DWORD)-1; i++) { if (DeleteFileW(old)) break; Sleep(300); }
        if (!g_autoupd) { g_updBusy = 0; return 0; }
        Sleep(15000);
        if (!g_autoupd) { g_updBusy = 0; return 0; }
    }
    if (mode == UPD_DOWNLOAD) code = DoDownload();
    else {
        code = DoCheck();
        if (code == UR_FOUND && mode != UPD_MANUAL) code = DoDownload();
    }
    g_updBusy = 0;
    PostMessageW(g_hwnd, WM_APP_UPD, (WPARAM)code, (LPARAM)mode);
    return 0;
}

static void StartUpdate(int mode) {
    HANDLE t;
    if (g_updBusy) return;
    g_updBusy = 1;
    if (mode == UPD_MANUAL) AddLog(L"ПРОВЕРКА ОБНОВЛЕНИЙ...");
    else if (mode == UPD_DOWNLOAD) AddLog(L"ЗАГРУЗКА ОБНОВЛЕНИЯ...");
    t = CreateThread(NULL, 0, UpdThread, (void*)(LONG_PTR)mode, 0, NULL);
    if (t) CloseHandle(t); else g_updBusy = 0;
    if (g_hwnd) InvalidateRect(g_hwnd, NULL, FALSE);
}

static void ApplyUpdate(void) {
    WCHAR self[520], nw[540], old[540], cmd[600];
    STARTUPINFOW si; PROCESS_INFORMATION pi;
    GetModuleFileNameW(NULL, self, 520);
    wsprintfW(nw, L"%s.new", self); wsprintfW(old, L"%s.old", self);
    DeleteFileW(old);
    if (!MoveFileExW(self, old, 1 /*REPLACE_EXISTING*/)) { DeleteFileW(nw); AddLog(L"ОБНОВЛЕНИЕ: НЕТ ПРАВ НА ЗАПИСЬ В ПАПКУ"); return; }
    if (!MoveFileExW(nw, self, 1)) { MoveFileExW(old, self, 1); AddLog(L"ОБНОВЛЕНИЕ: НЕ УДАЛОСЬ ЗАМЕНИТЬ EXE"); return; }

    /* освобождаем всё, что держит старый процесс, и запускаем новый */
    FlushAll();
    if (g_hook) { UnhookWindowsHookEx(g_hook); g_hook = NULL; }
    Tray(NIM_DELETE);
    SaveSettings();
    if (g_mutex) { CloseHandle(g_mutex); g_mutex = NULL; }
    wsprintfW(cmd, L"\"%s\" /updated%s", self, IsWindowVisible(g_hwnd) ? L"" : L" /tray");
    memset(&si, 0, sizeof si); si.cb = sizeof si;
    if (CreateProcessW(self, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
        CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
        ExitProcess(0);
    }
    /* не удалось запустить новую версию — продолжаем работать в этой */
    g_mutex = CreateMutexW(NULL, FALSE, L"AntiDoubleClick.SingleInstance");
    g_hook = SetWindowsHookExW(WH_MOUSE_LL, HookProc, g_inst, 0);
    Tray(NIM_ADD);
    AddLog(L"ОБНОВЛЕНИЕ УСТАНОВЛЕНО // ПЕРЕЗАПУСТИ ВРУЧНУЮ");
}

static void OnUpdateResult(int code, int mode) {
    WCHAR m[96];
    int loud = mode == UPD_MANUAL || mode == UPD_DOWNLOAD;
    switch (code) {
    case UR_UPTODATE: if (loud) AddLog(L"ВЕРСИЯ АКТУАЛЬНА: v" APP_VER_STR); break;
    case UR_FOUND:
        wsprintfW(m, L"НАЙДЕНА ВЕРСИЯ %s", g_updTag); AddLog(m);
        wsprintfW(m, L"Доступна версия %s (у тебя v" APP_VER_STR L").\nОбновить сейчас?", g_updTag);
        InvalidateRect(g_hwnd, NULL, FALSE);
        if (MessageBoxW(IsWindowVisible(g_hwnd) ? g_hwnd : NULL, m, L"ANTI//DOUBLECLICK", MB_YESNO | MB_ICONQUESTION) == IDYES)
            StartUpdate(UPD_DOWNLOAD);
        break;
    case UR_READY:
        wsprintfW(m, L"ЗАГРУЖЕНА %s // ПЕРЕЗАПУСК", g_updTag); AddLog(m);
        InvalidateRect(g_hwnd, NULL, FALSE);
        ApplyUpdate();
        break;
    case UR_ERR_NOREL:  if (loud) AddLog(L"ОБНОВЛЕНИЕ: РЕЛИЗОВ НА GITHUB НЕТ"); break;
    case UR_ERR_NET:    if (loud) AddLog(L"ОБНОВЛЕНИЕ: НЕТ СВЯЗИ С GITHUB"); break;
    case UR_ERR_ASSET:  AddLog(L"ОБНОВЛЕНИЕ: В РЕЛИЗЕ НЕТ AntiDoubleClick.exe"); break;
    case UR_ERR_VERIFY: AddLog(L"ОБНОВЛЕНИЕ: ФАЙЛ НЕ ПРОШЁЛ ПРОВЕРКУ"); break;
    case UR_ERR_WRITE:  AddLog(L"ОБНОВЛЕНИЕ: НЕТ ПРАВ НА ЗАПИСЬ В ПАПКУ"); break;
    }
    InvalidateRect(g_hwnd, NULL, FALSE);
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

/* ============================ автонастройка ============================ */
static void StartCal(void) {
    WCHAR m[64];
    Flush(g_sel);
    g_calBtn = g_sel;
    g_calCount = g_calBounces = g_calBounceMax = g_calNGaps = g_calHasUp = g_calWarn = 0;
    g_calHumanMin = 0; g_calResult = 0; g_calBl = 20;
    g_cal = CAL_SINGLE;
    wsprintfW(m, L"АВТОНАСТРОЙКА [%s]: ЗАМЕР...", BTN_LOG[g_calBtn]); AddLog(m);
}
static void StopCal(int apply) {
    WCHAR m[64]; int b = g_calBtn;
    if (apply && g_cal == CAL_DONE) {
        g_thrB[b] = g_calResult; g_mask |= 1u << b; g_sel = b;
        SaveSettings();
        wsprintfW(m, L"АВТОНАСТРОЙКА [%s]: ОКНО %d MS", BTN_LOG[b], g_calResult);
    } else wsprintfW(m, L"АВТОНАСТРОЙКА [%s] ОТМЕНЕНА", BTN_LOG[b]);
    g_cal = CAL_OFF;
    AddLog(m);
}
static int Round5Up(int v) { return (v + 4) / 5 * 5; }
static void CalFinish(void) {
    int i, j, lo, hi, thr, med;
    /* медиана пауз двойного клика; паузы меньше половины медианы — выбросы (дребезг, не попавший в границу) */
    for (i = 1; i < g_calNGaps; i++) for (j = i; j > 0 && g_calGaps[j - 1] > g_calGaps[j]; j--) {
        int t = g_calGaps[j]; g_calGaps[j] = g_calGaps[j - 1]; g_calGaps[j - 1] = t;
    }
    med = g_calGaps[g_calNGaps / 2];
    g_calHumanMin = med;
    for (i = 0; i < g_calNGaps; i++) if (g_calGaps[i] * 2 >= med) { g_calHumanMin = g_calGaps[i]; break; }
    for (i = 0; i < g_calNGaps; i++)
        if (g_calGaps[i] * 2 < med) { g_calBounces++; if (g_calGaps[i] > g_calBounceMax) g_calBounceMax = g_calGaps[i]; }

    lo = g_calBounces ? g_calBounceMax + 10 : 30;      /* запас над самым длинным дребезгом */
    if (lo < 30) lo = 30;
    hi = g_calHumanMin - 15;                           /* запас под самым быстрым двойным кликом */
    thr = Round5Up(lo);
    if (thr > hi) { thr = Round5Up((lo + hi) / 2); g_calWarn = 1; }
    if (g_calBounceMax + 10 > THR_MAX) g_calWarn = 2;
    if (thr < THR_MIN) thr = THR_MIN;
    if (thr > THR_MAX) thr = THR_MAX;
    g_calResult = thr;
    g_cal = CAL_DONE;
}
static void CalEvent(int down, DWORD t) {
    int gap;
    if (g_cal != CAL_SINGLE && g_cal != CAL_DOUBLE) return;
    if (!down) { g_calLastUp = t; g_calHasUp = 1; return; }
    gap = g_calHasUp ? (int)(t - g_calLastUp) : 100000;
    if (g_cal == CAL_SINGLE) {
        if (gap <= 150) { g_calBounces++; if (gap > g_calBounceMax) g_calBounceMax = gap; }
        else if (++g_calCount, g_calFlash = 3, g_calCount >= CAL_SINGLES) {
            g_cal = CAL_DOUBLE; g_calCount = 0; g_calHasUp = 0;
            g_calBl = g_calBounceMax ? g_calBounceMax : 20;   /* всё, что не длиннее, — дребезг */
        }
    } else {
        if (gap <= g_calBl) { g_calBounces++; if (gap > g_calBounceMax) g_calBounceMax = gap; }
        else if (gap < 500) {
            g_calFlash = 3;
            if (g_calNGaps < CAL_DOUBLES + 8) g_calGaps[g_calNGaps++] = gap;
            if (!g_calHumanMin || gap < g_calHumanMin) g_calHumanMin = gap;
            if (++g_calCount >= CAL_DOUBLES) CalFinish();
        } else g_calFlash = 2;                         /* первый клик пары */
    }
    InvalidateRect(g_hwnd, NULL, FALSE);
}

static void PaintCal(HDC dc) {
    WCHAR buf[96]; int i, total, done;
    int step = g_cal == CAL_SINGLE ? 1 : 2;
    Box(dc, 20, 140, 420, 364, 14, 1, RGB(11, 11, 16), 2, C_YEL);
    Fill(dc, 34, 146, 120, 3, C_CYAN);
    wsprintfW(buf, L"// АВТОНАСТРОЙКА :: %s", BTN_LOG[g_calBtn]);
    Txt(dc, fMid, C_YEL, 36, 150, 300, 30, buf, DT_LEFT);
    if (g_cal != CAL_DONE) { wsprintfW(buf, L"ШАГ %d/2", step); Txt(dc, fMono, C_CYAN, 320, 150, 104, 30, buf, DT_RIGHT); }
    else Txt(dc, fMono, C_CYAN, 300, 150, 124, 30, L"ГОТОВО", DT_RIGHT);

    if (g_cal == CAL_SINGLE) {
        Txt(dc, fMono, C_CYAN, 36, 182, 390, 18, L"КЛИКАЙ ОДИНОЧНЫМИ КЛИКАМИ, СПОКОЙНО.", DT_LEFT);
        Txt(dc, fMono, C_CYAN, 36, 200, 390, 18, L"НУЖНО 20 КЛИКОВ. ТАК НАЙДЁМ ДРЕБЕЗГ.", DT_LEFT);
    } else if (g_cal == CAL_DOUBLE) {
        Txt(dc, fMono, C_CYAN, 36, 182, 390, 18, L"ТЕПЕРЬ БЫСТРЫЕ ДВОЙНЫЕ КЛИКИ, КАК ОБЫЧНО.", DT_LEFT);
        Txt(dc, fMono, C_CYAN, 36, 200, 390, 18, L"НУЖНО 6 ДВОЙНЫХ. ТАК УЗНАЕМ ТВОЙ ТЕМП.", DT_LEFT);
    } else {
        Txt(dc, fMono, C_CYAN, 36, 182, 390, 18, L"ЗАМЕР ОКОНЧЕН. ПРОВЕРЬ И ПРИМЕНИ.", DT_LEFT);
    }

    if (g_cal != CAL_DONE) {
        COLORREF zf = g_calFlash ? RGB(0, 70, 80) : RGB(14, 18, 24);
        Box(dc, R_CALZONE.l, R_CALZONE.t, 388, 150, 12, 1, zf, 1, g_calFlash ? C_CYAN : RGB(0, 120, 130));
        for (i = 0; i < 4; i++) {                          /* уголки прицела */
            int cx = i & 1 ? R_CALZONE.r - 30 : R_CALZONE.l + 14, cy = i & 2 ? R_CALZONE.b - 18 : R_CALZONE.t + 14;
            Fill(dc, cx, cy, 16, 3, C_YEL);
        }
        Txt(dc, fBig, g_calFlash ? C_YELHI : C_YEL, R_CALZONE.l, R_CALZONE.t + 20, 388, 70, L"КЛИКАЙ ЗДЕСЬ", DT_CENTER);
        wsprintfW(buf, L"КНОПКОЙ: %s", BTN_LOG[g_calBtn]);
        Txt(dc, fMono, C_CYAN, R_CALZONE.l, R_CALZONE.t + 92, 388, 24, buf, DT_CENTER);
    } else {
        if (g_calBounces) wsprintfW(buf, L"ДРЕБЕЗГ НАЙДЕН: %d РАЗ, ДО %d MS", g_calBounces, g_calBounceMax);
        else Wcpy(buf, L"ДРЕБЕЗГА НЕ ОБНАРУЖЕНО", 96);
        Txt(dc, fMono, g_calBounces ? C_RED : C_CYAN, 36, 232, 390, 22, buf, DT_LEFT);
        wsprintfW(buf, L"ТВОЙ БЫСТРЫЙ ДВОЙНОЙ КЛИК: ОТ %d MS", g_calHumanMin);
        Txt(dc, fMono, C_CYAN, 36, 256, 390, 22, buf, DT_LEFT);
        wsprintfW(buf, L"ОКНО: %d MS", g_calResult);
        Txt(dc, fBig, C_YEL, 36, 284, 390, 64, buf, DT_LEFT);
        if (g_calWarn == 2)      Txt(dc, fMonoS, C_RED, 36, 352, 390, 20, L"ДРЕБЕЗГ ДЛИННЕЕ 140 MS: ПОРА МЕНЯТЬ МИКРИК", DT_LEFT);
        else if (g_calWarn == 1) Txt(dc, fMonoS, C_RED, 36, 352, 390, 20, L"ДРЕБЕЗГ БЛИЗОК К ДВОЙНОМУ КЛИКУ: КНОПКА ИЗНОШЕНА", DT_LEFT);
        else if (!g_calBounces)  Txt(dc, fMonoS, C_GRAY, 36, 352, 390, 20, L"КНОПКА В ПОРЯДКЕ: МИНИМАЛЬНОЕ ОКНО НА ВСЯКИЙ СЛУЧАЙ", DT_LEFT);
    }

    /* прогресс */
    total = CAL_SINGLES + CAL_DOUBLES;
    done = g_cal == CAL_SINGLE ? g_calCount : g_cal == CAL_DOUBLE ? CAL_SINGLES + g_calCount : total;
    for (i = 0; i < total; i++) {
        int x0 = 36 + i * 388 / total, x1 = 36 + (i + 1) * 388 / total - 3;
        Fill(dc, x0, 386, x1 - x0, 12, i < done ? (i < CAL_SINGLES ? C_YEL : C_CYAN) : C_YELOFF);
    }
    if (g_cal != CAL_DONE) {
        if (g_calBounces) wsprintfW(buf, L"ДРЕБЕЗГ: %d (ДО %d MS)", g_calBounces, g_calBounceMax);
        else Wcpy(buf, L"ДРЕБЕЗГ: ПОКА НЕ ВИДНО", 96);
        Txt(dc, fMonoS, g_calBounces ? C_RED : C_GRAY, 36, 404, 220, 18, buf, DT_LEFT);
        if (g_calHumanMin) { wsprintfW(buf, L"ДВОЙНОЙ: ОТ %d MS", g_calHumanMin); Txt(dc, fMonoS, C_CYAN, 240, 404, 184, 18, buf, DT_RIGHT); }
    }

    Box(dc, R_CAL_CANCEL.l, R_CAL_CANCEL.t, 120, 42, 8, g_hover == H_CAL_CANCEL, C_RED, 1, C_RED);
    Txt(dc, fBtn, g_hover == H_CAL_CANCEL ? C_BLACK : C_RED, R_CAL_CANCEL.l, R_CAL_CANCEL.t, 120, 42, L"ОТМЕНА", DT_CENTER);
    if (g_cal == CAL_DONE) {
        Box(dc, R_CAL_APPLY.l, R_CAL_APPLY.t, 160, 42, 10, 1, g_hover == H_CAL_APPLY ? C_YELHI : C_YEL, 0, 0);
        Txt(dc, fBtn, C_BLACK, R_CAL_APPLY.l, R_CAL_APPLY.t, 160, 42, L">> ПРИМЕНИТЬ", DT_CENTER);
    } else {
        Txt(dc, fMonoS, C_GRAY, 170, 446, 254, 42, L"ESC = ОТМЕНА", DT_RIGHT);
    }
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
    Txt(dc, fMonoS, C_YEL, 26, 6, 300, 24, L"SYS://INPUT_FILTER   v" APP_VER_STR L"   [ONLINE]", DT_LEFT);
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

    /* кнопки: клик = выбрать для настройки, квадрат = вкл/выкл */
    Txt(dc, fMono, C_YEL, 20, 318, 200, 22, L"КНОПКИ МЫШИ", DT_LEFT);
    Box(dc, R_AUTOCAL.l, R_AUTOCAL.t, 140, 24, 6, g_hover == H_AUTOCAL, C_CYAN, 1, C_CYAN);
    Txt(dc, fMonoS, g_hover == H_AUTOCAL ? C_BLACK : C_CYAN, R_AUTOCAL.l, R_AUTOCAL.t, 140, 24, L"АВТОНАСТРОЙКА", DT_CENTER);
    for (i = 0; i < 5; i++) {
        BR r = BtnRect(i), c = ChkRect(i);
        int on = (g_mask >> i) & 1, sel = g_sel == i, hv = g_hover == H_BTN0 + i, hc = g_hover == H_CHK0 + i;
        COLORREF line = sel ? C_YEL : on ? C_CYAN : (hv ? C_YELDIM : C_GRAY);
        COLORREF fg = on ? C_CYAN : C_GRAY;
        Box(dc, r.l, r.t, 76, 48, 8, 1, on ? C_CYANBG : (hv ? RGB(28, 28, 36) : C_PANEL), sel ? 2 : 1, line);
        Txt(dc, fBtn, sel ? C_YEL : fg, r.l, r.t + 2, 76, 22, BTN_UI[i], DT_CENTER);
        wsprintfW(buf, L"%d MS", g_thrB[i]);
        Txt(dc, fMonoS, sel ? C_YEL : fg, r.l + 9, r.t + 25, 50, 18, buf, DT_LEFT);
        Box(dc, c.r - 20, c.t + 5, 12, 12, 3, 0, 0, 1, on ? C_CYAN : (hc ? C_YEL : C_GRAY));
        if (on) Fill(dc, c.r - 17, c.t + 8, 7, 7, C_CYAN);
        if (sel) Fill(dc, r.l + 28, r.b + 3, 20, 3, C_YEL);
    }

    /* слайдер порога выбранной кнопки */
    wsprintfW(buf, L"ОКНО ДРЕБЕЗГА // %s", BTN_LOG[g_sel]);
    Txt(dc, fMono, C_YEL, 20, 398, 300, 24, buf, DT_LEFT);
    wsprintfW(buf, L"%d MS", g_thrB[g_sel]);
    Txt(dc, fMid, g_hover == H_SLIDER || g_dragging ? C_CYAN : C_YEL, 260, 394, 180, 30, buf, DT_RIGHT);
    for (i = 0; i < THR_STEPS; i++) {
        int x0 = 20 + i * 420 / THR_STEPS, x1 = 20 + (i + 1) * 420 / THR_STEPS - 3;
        int v = THR_MIN + 5 * i, t = g_thrB[g_sel];
        COLORREF c = v < t ? C_YEL : v == t ? C_CYAN : C_YELOFF;
        Fill(dc, x0, v == t ? 424 : 428, x1 - x0, v == t ? 30 : 22, c);
    }
    Txt(dc, fMonoS, C_GRAY, 20, 456, 200, 16, L"< МЕНЬШЕ ЗАДЕРЖКА", DT_LEFT);
    Txt(dc, fMonoS, C_GRAY, 240, 456, 200, 16, L"БОЛЬШЕ ЗАЩИТА >", DT_RIGHT);

    /* автозапуск / автообновление / проверка */
    {
        COLORREF ca = g_autostart ? C_CYAN : (g_hover == H_AUTO ? C_YEL : C_GRAY);
        COLORREF cu = g_autoupd ? C_CYAN : (g_hover == H_AUPD ? C_YEL : C_GRAY);
        Box(dc, 20, 483, 16, 16, 4, 0, 0, 1, ca);
        if (g_autostart) Fill(dc, 24, 487, 9, 9, C_CYAN);
        Txt(dc, fMono, ca, 44, 479, 110, 24, L"АВТОЗАПУСК", DT_LEFT);
        Box(dc, 160, 483, 16, 16, 4, 0, 0, 1, cu);
        if (g_autoupd) Fill(dc, 164, 487, 9, 9, C_CYAN);
        Txt(dc, fMono, cu, 184, 479, 150, 24, L"АВТООБНОВЛЕНИЕ", DT_LEFT);
        Box(dc, R_CHECK.l, R_CHECK.t, 100, 26, 6, g_hover == H_CHECK, C_YEL, 1, g_updBusy ? C_GRAY : C_YEL);
        Txt(dc, fMonoS, g_updBusy ? C_GRAY : (g_hover == H_CHECK ? C_BLACK : C_YEL), R_CHECK.l, R_CHECK.t, 100, 26,
            g_updBusy ? L"ЖДИ..." : L"ОБНОВИТЬ", DT_CENTER);
    }

    if (g_cal) PaintCal(dc);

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
    if (g_cal) {
        if (In(R_CAL_CANCEL, x, y)) return H_CAL_CANCEL;
        if (g_cal == CAL_DONE && In(R_CAL_APPLY, x, y)) return H_CAL_APPLY;
        return H_NONE;
    }
    if (In(R_AUTOCAL, x, y)) return H_AUTOCAL;
    if (In(R_TOGGLE, x, y)) return H_TOGGLE;
    if (In(R_SLIDER, x, y)) return H_SLIDER;
    if (In(R_AUTO, x, y)) return H_AUTO;
    if (In(R_AUPD, x, y)) return H_AUPD;
    if (In(R_CHECK, x, y)) return H_CHECK;
    for (i = 0; i < 5; i++) {
        if (In(ChkRect(i), x, y)) return H_CHK0 + i;
        if (In(BtnRect(i), x, y)) return H_BTN0 + i;
    }
    return H_NONE;
}
static void SetThrFromX(int bx) {
    int i = (bx - R_SLIDER.l) * THR_STEPS / (R_SLIDER.r - R_SLIDER.l);
    if (i < 0) i = 0;
    if (i >= THR_STEPS) i = THR_STEPS - 1;
    if (g_thrB[g_sel] != THR_MIN + 5 * i) { g_thrB[g_sel] = THR_MIN + 5 * i; InvalidateRect(g_hwnd, NULL, FALSE); }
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
    if (g_cal) StopCal(0);
    ShowWindow(g_hwnd, SW_HIDE);
    KillTimer(g_hwnd, TIMER_ANIM);
    SaveSettings();
    if (!g_hintShown) { g_hintShown = 1; TrayBalloon(L"ANTI//DOUBLECLICK", L"Фильтр работает в трее. Выход — правый клик по иконке."); }
}
static void TrayMenu(HWND h) {
    POINT p; int cmd; HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING, 1, L"Открыть");
    AppendMenuW(m, MF_STRING | (g_enabled ? MF_CHECKED : 0), 2, L"Фильтр включён");
    AppendMenuW(m, MF_STRING, 4, L"Проверить обновления");
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING, 3, L"Выход");
    GetCursorPos(&p); SetForegroundWindow(h);
    cmd = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0, h, NULL);
    PostMessageW(h, 0, 0, 0);
    DestroyMenu(m);
    if (cmd == 1) ShowMain();
    else if (cmd == 2) SetEnabled(!g_enabled);
    else if (cmd == 3) DestroyWindow(h);
    else if (cmd == 4) StartUpdate(UPD_MANUAL);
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
        else if (id == H_AUPD) { g_autoupd = !g_autoupd; SaveSettings(); AddLog(g_autoupd ? L"АВТООБНОВЛЕНИЕ ВКЛЮЧЕНО" : L"АВТООБНОВЛЕНИЕ ОТКЛЮЧЕНО"); }
        else if (id == H_CHECK) StartUpdate(UPD_MANUAL);
        else if (id == H_AUTOCAL) StartCal();
        else if (id == H_CAL_CANCEL) StopCal(0);
        else if (id == H_CAL_APPLY) StopCal(1);
        else if (id >= H_CHK0) {
            int b = id - H_CHK0;
            if ((g_mask >> b) & 1) Flush(b);
            g_mask ^= 1u << b; SaveSettings();
        }
        else if (id >= H_BTN0) g_sel = id - H_BTN0;
        InvalidateRect(h, NULL, FALSE);
        return 0;
    case WM_LBUTTONUP:
        if (g_dragging) {
            WCHAR m[64];
            g_dragging = 0; ReleaseCapture(); SaveSettings();
            wsprintfW(m, L"ОКНО [%s] = %d MS", BTN_LOG[g_sel], g_thrB[g_sel]); AddLog(m);
            InvalidateRect(h, NULL, FALSE);
        }
        return 0;
    case WM_MOUSEWHEEL: {
        if (g_cal) return 0;
        int d = (short)HIWORD(wp) > 0 ? 5 : -5, v = g_thrB[g_sel] + d;
        if (v >= THR_MIN && v <= THR_MAX) { g_thrB[g_sel] = v; SaveSettings(); InvalidateRect(h, NULL, FALSE); }
        return 0;
    }
    case WM_TIMER:
        if (wp == TIMER_TRAY) {
            if (Tray(NIM_ADD)) KillTimer(h, TIMER_TRAY);
        } else if (wp == TIMER_WD) {
            Watchdog();
        } else if (wp == TIMER_UPD) {
            if (g_autoupd) StartUpdate(UPD_AUTO);
        } else if (wp == TIMER_ANIM) {
            if (!IsWindowVisible(h) || IsIconic(h)) return 0;
            g_tick++;
            if (g_tick % 5 == 0) g_blink = !g_blink;
            if (g_glitch) g_glitch--; else if (Rnd() % 45 == 0) g_glitch = 2 + Rnd() % 3;
            if (g_flash) g_flash--;
            if (g_calFlash) g_calFlash--;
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
    case WM_APP_UPD: OnUpdateResult((int)wp, (int)lp); return 0;
    case WM_APP_CAL: CalEvent((int)wp, (DWORD)lp); return 0;
    case WM_APP_STUCK: {
        WCHAR m[64];
        wsprintfW(m, L"[%s] ЗАЛИПАНИЕ СНЯТО", BTN_LOG[(int)wp]); AddLog(m);
        if (IsWindowVisible(h)) InvalidateRect(h, NULL, FALSE);
        return 0;
    }
    case WM_KEYDOWN: if (wp == 0x1B /*ESC*/ && g_cal) { StopCal(0); InvalidateRect(h, NULL, FALSE); } return 0;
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
    g_mutex = CreateMutexW(NULL, FALSE, L"AntiDoubleClick.SingleInstance");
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

    if (HasArg(L"/updated")) {
        AddLog(L"ОБНОВЛЕНО ДО v" APP_VER_STR);
        TrayBalloon(L"ANTI//DOUBLECLICK", L"Программа обновлена до версии " APP_VER_STR);
    }
    g_selfElevated = TokenElevated(GetCurrentProcess()) == 1;
    if (g_selfElevated) AddLog(L"ЗАПУЩЕН ОТ АДМИНИСТРАТОРА");
    SetTimer(g_hwnd, TIMER_WD, 250, NULL);
    StartUpdate(UPD_STARTUP);                  /* чистка .old + первая проверка через 15 с */
    SetTimer(g_hwnd, TIMER_UPD, UPD_PERIOD, NULL);

    while (GetMessageW(&msg, NULL, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return 0;
}

void WinMainCRTStartup(void) { ExitProcess((UINT)Main()); }
