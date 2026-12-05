#include "../targetver.h"
#include <windows.h>
#include <stdio.h>
#include <wchar.h>

static WCHAR g_source[MAX_PATH], g_destination[MAX_PATH], g_staged[MAX_PATH];
static DWORD g_moveFlags;
static BOOL g_failMove;
static int g_errors;

static BOOL WINAPI TestMoveFileExW(LPCWSTR source, LPCWSTR destination, DWORD flags)
{
    lstrcpynW(g_staged, source, MAX_PATH);
    g_moveFlags = flags;
    if (lstrcmpiW(destination, g_destination) != 0 || g_failMove) {
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    return TRUE;
}

static int WINAPI TestMessageBoxW(HWND, LPCWSTR, LPCWSTR, UINT)
{
    ++g_errors;
    return IDOK;
}

#define MoveFileExW TestMoveFileExW
#define MessageBoxW TestMessageBoxW
#include "../ime_setup/ime_setup.cpp"
#undef MoveFileExW
#undef MessageBoxW

static LPWSTR SourcePath(LPWSTR path)
{
    StringCchCopyW(path, MAX_PATH, g_source);
    return path;
}

static LPWSTR DestinationPath(LPWSTR path)
{
    StringCchCopyW(path, MAX_PATH, g_destination);
    return path;
}

static BOOL WriteContents(LPCWSTR path, const char *contents)
{
    HANDLE file = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE)
        return FALSE;
    DWORD written = 0, length = (DWORD)strlen(contents);
    BOOL result = WriteFile(file, contents, length, &written, NULL) && written == length;
    CloseHandle(file);
    return result;
}

static BOOL HasContents(LPCWSTR path, const char *expected)
{
    HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                              FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE)
        return FALSE;
    char buffer[32] = {};
    DWORD read = 0;
    BOOL result = ReadFile(file, buffer, sizeof(buffer) - 1, &read, NULL) &&
                  strcmp(buffer, expected) == 0;
    CloseHandle(file);
    return result;
}

int wmain()
{
    WCHAR temp[MAX_PATH], directory[MAX_PATH];
    if (!GetTempPathW(MAX_PATH, temp) || !GetTempFileNameW(temp, L"mzt", 0, directory) ||
        !DeleteFileW(directory) || !CreateDirectoryW(directory, NULL))
        return 1;
    BOOL success = SUCCEEDED(StringCchPrintfW(g_source, MAX_PATH, L"%ls\\source.ime", directory)) &&
                   SUCCEEDED(StringCchPrintfW(g_destination, MAX_PATH, L"%ls\\destination.ime", directory)) &&
                   WriteContents(g_source, "new") && WriteContents(g_destination, "old");
    HANDLE lock = CreateFileW(g_destination, GENERIC_READ, FILE_SHARE_READ, NULL,
                              OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    success = success && lock != INVALID_HANDLE_VALUE;
    if (success) {
        success = CopyImeFile(SourcePath, DestinationPath, L"source") &&
                  g_rebootRequired && g_errors == 0 &&
                  g_moveFlags == (MOVEFILE_DELAY_UNTIL_REBOOT | MOVEFILE_REPLACE_EXISTING) &&
                  HasContents(g_staged, "new") && HasContents(g_destination, "old");
    }
    if (g_staged[0])
        DeleteFileW(g_staged);

    g_staged[0] = 0;
    g_rebootRequired = FALSE;
    g_failMove = TRUE;
    if (success) {
        success = !CopyImeFile(SourcePath, DestinationPath, L"source") &&
                  !g_rebootRequired && g_errors == 1 && g_staged[0] &&
                  GetFileAttributesW(g_staged) == INVALID_FILE_ATTRIBUTES;
    }
    if (lock != INVALID_HANDLE_VALUE)
        CloseHandle(lock);

    g_failMove = FALSE;
    if (success) {
        success = CopyImeFile(SourcePath, DestinationPath, L"source") &&
                  !g_rebootRequired && HasContents(g_destination, "new");
    }

    DeleteFileW(g_source);
    DeleteFileW(g_destination);
    RemoveDirectoryW(directory);
    if (!success)
        fprintf(stderr, "IME replacement test failed (error %lu)\n", GetLastError());
    return success ? 0 : 1;
}
