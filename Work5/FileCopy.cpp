#include "FileCopy.h"

int WINAPI WinMain(
    _In_ HINSTANCE hInst,
    _In_opt_ HINSTANCE,
    _In_ LPSTR,
    _In_ int
) {
    if (FAILED(CoInitialize(NULL))) return 0;//Component Object Model для SHBrowseForFolder pidl

    INT_PTR ret = DialogBox(hInst, MAKEINTRESOURCE(IDD_MAIN), NULL, DlgProc);

    CoUninitialize();
    return (int)ret;
}

INT_PTR CALLBACK DlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_INITDIALOG:
    {
        HANDLE hStop = CreateEvent(NULL, TRUE, FALSE, NULL);
        if (!hStop) {
            EndDialog(hDlg, 1);
            return TRUE;
        }
        SetWindowLongPtr(hDlg, DWLP_USER, (LONG_PTR)hStop);
        CheckDlgButton(hDlg, IDC_SUBFOLDERS, BST_CHECKED);                                                  //SendMessage(GetDlgItem(hDlg, IDC_SUBFOLDERS), BM_SETCHECK, BST_CHECKED, 0);
        return TRUE;
    }

    case WM_COMMAND:
    {
        HANDLE hStop = (HANDLE)GetWindowLongPtr(hDlg, DWLP_USER);

        switch (LOWORD(wParam)) {
        case IDC_SRC_BROWSE:
        case IDC_DST_BROWSE:
        {
            int edit = IDC_SRC; // Выбираем, в какое поле положить результат 
            if (LOWORD(wParam) == IDC_DST_BROWSE)
                edit = IDC_DST;

            BROWSEINFO bi = { 0 };
            bi.hwndOwner = hDlg;
            bi.lpszTitle = TEXT("Выберите папку");
            bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
            PIDLIST_ABSOLUTE pidl = SHBrowseForFolder(&bi); // &bi передаём адрес структуры - открывается диалог
            if (pidl) {   //Продолжаем, только если выбрали папку pointer to item ID list
                TCHAR path[MAX_PATH];
                if (SHGetPathFromIDList(pidl, path)) //пользователь кликает папку в дереве. Оболочка возвращает pidl
                    SetDlgItemText(hDlg, edit, path);
                CoTaskMemFree(pidl);
            }
            return TRUE;
        }

        case IDC_START:
        {
            LPCTSTR problem = CheckFolders(hDlg);
            if (problem) {
                SetDlgItemText(hDlg, IDC_STATUS, problem);
                return TRUE;
            }

            ResetEvent(hStop);
            SetDlgItemText(hDlg, IDC_PERCENT, TEXT(""));
            EnableWindow(GetDlgItem(hDlg, IDC_START), FALSE);
            EnableWindow(GetDlgItem(hDlg, IDC_STOP), TRUE);

            ThreadData* data = new ThreadData{};
            data->hDlg = hDlg;
            data->hStop = hStop;
            data->percent = -1;
            data->subfolders = (IsDlgButtonChecked(hDlg, IDC_SUBFOLDERS) == BST_CHECKED);
            GetDlgItemText(hDlg, IDC_SRC, data->src, MAX_PATH);
            GetDlgItemText(hDlg, IDC_DST, data->dst, MAX_PATH);

            // Боровской: если копировать в обработчике кнопки, Stop не сработает, пока не обработано это сообщение -> отдельный поток
            HANDLE hThread = CreateThread(NULL, 0, CopyThread, data, 0, NULL);
            if (!hThread) {
                delete data;
                SetDlgItemText(hDlg, IDC_STATUS, TEXT("Не удалось создать поток"));
                EnableWindow(GetDlgItem(hDlg, IDC_START), TRUE);
                EnableWindow(GetDlgItem(hDlg, IDC_STOP), FALSE);
                return TRUE;
            }
            CloseHandle(hThread);
            return TRUE;
        }

        case IDC_STOP:
            SetEvent(hStop);
            EnableWindow(GetDlgItem(hDlg, IDC_STOP), FALSE);
            SetDlgItemText(hDlg, IDC_STATUS, TEXT("Останавливаю..."));
            return TRUE;

        case IDCANCEL:
            if (!IsWindowEnabled(GetDlgItem(hDlg, IDC_START))) {
                SetWindowLongPtr(hDlg, GWLP_USERDATA, 1);
                SetEvent(hStop);
                EnableWindow(GetDlgItem(hDlg, IDC_STOP), FALSE);
                SetDlgItemText(hDlg, IDC_STATUS, TEXT("Останавливаю, окно закроется само..."));
                return TRUE;
            }
            EndDialog(hDlg, 0);
            return TRUE;
        }
        return FALSE;
    }

    case WM_APP_FILE:
    {
        TCHAR text[64];
        wsprintf(text, TEXT("Копирую файл %d"), (int)wParam);
        SetDlgItemText(hDlg, IDC_STATUS, text);
        SetDlgItemText(hDlg, IDC_PERCENT, TEXT(""));
        return TRUE;
    }

    case WM_APP_PERCENT:
    {
        TCHAR text[16];
        wsprintf(text, TEXT("%d %%"), (int)wParam);
        SetDlgItemText(hDlg, IDC_PERCENT, text);
        return TRUE;
    }

    case WM_APP_DONE:
    {
        ThreadData* data = (ThreadData*)lParam;
        TCHAR text[128];
        LPCTSTR head = TEXT("Готово");
        if (data->stopped)
            head = TEXT("Остановлено");
        wsprintf(text, TEXT("%s: скопировано %d, уже были %d, ошибок %d"), head,
            data->copied, data->existed, data->failed);
        SetDlgItemText(hDlg, IDC_STATUS, text);
        delete data;

        EnableWindow(GetDlgItem(hDlg, IDC_START), TRUE);
        EnableWindow(GetDlgItem(hDlg, IDC_STOP), FALSE);
        if (GetWindowLongPtr(hDlg, GWLP_USERDATA))
            EndDialog(hDlg, 0);
        return TRUE;
    }

    case WM_DESTROY:
        CloseHandle((HANDLE)GetWindowLongPtr(hDlg, DWLP_USER));
        return TRUE;
    }
    return FALSE;
}

