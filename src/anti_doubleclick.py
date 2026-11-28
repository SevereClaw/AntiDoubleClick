"""
anti_doubleclick.py — фильтр дребезга кнопок мыши для Windows.

Как работает:
  Когда кнопка отпускается, отпускание задерживается на THRESHOLD_MS.
  Если за это время приходит новое нажатие той же кнопки, это дребезг:
  и отпускание, и лишнее нажатие выбрасываются. Для системы кнопка
  просто остаётся зажатой, поэтому перетаскивание тоже не рвётся.
  Если нового нажатия не было, отпускание отправляется как обычно.

Запуск:   python anti_doubleclick.py
Без окна: pythonw anti_doubleclick.py
Ничего ставить не нужно: только стандартный Python 3 для Windows.
"""

import ctypes
import ctypes.wintypes as wt
import threading
import sys

# ===== НАСТРОЙКИ =====
THRESHOLD_MS = 60              # окно дребезга. Двойной клик пропадает -> 80-100; живой двойной клик не проходит -> 40
FILTER_BUTTONS = {"L", "R", "M", "X1", "X2"}   # какие кнопки фильтровать
# =====================

if sys.platform != "win32":
    sys.exit("Эта программа только для Windows.")

user32 = ctypes.WinDLL("user32", use_last_error=True)
kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)

WH_MOUSE_LL = 14
HC_ACTION = 0
LLMHF_INJECTED = 0x01

WM_LBUTTONDOWN, WM_LBUTTONUP = 0x0201, 0x0202
WM_RBUTTONDOWN, WM_RBUTTONUP = 0x0204, 0x0205
WM_MBUTTONDOWN, WM_MBUTTONUP = 0x0207, 0x0208
WM_XBUTTONDOWN, WM_XBUTTONUP = 0x020B, 0x020C

MOUSEEVENTF_LEFTUP = 0x0004
MOUSEEVENTF_RIGHTUP = 0x0010
MOUSEEVENTF_MIDDLEUP = 0x0040
MOUSEEVENTF_XUP = 0x0100

DOWN = {WM_LBUTTONDOWN: "L", WM_RBUTTONDOWN: "R", WM_MBUTTONDOWN: "M"}
UP = {WM_LBUTTONUP: "L", WM_RBUTTONUP: "R", WM_MBUTTONUP: "M"}
UP_FLAGS = {
    "L": (MOUSEEVENTF_LEFTUP, 0),
    "R": (MOUSEEVENTF_RIGHTUP, 0),
    "M": (MOUSEEVENTF_MIDDLEUP, 0),
    "X1": (MOUSEEVENTF_XUP, 1),
    "X2": (MOUSEEVENTF_XUP, 2),
}


class MSLLHOOKSTRUCT(ctypes.Structure):
    _fields_ = [
        ("pt", wt.POINT),
        ("mouseData", wt.DWORD),
        ("flags", wt.DWORD),
        ("time", wt.DWORD),
        ("dwExtraInfo", ctypes.c_size_t),
    ]


LRESULT = ctypes.c_ssize_t
HOOKPROC = ctypes.WINFUNCTYPE(LRESULT, ctypes.c_int, wt.WPARAM, wt.LPARAM)

user32.SetWindowsHookExW.argtypes = [ctypes.c_int, HOOKPROC, wt.HINSTANCE, wt.DWORD]
user32.SetWindowsHookExW.restype = wt.HHOOK
user32.CallNextHookEx.argtypes = [wt.HHOOK, ctypes.c_int, wt.WPARAM, wt.LPARAM]
user32.CallNextHookEx.restype = LRESULT
user32.UnhookWindowsHookEx.argtypes = [wt.HHOOK]
user32.mouse_event.argtypes = [wt.DWORD, wt.DWORD, wt.DWORD, wt.DWORD, ctypes.c_size_t]
kernel32.GetModuleHandleW.argtypes = [wt.LPCWSTR]
kernel32.GetModuleHandleW.restype = wt.HMODULE

lock = threading.Lock()
pending = {}        # кнопка -> Timer с отложенным отпусканием
blocked = 0
hook = None


def send_up(btn):
    flags, data = UP_FLAGS[btn]
    user32.mouse_event(flags, 0, 0, data, 0)


def flush_up(btn, timer):
    with lock:
        if pending.get(btn) is not timer:
            return              # отпускание уже съедено дребезгом
        del pending[btn]
    send_up(btn)


def button_of(msg, info):
    if msg in DOWN:
        return DOWN[msg], True
    if msg in UP:
        return UP[msg], False
    if msg in (WM_XBUTTONDOWN, WM_XBUTTONUP):
        x = (info.mouseData >> 16) & 0xFFFF
        return ("X1" if x == 1 else "X2"), msg == WM_XBUTTONDOWN
    return None, None


@HOOKPROC
def hook_proc(nCode, wParam, lParam):
    global blocked
    if nCode == HC_ACTION:
        info = MSLLHOOKSTRUCT.from_address(lParam)
        if not (info.flags & LLMHF_INJECTED):        # свои (и чужие) синтетические события не трогаем
            btn, is_down = button_of(wParam, info)
            if btn in FILTER_BUTTONS:
                if is_down:
                    with lock:
                        t = pending.pop(btn, None)
                    if t is not None:
                        t.cancel()
                        blocked += 1
                        print(f"[{btn}] дребезг отфильтрован (всего: {blocked})", flush=True)
                        return 1                      # глотаем лишнее нажатие
                else:
                    t = threading.Timer(THRESHOLD_MS / 1000.0, lambda: None)
                    t.function = lambda b=btn, tm=t: flush_up(b, tm)
                    t.daemon = True
                    with lock:
                        old = pending.pop(btn, None)
                        pending[btn] = t
                    if old is not None:
                        old.cancel()
                        send_up(btn)
                    t.start()
                    return 1                          # отпускание придержали
    return user32.CallNextHookEx(hook, nCode, wParam, lParam)


def main():
    global hook
    hook = user32.SetWindowsHookExW(WH_MOUSE_LL, hook_proc, kernel32.GetModuleHandleW(None), 0)
    if not hook:
        sys.exit(f"Не удалось поставить хук, ошибка {ctypes.get_last_error()}")
    print(f"Фильтр работает. Окно дребезга: {THRESHOLD_MS} мс. Чтобы выключить, закройте это окно.", flush=True)
    msg = wt.MSG()
    try:
        while user32.GetMessageW(ctypes.byref(msg), None, 0, 0) != 0:
            user32.TranslateMessage(ctypes.byref(msg))
            user32.DispatchMessageW(ctypes.byref(msg))
    finally:
        user32.UnhookWindowsHookEx(hook)


if __name__ == "__main__":
    main()
