#include "BigTable.h"


int WINAPI WinMain(
    _In_ HINSTANCE hInst,
    _In_opt_ HINSTANCE, // hPrevInstance,
    _In_ LPSTR, // lpCmdLine,
    _In_ int nShow
) {

    LPCTSTR CLS = TEXT("BigTable_NxN_q8w7e6r5");

    WNDCLASS wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = CLS;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.cbWndExtra = WND_EXTRA;// место под ширину и высоту ячейки 2*8
    //wc.style = CS_HREDRAW | CS_VREDRAW;   // НЕ ставим иначе при изменении размера перерисовывается все окно
    //RegisterClass(&wc);
    if (!RegisterClass(&wc)) return 0;// код возврата проверяем обязательно (ПОВС пособие, с. 63)

    int scrW = GetSystemMetrics(SM_CXSCREEN);
    int scrH = GetSystemMetrics(SM_CYSCREEN);
    int WndWidth = int(0.5 * scrW);
    int WndHeight = int(0.5 * scrH);
    int WndX = (scrW - WndWidth) / 2;
    int WndY = (scrH - WndHeight) / 2;

    // Меню надо сделать ч-з ресурсы 
    HMENU hMenu = CreateMenu();
    HMENU hFile = CreatePopupMenu();
    AppendMenu(hFile, MF_STRING, IDM_EXIT, TEXT("Выход"));
    AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hFile, TEXT("Файл"));

    HMENU hFill = CreatePopupMenu();
    AppendMenu(hFill, MF_STRING, IDM_BY_ROWS, TEXT("Построчно"));
    AppendMenu(hFill, MF_STRING, IDM_BY_COLS, TEXT("По столбцам"));
    AppendMenu(hFill, MF_STRING, IDM_SPIRAL, TEXT("По спирали"));
    AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hFill, TEXT("Заполнение"));

    HWND hWnd = CreateWindow(
        CLS, TEXT("Таблица N x N"),
        WS_OVERLAPPEDWINDOW | WS_HSCROLL | WS_VSCROLL,
        WndX, WndY, WndWidth, WndHeight, NULL, hMenu, hInst, NULL
    );

    if (!hWnd) return 0;

    // Ширина ячейки по самому длинному числу (N*N), чтобы любое влезало целиком
    // не в WM_CREATE, теперь здесь: окно уже создано, но еще не показано
    TCHAR text[32];
    SIZE sz;
    HDC hdc = GetDC(hWnd);
    HGDIOBJ oldFont = SelectObject(hdc, GetStockObject(DEFAULT_GUI_FONT));
    int len = _stprintf_s(text, TEXT("%llu"), (unsigned long long)N * N);
    GetTextExtentPoint32(hdc, text, len, &sz);
    SelectObject(hdc, oldFont);
    ReleaseDC(hWnd, hdc);
    SetWindowLongPtr(hWnd, WND_CELLW, sz.cx + CELL_PAD_X);
    SetWindowLongPtr(hWnd, WND_CELLH, sz.cy + CELL_PAD_Y);
    //SendMessage(hWnd, WM_SIZE, 0, 0);       // пересчитать полосы прокрутки уже с известным размером ячейки

    // ---- Память: ОДИН HeapAlloc ----
    // Боровской: только HeapAlloc, он не любит фрагментацию (захват-освобождение-захват), поэтому один захват на всё
    // и одно освобождение; пометок, как у менеджера памяти ОС, нет - при аварийном выходе память сама не вернётся.
    // Три части (как требует Востокин с. 109): выделение - здесь, обработка - заполнение в WM_COMMAND,
    // освобождение - один HeapFree в конце WinMain
    // [N указателей на строки][строка 0][строка 1]...[строка N-1]
    CELL** rows = NULL;                                 // NULL - таблица не влезла, числа считаем формулой
    if (TABLE_BYTES <= (SIZE_T)-1) {                    // в 32-битной сборке больше 4 ГБ не запросить
        BYTE* block = (BYTE*)HeapAlloc(GetProcessHeap(), 0, (SIZE_T)TABLE_BYTES);
        if (block) {
            CELL* cells = (CELL*)(block + N * sizeof(CELL*));   // за указателями - сами строки подряд
            rows = (CELL**)block;
            for (int i = 0; i < N; i++)
                rows[i] = cells + (SIZE_T)i * N;        // указатель на начало i-й строки
        }
    }

    // Сохраняем указатель на таблицу в самом окне
    SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)rows);
    //SendMessage(hWnd, WM_COMMAND, IDM_BY_ROWS, 0)
    SendMessage(hWnd, WM_COMMAND, IDM_SPIRAL, 0);//запуск по спирали
    ::ShowWindow(hWnd, nShow);

    MSG msg;
    __try {//Востокина  Боровской: память освободить при любом сбое
        while (GetMessage(&msg, NULL, 0, 0)) {
            TranslateMessage(&msg);//лишнее
            DispatchMessage(&msg);
        }
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        MessageBox(NULL, TEXT("Сбой программы, память будет освобождена"), TEXT("Ошибка"), MB_OK | MB_ICONERROR);
    }

    // Память освобождаем ОДИН раз - и при обычном выходе, и после сбоя
    if (rows)
        HeapFree(GetProcessHeap(), 0, rows);
    return 0;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    //case WM_CREATE:
    //{
    //    // Ширина ячейки по самому длинному числу (N*N), чтобы любое влезало целиком.
    //    // Считаем здесь: WM_CREATE приходит раньше первого WM_SIZE, дальше размер уже известен
    //    TCHAR text[32];
    //    SIZE sz;
    //    HDC hdc = GetDC(hWnd);
    //    HGDIOBJ oldFont = SelectObject(hdc, GetStockObject(DEFAULT_GUI_FONT));
    //    int len = _stprintf_s(text, TEXT("%llu"), (unsigned long long)N * N);
    //    GetTextExtentPoint32(hdc, text, len, &sz);
    //    SelectObject(hdc, oldFont);
    //    ReleaseDC(hWnd, hdc);
    //
    //    SetWindowLongPtr(hWnd, WND_CELLW, sz.cx + CELL_PAD_X);
    //    SetWindowLongPtr(hWnd, WND_CELLH, sz.cy + CELL_PAD_Y);
    //    return 0;
    //}

    case WM_SIZE:
    {
        int cellW = (int)GetWindowLongPtr(hWnd, WND_CELLW);
        int cellH = (int)GetWindowLongPtr(hWnd, WND_CELLH);

        RECT clientRect;
        GetClientRect(hWnd, &clientRect);

        SCROLLINFO si = { 0 };
        si.cbSize = sizeof(si);
        si.fMask = SIF_RANGE;

        // Горизонтальный скролл
        //si.nMin = 0; 
        si.nMax = N * cellW - clientRect.right;//ширина, размер всей таблицы в пикселях минус размер окна, то есть позиция полосы (сдвиг в пикселях)
        if (si.nMax < 0) si.nMax = 0;         //полоса прячется
        SetScrollInfo(hWnd, SB_HORZ, &si, TRUE);

        // Вертикальный скролл
        //si.nMin = 0;
        si.nMax = N * cellH - clientRect.bottom;//высота
        if (si.nMax < 0) si.nMax = 0;
        SetScrollInfo(hWnd, SB_VERT, &si, TRUE);

        InvalidateRect(hWnd, NULL, TRUE);
        return 0;
    }

    case WM_VSCROLL:
    {
        int cellH = (int)GetWindowLongPtr(hWnd, WND_CELLH);

        RECT clientRect;
        GetClientRect(hWnd, &clientRect);

        SCROLLINFO si = { 0 };
        si.cbSize = sizeof(si);
        si.fMask = SIF_ALL; //(SIF_RANGE | SIF_PAGE | SIF_POS | SIF_TRACKPOS)
        GetScrollInfo(hWnd, SB_VERT, &si);

        int yPos = si.nPos;

        switch (LOWORD(wParam)) {
        case SB_LINEUP:
            si.nPos -= cellH;               // на одну строку
            break;
        case SB_LINEDOWN:
            si.nPos += cellH;
            break;
        case SB_PAGEUP:
            si.nPos -= clientRect.bottom;   // на высоту окна
            break;
        case SB_PAGEDOWN:
            si.nPos += clientRect.bottom;
            break;
        case SB_THUMBTRACK:
            si.nPos = si.nTrackPos;         // 32 бита; HIWORD(wParam) только 16 (до 65535)
            break;
        case SB_TOP:
            si.nPos = 0;
            break;
        case SB_BOTTOM:
            si.nPos = si.nMax;
            break;
        }

        // Ограничение позиции
        if (si.nPos < 0) si.nPos = 0;
        if (si.nPos > si.nMax) si.nPos = si.nMax;

        si.fMask = SIF_POS;
        SetScrollInfo(hWnd, SB_VERT, &si, TRUE);
        GetScrollInfo(hWnd, SB_VERT, &si);

        // Сдвигаем уже нарисованное, перерисуется только открывшаяся полоса
        if (si.nPos != yPos) {
            ScrollWindowEx(hWnd, 0, yPos - si.nPos, NULL, NULL, NULL, NULL, SW_INVALIDATE); // SW_ERASE | SW_INVALIDATE); не нужен: фон рисуем сами, WM_ERASEBKGND возвращает 1
        }
        return 0;
    }

    case WM_HSCROLL:
    {
        int cellW = (int)GetWindowLongPtr(hWnd, WND_CELLW);

        RECT clientRect;
        GetClientRect(hWnd, &clientRect);

        SCROLLINFO si = { 0 };
        si.cbSize = sizeof(si);
        si.fMask = SIF_ALL;
        GetScrollInfo(hWnd, SB_HORZ, &si);

        int xPos = si.nPos;

        switch (LOWORD(wParam)) {
        case SB_LINELEFT:
            si.nPos -= cellW;               // на один столбец
            break;
        case SB_LINERIGHT:
            si.nPos += cellW;
            break;
        case SB_PAGELEFT:
            si.nPos -= clientRect.right;    // на ширину окна
            break;
        case SB_PAGERIGHT:
            si.nPos += clientRect.right;
            break;
        case SB_THUMBTRACK:
            si.nPos = si.nTrackPos;
            break;
        case SB_LEFT:
            si.nPos = 0;
            break;
        case SB_RIGHT:
            si.nPos = si.nMax;
            break;
        }

        //// Ограничение позиции
        //if (si.nPos < 0) si.nPos = 0;
        //if (si.nPos > si.nMax) si.nPos = si.nMax;

        si.fMask = SIF_POS;
        SetScrollInfo(hWnd, SB_HORZ, &si, TRUE);
        GetScrollInfo(hWnd, SB_HORZ, &si);

        if (si.nPos != xPos) {
            ScrollWindowEx(hWnd, xPos - si.nPos, 0, NULL, NULL, NULL, NULL, SW_INVALIDATE);//SW_ERASE | SW_INVALIDATE);
        }
        return 0;
    }

    case WM_PAINT: {
        CELL** rows = (CELL**)GetWindowLongPtr(hWnd, GWLP_USERDATA);
        HMENU hMenu = GetMenu(hWnd);

        // Режим заполнения - по галочкам в меню
        int mode = IDM_BY_ROWS;
        if (GetMenuState(hMenu, IDM_BY_COLS, MF_BYCOMMAND) & MF_CHECKED) mode = IDM_BY_COLS;
        if (GetMenuState(hMenu, IDM_SPIRAL, MF_BYCOMMAND) & MF_CHECKED)  mode = IDM_SPIRAL;

        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        // Получаем размеры области перерисовки
        int paintWidth = ps.rcPaint.right - ps.rcPaint.left;
        int paintHeight = ps.rcPaint.bottom - ps.rcPaint.top;

        // Если область перерисовки пуста, выходим
        if (paintWidth == 0 || paintHeight == 0) {
            EndPaint(hWnd, &ps);
            return 0;
        }

        // Создаем memory DC
        HDC memDC = CreateCompatibleDC(hdc);
        HBITMAP memBitmap = CreateCompatibleBitmap(hdc, paintWidth, paintHeight);
        HBITMAP oldBitmap = (HBITMAP)SelectObject(memDC, memBitmap);

        // Заливаем memory DC фоном
        RECT memRect = { 0, 0, paintWidth, paintHeight };
        FillRect(memDC, &memRect, (HBRUSH)(COLOR_WINDOW + 1));

        HGDIOBJ oldFont = SelectObject(memDC, GetStockObject(DEFAULT_GUI_FONT));
        SetTextAlign(memDC, TA_RIGHT | TA_TOP);     // x в ExtTextOut - правый край числа

        // ---- Что рисуем: видимые ячейки (считаем делением, всю таблицу не перебираем) ----
        int boxW = (int)GetWindowLongPtr(hWnd, WND_CELLW);     // размер ячейки на экране, px
        int boxH = (int)GetWindowLongPtr(hWnd, WND_CELLH);

        // Получаем позиции скролла
        SCROLLINFO si = { 0 };
        si.cbSize = sizeof(si);
        si.fMask = SIF_POS;
        GetScrollInfo(hWnd, SB_HORZ, &si);
        int vx = ps.rcPaint.left + si.nPos;      // левый верхний угол области перерисовки
        GetScrollInfo(hWnd, SB_VERT, &si);      // в координатах всей таблицы
        int vy = ps.rcPaint.top + si.nPos;

        int c1 = vx / boxW;                     // первая видимая строка и столбец
        int r1 = vy / boxH;
        int c2 = (vx + paintWidth - 1) / boxW;
        int r2 = (vy + paintHeight - 1) / boxH;
        if (c2 > N - 1) c2 = N - 1;
        if (r2 > N - 1) r2 = N - 1;
        int cntC = c2 - c1 + 1;                 // сколько ячеек рисуем по горизонтали и вертикали
        int cntR = r2 - r1 + 1;
        int x0 = c1 * boxW - vx;                // где в memory DC левый верхний угол сетки
        int y0 = r1 * boxH - vy;

        TCHAR text[32];

        for (int i = 0; i < cntR; i++) {
            for (int j = 0; j < cntC; j++) {
                int r = r1 + i;                 // номер ячейки в таблице
                int c = c1 + j;

                // ---- Число в ячейке ----
                CELL v;
                if (rows)
                    v = rows[r][c];
                else if (mode == IDM_BY_ROWS)      // таблица не влезла в память - то же число по формуле
                    v = (CELL)r * N + c + 1;
                else if (mode == IDM_BY_COLS)
                    v = (CELL)c * N + r + 1;
                else {
                     // Спираль: номер кольца L (расстояние до ближайшего края), до него 4*L*(N-L) чисел,
                    // дальше - место на кольце: верх -> правый край -> низ -> левый край
                    int L = r;
                    if (c < L) L = c;
                    if (N - 1 - r < L) L = N - 1 - r;
                    if (N - 1 - c < L) L = N - 1 - c;
                    CELL s = N - 2 * L;                         // сторона кольца
                    CELL p;                                    // место на кольце, с 0
                    //if (s == 1)               p = 0;//лишнее
                    //else if (r == L)          p = c - L;
                    if (r == L)          p = c - L;
                    else if (c == N - 1 - L)  p = (s - 1) + (r - L);
                    else if (r == N - 1 - L)  p = 2 * (s - 1) + (N - 1 - L - c);
                    else                      p = 3 * (s - 1) + (N - 1 - L - r);
                    v = 4 * (CELL)L * (N - L) + p + 1;
                }

                    // ---- Рисуем: ОДИН вызов на ячейку ----
                   // ExtTextOut с ETO_OPAQUE заливает прямоугольник цветом фона и сразу пишет текст
                  // (тот же прием заливки, что в Gradient.c: SetBkColor + ExtTextOut)
                RECT box = { x0 + j * boxW, y0 + i * boxH, x0 + (j + 1) * boxW, y0 + (i + 1) * boxH };
                SetBkColor(memDC, RGB(255, 255, 255));
                int len = _stprintf_s(text, TEXT("%llu"), (unsigned long long)v);
                ExtTextOut(memDC, box.right - TEXT_MARGIN, box.top + CELL_PAD_Y / 2, ETO_OPAQUE, &box, text, len, NULL);
            }
        }

        // Сетка - одной линией на весь столбец / строку, а не рамкой у каждой ячейки
        for (int j = 0; j <= cntC; j++) {
            MoveToEx(memDC, x0 + j * boxW, y0, NULL);
            LineTo(memDC, x0 + j * boxW, y0 + cntR * boxH);
        }
        for (int i = 0; i <= cntR; i++) {
            MoveToEx(memDC, x0, y0 + i * boxH, NULL);
            LineTo(memDC, x0 + cntC * boxW, y0 + i * boxH);
        }

        // Копируем memory DC в контекст окна
        BitBlt(hdc, ps.rcPaint.left, ps.rcPaint.top, paintWidth, paintHeight, memDC, 0, 0, SRCCOPY);

        // Восстанавливаем старые объекты и удаляем ресурсы
        SelectObject(memDC, oldFont);
        SelectObject(memDC, oldBitmap);
        DeleteObject(memBitmap);
        DeleteDC(memDC);

        EndPaint(hWnd, &ps);
        return 0;
    }

    case WM_KEYDOWN:
        switch (wParam) {
        case VK_UP:
            SendMessage(hWnd, WM_VSCROLL, SB_LINEUP, 0);
            break;
        case VK_DOWN:
            SendMessage(hWnd, WM_VSCROLL, SB_LINEDOWN, 0);
            break;
        case VK_PRIOR:
            SendMessage(hWnd, WM_VSCROLL, SB_PAGEUP, 0);
            break;
        case VK_NEXT:
            SendMessage(hWnd, WM_VSCROLL, SB_PAGEDOWN, 0);
            break;
        case VK_HOME:
            SendMessage(hWnd, WM_VSCROLL, SB_TOP, 0);
            break;
        case VK_END:
            SendMessage(hWnd, WM_VSCROLL, SB_BOTTOM, 0);
            break;
        case VK_LEFT:
            SendMessage(hWnd, WM_HSCROLL, SB_LINELEFT, 0);
            break;
        case VK_RIGHT:
            SendMessage(hWnd, WM_HSCROLL, SB_LINERIGHT, 0);
            break;
        }
        return 0;

    case WM_MOUSEWHEEL:
    {
            // колесо мыши = стрелка вверх/вниз
           //  SendMessage(hWnd, WM_VSCROLL, GET_WHEEL_DELTA_WPARAM(wParam) > 0 ? SB_LINEUP : SB_LINEDOWN, 0);
          //   Один "клик" колеса = WHEEL_DELTA (120, WinUser.h). Плавные колёса и тачпады шлют части щелчка,
         //    поэтому копим их и листаем по строке на каждые полные 120.
        //     static - чтобы остаток дожил до следующего сообщения (Б.И.Г., с. 54)
        static int wheel = 0;
        wheel += GET_WHEEL_DELTA_WPARAM(wParam);
        while (wheel >= WHEEL_DELTA) {
            SendMessage(hWnd, WM_VSCROLL, SB_LINEUP, 0);
            wheel -= WHEEL_DELTA;
        }
        while (wheel <= -WHEEL_DELTA) {
            SendMessage(hWnd, WM_VSCROLL, SB_LINEDOWN, 0);
            wheel += WHEEL_DELTA;
        }
        return 0;
    }

    case WM_COMMAND:
    {
        CELL** rows = (CELL**)GetWindowLongPtr(hWnd, GWLP_USERDATA);
        HMENU hFillMenu = GetSubMenu(GetMenu(hWnd), 1);  // второе меню (Заполнение)

        switch (LOWORD(wParam)) {
        case IDM_EXIT:
            SendMessage(hWnd, WM_CLOSE, 0, 0);
            return 0;

        case IDM_BY_ROWS:
        case IDM_BY_COLS:
        case IDM_SPIRAL:
        {
            TCHAR title[200];
            int mode = LOWORD(wParam);
            //DWORD t0 = GetTickCount(); засекаем время заполнения, мс
            ULONGLONG t0 = GetTickCount64();//  засекаем время, мс (GetTickCount переполняется раз в 49 дней - sysinfoapi.h)
            if (rows) {
                CELL k = 1;
                if (mode == IDM_BY_ROWS) {
                    // Строка лежит в памяти подряд: пишем ячейки одну за другой - быстро
                    for (int i = 0; i < N; i++)
                        for (int j = 0; j < N; j++)
                            rows[i][j] = k++;
                }
                else if (mode == IDM_BY_COLS) {
                    // Каждый шаг прыгает на целую строку вперёд - промахи мимо кэша, медленнее
                    for (int j = 0; j < N; j++)
                        for (int i = 0; i < N; i++)
                            rows[i][j] = k++;
                }
                else {
                     // Спираль: верхняя строка -> правый столбец -> нижняя строка (назад) -> левый столбец (вверх),
                    //  после каждого прохода граница сдвигается внутрь
                    int top = 0, bottom = N - 1, left = 0, right = N - 1;
                    while (top <= bottom && left <= right) {
                        for (int j = left; j <= right; j++)
                            rows[top][j] = k++;
                        top++;

                        for (int i = top; i <= bottom; i++)
                            rows[i][right] = k++;
                        right--;

                        if (top <= bottom) {
                            for (int j = right; j >= left; j--)
                                rows[bottom][j] = k++;
                            bottom--;
                        }

                        if (left <= right) {
                            for (int i = bottom; i >= top; i--)
                                rows[i][left] = k++;
                            left++;
                        }
                    }
                }
            }
            //DWORD ms = GetTickCount() - t0;
            ULONGLONG ms = GetTickCount64() - t0;

             //LPCTSTR name = (mode == IDM_BY_ROWS) ? TEXT("Построчно")
            //              : (mode == IDM_BY_COLS) ? TEXT("По столбцам") : TEXT("По спирали");
            LPCTSTR name;
            if (mode == IDM_BY_ROWS)
                name = TEXT("Построчно");
            else if (mode == IDM_BY_COLS)
                name = TEXT("По столбцам");
            else
                name = TEXT("По спирали");
            if (rows)
                wsprintf(title, TEXT("%s: заполнено за %d мс, память %d МБ"), name,
                    (int)ms,
                    (int)(TABLE_BYTES >> 20));
            else
                wsprintf(title, TEXT("%s: таблица не влезла в память (нужно %d МБ), числа считаются по формуле"),
                    name, (int)(TABLE_BYTES >> 20));
            SetWindowText(hWnd, title);

            CheckMenuRadioItem(hFillMenu, IDM_BY_ROWS, IDM_SPIRAL, mode, MF_BYCOMMAND);
            InvalidateRect(hWnd, NULL, TRUE);
            return 0;
        }
        }
        return 0;
    }

    case WM_ERASEBKGND:
        // Предотвращаем стандартную очистку фона - уменьшаем мерцание (фон заливается в memory DC)
        return 1;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}
//эклектика