LPCTSTR CheckFolders(HWND hDlg)
{
    TCHAR src[MAX_PATH], dst[MAX_PATH], fullSrc[MAX_PATH], fullDst[MAX_PATH];
    GetDlgItemText(hDlg, IDC_SRC, src, MAX_PATH);
    GetDlgItemText(hDlg, IDC_DST, dst, MAX_PATH);

    if (src[0] == 0 || dst[0] == 0)
        return TEXT("Укажите обе папки");

    if (!GetFullPathName(src, MAX_PATH, fullSrc, NULL) || !GetFullPathName(dst, MAX_PATH, fullDst, NULL))
        return TEXT("Неверный путь");
    int lenSrc = lstrlen(fullSrc);
    int lenDst = lstrlen(fullDst);
    if (lenSrc > 3 && fullSrc[lenSrc - 1] == '\\') fullSrc[--lenSrc] = 0;
    if (lenDst > 3 && fullDst[lenDst - 1] == '\\') fullDst[--lenDst] = 0;

    DWORD attr = GetFileAttributes(fullSrc);
    if (attr == INVALID_FILE_ATTRIBUTES || !(attr & FILE_ATTRIBUTE_DIRECTORY))
        return TEXT("Папка Source не найдена");
    attr = GetFileAttributes(fullDst);
    if (attr == INVALID_FILE_ATTRIBUTES || !(attr & FILE_ATTRIBUTE_DIRECTORY))
        return TEXT("Папка Destination не найдена");

    if (lstrcmpi(fullSrc, fullDst) == 0)
        return TEXT("Source и Destination - одна и та же папка");

    if (IsDlgButtonChecked(hDlg, IDC_SUBFOLDERS) == BST_CHECKED &&
        lenDst > lenSrc && _tcsnicmp(fullDst, fullSrc, lenSrc) == 0 &&
        (fullDst[lenSrc] == '\\' || fullSrc[lenSrc - 1] == '\\'))
        return TEXT("Destination лежит внутри Source - копия попала бы сама в себя");

    return NULL;
}

