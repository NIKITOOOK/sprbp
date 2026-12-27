#pragma once
#define STRICT
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tchar.h>                  // _stprintf_s - число в строку (как в ПОВС7)

// ----------------- Nастраиваемое -----------------
#define N               10000    // таблица N x N, меняется только перекомпиляцией
/*
Свободно	Максимальное	 N	Ячеек
1 ГБ		~16 000			 256млн
2 ГБ		~23 000	         529МЛН
4 ГБ		~32 000			 1,07 млрд
8 ГБ		~46 000			 2,1 млрд
16 ГБ		~65 000			 4,3 млрд
*/
//-------------------------------------------------

#define IDM_EXIT        199
#define IDM_BY_ROWS     200         // Заполнение: построчно
#define IDM_BY_COLS     201         //             по столбцам
#define IDM_SPIRAL      202         //             по спирали

// Размер ячейки, px: самое длинное число + отступы
#define CELL_PAD_X      12          // добавка к ширине самого длинного числа
#define CELL_PAD_Y      6           // добавка к высоте строки текста
#define TEXT_MARGIN     6           // отступ числа от правого края ячейки

 // Числа в таблице от 1 до N*N. Пока N*N влезает в 32 бита (N <= 65535), хватает DWORD (4 байта),
// иначе нужно 64-битное число (8 байт)
#if N <= 65535
typedef DWORD CELL;// 4 байта, N*N влезает в 32 бита
#else
typedef unsigned __int64 CELL;//8
#endif

 //ЗАГОЛОВОК
//Сколько памяти нужно под таблицу: N указателей на строки + N*N ячеек
#define TABLE_BYTES ((unsigned __int64)N * sizeof(CELL*) + (unsigned __int64)N * N * sizeof(CELL))

// Окно хранит данные, никаких глобальных (методичка)
  //   GWLP_USERDATA   - указатель на таблицу (массив указателей на строки); 0 - таблица не влезла в память
 //   доп. байты окна  - ширина и высота ячейки, px (wc.cbWndExtra)
//   галочки в меню    - режим заполнения (как в Work3-4)
#define WND_CELLW       0 // смещения в доп. байтах окна
#define WND_CELLH       sizeof(LONG_PTR)
#define WND_EXTRA       (2 * sizeof(LONG_PTR))

LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);