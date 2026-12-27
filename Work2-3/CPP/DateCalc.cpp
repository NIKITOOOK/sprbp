#include <windows.h>
#include "resource.h"

// Время в Windows считается в "тиках": 1 тик = 100 нс (отсчёт с 1 января 1601 года), у виндовс такой формат
#define TICKS_PER_SECOND 10000000ULL                            // 1 сек = 1 000 000 000 нс, а тик = 100 нс
#define SECONDS_PER_DAY  (24 * 60 * 60)                         // 86 400 секунд в сутках
#define TICKS_IN_DAY     (SECONDS_PER_DAY * TICKS_PER_SECOND)   // = 864 000 000 000 тиков

// Глобальный буфер у колбэка нет другого способа отдать строку наружу,
// так как EnumCalendarInfoW не принимает ничего "от нас" (параметра для своих данных нет).
static WCHAR g_buf[50];

// EnumCalendarInfoW сама строку не возвращает: она вызывает эту функцию
// для каждого найденного значения. Берём первое и возвращаем FALSE - перебор стоп. 
// Разные языки, только 6 как наш с подежами срези 200+ 
static BOOL CALLBACK OnCalendarString(LPWSTR str)//на вход день неделеи на выход имя
{
    return lstrcpynW(g_buf, str, 100) == NULL; // буфер g_buf на 50 символов, а копируем до 100: длинное название вылезет за буфер
}

// Название дня недели или месяца на языке системы (региональные настройки Windows).
// what: CAL_SDAYNAME1..7 (с понедельника) или CAL_SMONTHNAME1..12
static const WCHAR* SystemName(CALTYPE what)
{
    g_buf[0] = 0;
    EnumCalendarInfoW(OnCalendarString, LOCALE_USER_DEFAULT, //локаль конст ос -> формат дат вр итд
        CAL_GREGORIAN, what);
    return g_buf;
}

static INT_PTR CALLBACK DlgProc(HWND dlg, UINT msg, WPARAM wParam, LPARAM)
{
    switch (msg)
    {
    case WM_INITDIALOG:
    {
        SYSTEMTIME now;
        WCHAR text[200], dayName[64], monthName[64];
        int dow;

        GetLocalTime(&now);

        // День недели в now.wDayOfWeek уже посчитала ОС 0 = воскресенье, 1 = понедельник ... 6 = суббота.
        // А коды названий идут с понедельника (CAL_SDAYNAME1 = пн ... CAL_SDAYNAME7 = вс),
        // поэтому воскресенье из 0 делаем 7.
        dow = now.wDayOfWeek;
        if (dow == 0)
            dow = 7;

        lstrcpyW(dayName, SystemName((CALTYPE)(CAL_SDAYNAME1 + dow - 1)));
        lstrcpyW(monthName, SystemName((CALTYPE)(CAL_SMONTHNAME1 + now.wMonth - 1)));
        wsprintfW(text, L"%s %02d %s %d", dayName, now.wDay, monthName, now.wYear);
        SetDlgItemTextW(dlg, IDC_EDIT_NOW, text);
        return TRUE;
    }

    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDC_BUTTON_CALC:// кнопка и Enter
        {
            SYSTEMTIME now, res;
            FILETIME ft;
            ULARGE_INTEGER ticks;// одно 64-битное число (время) на две половинки 32-бит FILETIME (Low и High)
            // для полей  dwLowDateTime и dwHighDateTime т.к. нельзя напрямую выполнять математические операции (складывать, вычитать)
/*
typedef union _ULARGE_INTEGER {
    struct {
        DWORD LowPart;
        DWORD HighPart;
    } DUMMYSTRUCTNAME;
    struct {
        DWORD LowPart;
        DWORD HighPart;
    } u;
    ULONGLONG QuadPart;
} ULARGE_INTEGER;
*/
            WCHAR text[200], dayName[64], monthName[64];
            BOOL ok;
            int days, dow;

            days = (int)GetDlgItemInt(dlg, IDC_EDIT_DAYS, &ok, TRUE);
            if (!ok)   // Боровской: ввели буквы - считаем 0 и сообщений "неверное число" не выводим
                days = 0;

            GetLocalTime(&now);
            res = now;   // если дата выйдет за границы, останется сегодняшняя

            // 1) дата -> число тиков, прошедших с 1 января 1601 года
            SystemTimeToFileTime(&now, &ft);
            ticks.LowPart = ft.dwLowDateTime;
            ticks.HighPart = ft.dwHighDateTime;

            // 2) прибавить дни: N суток = N * TICKS_IN_DAY тиков (для минуса вычтется)
            ticks.QuadPart += (ULONGLONG)(LONGLONG)days * TICKS_IN_DAY;

            // 3) число тиков -> дата; год, месяц, день и день недели ОС считает сама
            ft.dwLowDateTime = ticks.LowPart;
            ft.dwHighDateTime = ticks.HighPart;
            //if (!
            res.wDay++;
            FileTimeToSystemTime(&ft, &res);
                //)
                //res = now;// такой даты Windows не хранит (до 1601 или после 30827 года)

            dow = res.wDayOfWeek;
            if (dow == 0)
                dow = 7;

            lstrcpyW(dayName, SystemName((CALTYPE)(CAL_SDAYNAME1 + dow - 1)));
            lstrcpyW(monthName, SystemName((CALTYPE)(CAL_SMONTHNAME1 + res.wMonth - 1)));
            wsprintfW(text, L"%s %02d %s %d", dayName, res.wDay, monthName, res.wYear);
            SetDlgItemTextW(dlg, IDC_EDIT_RESULT, text);
            return TRUE;
        }

        case IDCANCEL:// Esc
            EndDialog(dlg, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

int WINAPI wWinMain(_In_ HINSTANCE inst, _In_opt_ HINSTANCE, _In_ PWSTR, _In_ int)
{
    DialogBoxW(inst, MAKEINTRESOURCEW(IDD_DATECALC), NULL, DlgProc);
    return 0;
}
