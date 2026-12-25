#pragma once

#include <stddef.h>
typedef unsigned int DWORD;
typedef void *HANDLE;
typedef unsigned char BYTE;
extern int MessageBoxW(HANDLE, const wchar_t *, const wchar_t *, DWORD);
extern void ExitProcess(DWORD);
extern DWORD GetFileAttributesW(const wchar_t *);
extern DWORD GetEnvironmentVariableW(const wchar_t *, wchar_t *, DWORD);
extern int CreateDirectoryW(const wchar_t *, HANDLE);
extern int DeleteFileW(const wchar_t *);
extern int MoveFileW(const wchar_t *, const wchar_t *);
extern HANDLE CreateFileW(const wchar_t *, DWORD, DWORD, HANDLE, DWORD, DWORD, HANDLE);
extern DWORD GetFileSize(HANDLE, DWORD *);
extern int ReadFile(HANDLE, HANDLE, DWORD, DWORD *, HANDLE);
extern int WriteFile(HANDLE, const void *, DWORD, DWORD *, HANDLE);
extern int CloseHandle(HANDLE);
extern int FlushFileBuffers(HANDLE);
extern int MultiByteToWideChar(DWORD, DWORD, const char *, int, wchar_t *, int);
extern int RegGetValueW(HANDLE, const wchar_t *, const wchar_t *, DWORD, DWORD *,
    HANDLE, DWORD *);
extern HANDLE CreateMutexW(HANDLE, int, const wchar_t *);
extern DWORD GetLastError(void);
extern int SHGetPathFromIDListW(HANDLE, wchar_t *);
extern HANDLE ShellExecuteW(HANDLE, const wchar_t *, const wchar_t *, const wchar_t *, const wchar_t *, int);
extern HANDLE SHBrowseForFolderW(HANDLE);
extern void CoTaskMemFree(HANDLE);
extern int OleInitialize(HANDLE);
typedef long long INT_PTR;
extern HANDLE GetModuleHandleW(HANDLE);
extern HANDLE CreateWindowExW(DWORD, const wchar_t *, const wchar_t *, DWORD, int,
    int, int, int, HANDLE, HANDLE, HANDLE, HANDLE);
extern INT_PTR DialogBoxIndirectParamW(HANDLE, HANDLE, HANDLE, INT_PTR(*) (HANDLE,
    DWORD, INT_PTR, INT_PTR), INT_PTR);
extern INT_PTR SendMessageW(HANDLE, DWORD, INT_PTR, INT_PTR);
extern int SetWindowTextW(HANDLE, const wchar_t *);
extern int EnableWindow(HANDLE, int);
extern int EndDialog(HANDLE, INT_PTR);
extern int SetWindowPos(HANDLE, HANDLE, int, int, int, int, DWORD);
extern int GetSystemMetrics(int);
extern HANDLE CreateFontW(int, int, int, int, int, DWORD, DWORD, DWORD, DWORD, DWORD,
    DWORD, DWORD, DWORD, const wchar_t *);
extern HANDLE FindFirstFileW(const wchar_t *, HANDLE);
extern int FindNextFileW(HANDLE, HANDLE);
extern int FindClose(HANDLE);
extern int lstrcmpiW(const wchar_t *, const wchar_t *);
extern HANDLE LoadImageW(HANDLE, const wchar_t *, DWORD, int, int, DWORD);
extern int DrawIconEx(HANDLE, int, int, HANDLE, int, int, DWORD, HANDLE, DWORD);
enum {
    WM_DRAWITEM = 43, WM_CTLCOLORDLG = 310, WM_CTLCOLORSTATIC = 312, WM_CTLCOLOREDIT = 307,
    WM_INITDIALOG = 272, WM_CLOSE = 16, WM_COMMAND = 273
};
