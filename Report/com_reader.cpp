// Приём данных от RS-232-ридера магнитных карт в Win32-приложении.
// Параметры порта и формат строки — MagTek Port Powered Swipe Reader, P/N 99875094.
#include <windows.h>
#include <string>

#define WM_CARD_LINE (WM_APP + 1)        // сообщение главному окну: пришла строка от ридера

struct ReaderCtx {
    HANDLE        hPort;                 // открытый COM-порт
    HWND          hwndNotify;            // окно, которому сообщаем о карте
    volatile LONG stop;                  // 1 — потоку пора завершаться
};

HANDLE OpenReaderPort(const wchar_t* portName)           // например L"\\\\.\\COM3"
{
    HANDLE h = CreateFileW(portName, GENERIC_READ | GENERIC_WRITE, 0, NULL,
                           OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) return h;

    DCB dcb = {0};
    dcb.DCBlength = sizeof(dcb);
    GetCommState(h, &dcb);
    dcb.BaudRate    = CBR_9600;          // 9600 бод, 8 бит, без чётности, 1 стоп-бит
    dcb.ByteSize    = 8;
    dcb.Parity      = NOPARITY;
    dcb.StopBits    = ONESTOPBIT;
    dcb.fDtrControl = DTR_CONTROL_ENABLE; // ридер питается от линии DTR
    SetCommState(h, &dcb);

    COMMTIMEOUTS to = {0};               // ReadFile ждёт первый байт не дольше 500 мс
    to.ReadIntervalTimeout         = MAXDWORD;
    to.ReadTotalTimeoutMultiplier  = MAXDWORD;
    to.ReadTotalTimeoutConstant    = 500;
    SetCommTimeouts(h, &to);
    return h;
}

DWORD WINAPI ReaderThread(LPVOID param)
{
    ReaderCtx* ctx = (ReaderCtx*)param;
    std::string line;
    char  ch;
    DWORD got;

    while (!ctx->stop) {
        if (!ReadFile(ctx->hPort, &ch, 1, &got, NULL))
            break;                       // ошибка порта или чтение отменено
        if (got == 0)
            continue;                    // тайм-аут: карты не было, проверяем stop
        if (ch == '\r') {                // <CR> — ридер закончил сообщение
            if (!line.empty())
                PostMessageW(ctx->hwndNotify, WM_CARD_LINE, 0,
                             (LPARAM) new std::string(line));
            line.clear();
        } else {
            line += ch;                  // копим символы до конца сообщения
        }
    }
    return 0;
}

// Корректное завершение при закрытии окна: без TerminateThread.
void StopReader(ReaderCtx* ctx, HANDLE hThread)
{
    InterlockedExchange(&ctx->stop, 1);  // поток увидит флаг не позже чем через 500 мс
    CancelIoEx(ctx->hPort, NULL);        // и сразу снимаем ожидающий ReadFile
    WaitForSingleObject(hThread, INFINITE);
    CloseHandle(hThread);
    CloseHandle(ctx->hPort);
}
