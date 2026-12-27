#pragma once
#define STRICT
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tchar.h>
#include <shlobj.h>
#include "resource.h"

#define WM_APP_DONE     (WM_APP + 1)
#define WM_APP_FILE     (WM_APP + 2)
#define WM_APP_PERCENT  (WM_APP + 3)

struct ThreadData {
    HWND    hDlg;
    HANDLE  hStop;
    int     copied;
    int     existed;
    int     failed;
    BOOL    stopped;
    int     files;
    int     percent;
    BOOL    subfolders;
    TCHAR   src[MAX_PATH];
    TCHAR   dst[MAX_PATH];
};

INT_PTR CALLBACK DlgProc(HWND, UINT, WPARAM, LPARAM);
DWORD WINAPI CopyThread(LPVOID);
LPCTSTR CheckFolders(HWND);
BOOL CopyFolder(ThreadData*, LPCTSTR, LPCTSTR);
DWORD CALLBACK CopyProgress(LARGE_INTEGER, LARGE_INTEGER, LARGE_INTEGER, LARGE_INTEGER,
                            DWORD, DWORD, HANDLE, HANDLE, LPVOID);