DWORD WINAPI CopyThread(LPVOID param)
{
    ThreadData* data = (ThreadData*)param;
    if (!CopyFolder(data, data->src, data->dst))
        data->stopped = TRUE;
    PostMessage(data->hDlg, WM_APP_DONE, 0, (LPARAM)data);
    return 0;
}

BOOL CopyFolder(ThreadData* data, LPCTSTR src, LPCTSTR dst)
{
    HWND hDlg = data->hDlg;
    HANDLE hStop = data->hStop;
    TCHAR from[MAX_PATH], to[MAX_PATH];
    WIN32_FIND_DATA fd;

    if (_sntprintf_s(from, MAX_PATH, _TRUNCATE, TEXT("%s\\*"), src) < 0) {
        data->failed++;
        return TRUE;
    }
    HANDLE hFind = FindFirstFile(from, &fd);
    if (hFind == INVALID_HANDLE_VALUE)
        return TRUE;

    BOOL go = TRUE;
    do {
        if (WaitForSingleObject(hStop, 0) == WAIT_OBJECT_0) {
            go = FALSE;
            break;
        }
        if (lstrcmp(fd.cFileName, TEXT(".")) == 0 || lstrcmp(fd.cFileName, TEXT("..")) == 0)
            continue;

        if (_sntprintf_s(from, MAX_PATH, _TRUNCATE, TEXT("%s\\%s"), src, fd.cFileName) < 0 ||
            _sntprintf_s(to, MAX_PATH, _TRUNCATE, TEXT("%s\\%s"), dst, fd.cFileName) < 0) {
            data->failed++;
            continue;
        }

        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (!data->subfolders)
                continue;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
                continue;
            if (!CreateDirectory(to, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) {
                data->failed++;
                continue;
            }
            // Боровской (16.12): в папке могут быть папки, в них снова файлы - только файлы без папок это частный случай
            if (!CopyFolder(data, from, to)) {
                go = FALSE;
                break;
            }
            continue;
        }

        data->files++;
        data->percent = -1;
        PostMessage(hDlg, WM_APP_FILE, (WPARAM)data->files, 0);

        if (CopyFileEx(from, to, CopyProgress, data, NULL, COPY_FILE_FAIL_IF_EXISTS)) {
            data->copied++;
            continue;
        }
        DWORD err = GetLastError();
        if (err == ERROR_FILE_EXISTS) {
            data->existed++;
            continue;
        }
        DeleteFile(to);   // Боровской: файл, прокопированный частично, удалить
        if (err == ERROR_REQUEST_ABORTED) {
            go = FALSE;
            break;
        }
        data->failed++;
    } while (FindNextFile(hFind, &fd));
    FindClose(hFind);
    return go;
}

DWORD CALLBACK CopyProgress(
    LARGE_INTEGER TotalFileSize,
    LARGE_INTEGER TotalBytesTransferred,
    LARGE_INTEGER,
    LARGE_INTEGER,
    DWORD,
    DWORD,
    HANDLE,
    HANDLE,
    LPVOID lpData
) {
    ThreadData* data = (ThreadData*)lpData;


    if (WaitForSingleObject(data->hStop, 0) == WAIT_OBJECT_0)
        return PROGRESS_CANCEL;//1

    if (TotalFileSize.QuadPart > 0) {
        int percent = (int)(TotalBytesTransferred.QuadPart * 100 / TotalFileSize.QuadPart);
        if (percent != data->percent) {
            data->percent = percent;
            PostMessage(data->hDlg, WM_APP_PERCENT, (WPARAM)percent, 0);
        }
    }
    return 0;//PROGRESS_CONTINUE
}
