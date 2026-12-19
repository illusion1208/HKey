// Key timing probe for the terminal / Electron delay ("Chống nuốt chữ Terminal").
//
// Opens a window that records, with QueryPerformanceCounter, when each WM_KEYDOWN and WM_CHAR reaches it,
// and prints for every replacement HKey makes how long after the last Backspace the first new character
// arrived. With the delay working, that gap is close to the delay setting (15 ms by default); with the
// old in-hook Sleep it was about 0 ms, because the keys a hook sends wait for the hook to return.
//
// Usage (on Windows, with HKey running in Vietnamese / Telex):
//   1. Make the delay apply to every app, not only terminals and Electron apps, then restart HKey:
//        reg add HKCU\Software\HKey /v TerminalDelayEnabled /t REG_DWORD /d 2 /f
//   2. Run hkey_keytiming.exe and type words that HKey rewrites, e.g. "vieejt", "nguowif", "dduwowcj".
//   3. Close the window: it prints a summary. Set TerminalDelayEnabled back to 1 afterwards.
#include <windows.h>
#include <algorithm>
#include <cstdio>
#include <vector>

static LARGE_INTEGER _freq;
static double nowMs() {
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return (double)t.QuadPart * 1000.0 / (double)_freq.QuadPart;
}

static int _backs = 0;           // Backspaces in the current replacement
static double _lastBackMs = 0;   // when the last of them arrived
static double _lastKeyMs = 0;
static std::vector<double> _gaps;

static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN: {
        double t = nowMs();
        if (w == VK_BACK) {
            _backs++;
            _lastBackMs = t;
        }
        _lastKeyMs = t;
        return 0;
    }
    case WM_CHAR: {
        double t = nowMs();
        if (w == 0x08) return 0;  // the WM_CHAR of Backspace itself
        if (_backs > 0) {
            double gap = t - _lastBackMs;
            _gaps.push_back(gap);
            wprintf(L"%2d Backspace -> '%lc' after %6.2f ms\n", _backs, (wchar_t)w, gap);
            _backs = 0;
        }
        return 0;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        RECT r;
        GetClientRect(h, &r);
        DrawTextW(dc, L"Gõ vào cửa sổ này (Telex, ví dụ: vieejt nguowif). Kết quả in ra cửa sổ console.", -1, &r,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

int wmain() {
    QueryPerformanceFrequency(&_freq);
    HINSTANCE inst = GetModuleHandleW(nullptr);
    WNDCLASSW wc = {};
    wc.lpfnWndProc = wndProc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(nullptr, IDC_IBEAM);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"HKeyKeyTiming";
    RegisterClassW(&wc);
    HWND h = CreateWindowExW(0, wc.lpszClassName, L"HKey key timing", WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                             CW_USEDEFAULT, CW_USEDEFAULT, 640, 200, nullptr, nullptr, inst, nullptr);
    if (!h) return 1;
    SetForegroundWindow(h);
    wprintf(L"Type in the window; close it for a summary.\n");
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    if (_gaps.empty()) {
        wprintf(L"No replacement seen (is HKey running in Vietnamese?).\n");
        return 0;
    }
    std::vector<double> g = _gaps;
    std::sort(g.begin(), g.end());
    wprintf(L"\n%u replacements: Backspace -> first new char min %.2f ms, median %.2f ms, max %.2f ms\n",
            (unsigned)g.size(), g.front(), g[g.size() / 2], g.back());
    return 0;
}
