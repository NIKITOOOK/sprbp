// Лабораторная 2.4 (методичка СПРБП): строка и график Cos(x), масштабируемый по окну.
// При регистрации класса окна: wc.style = CS_HREDRAW | CS_VREDRAW;
#define _USE_MATH_DEFINES
#include <windows.h>
#include <math.h>

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC  hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);                 // текущие размеры рабочей области

        const wchar_t title[] = L"График функции Cos(x) для x от -2*\x03C0 до 2*\x03C0";
        TextOutW(hdc, 10, 10, title, lstrlenW(title));

        const int top = 40;                       // место под строку
        const int w = rc.right - rc.left;
        const int h = rc.bottom - rc.top - top;
        if (w > 1 && h > 0) {
            for (int px = 0; px < w; ++px) {      // один шаг — один пиксель по ширине
                double x  = -2.0 * M_PI + 4.0 * M_PI * px / (w - 1);
                int    py = top + h / 2 - (int)(cos(x) * h * 0.45);
                if (px == 0) MoveToEx(hdc, px, py, NULL);
                else         LineTo(hdc, px, py);
            }
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}
