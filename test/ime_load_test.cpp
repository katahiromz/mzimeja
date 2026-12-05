#include "../targetver.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "../ime/immdev.h"
#include "../ime/resource.h"

typedef BOOL (WINAPI *ImeInquireProc)(LPIMEINFO, LPTSTR, DWORD);
typedef BOOL (WINAPI *ImeSelectProc)(HIMC, BOOL);
typedef BOOL (WINAPI *NotifyImeProc)(HIMC, DWORD, DWORD, DWORD);
typedef DWORD (WINAPI *ImeGetImeMenuItemsProc)(HIMC, DWORD, DWORD,
                                                LPIMEMENUITEMINFO,
                                                LPIMEMENUITEMINFO, DWORD);

static bool TestImeMenu(HMODULE module)
{
    ImeGetImeMenuItemsProc getMenu = reinterpret_cast<ImeGetImeMenuItemsProc>(
        GetProcAddress(module, "ImeGetImeMenuItems"));
    NotifyImeProc notify = reinterpret_cast<NotifyImeProc>(
        GetProcAddress(module, "NotifyIME"));
    HIMC context = ImmCreateContext();
    if (!getMenu || !notify || !context) {
        fprintf(stderr, "Could not create an IME menu test context\n");
        if (context)
            ImmDestroyContext(context);
        return false;
    }

    LPINPUTCONTEXT input = ImmLockIMC(context);
    if (!input) {
        fprintf(stderr, "Could not lock an IME menu test context\n");
        ImmDestroyContext(context);
        return false;
    }
    input->fOpen = TRUE;
    input->fdwConversion = IME_CMODE_NATIVE | IME_CMODE_FULLSHAPE | IME_CMODE_ROMAN;
    ImmUnlockIMC(context);

    DWORD total = getMenu(context, IGIMIF_RIGHTMENU, IGIMII_CMODE, NULL, NULL, 0);
    IMEMENUITEMINFO items[2];
    memset(items, 0xA5, sizeof(items));
    DWORD copied = getMenu(context, IGIMIF_RIGHTMENU, IGIMII_CMODE, NULL,
                           items, sizeof(items[0]));
    IMEMENUITEMINFO sentinel;
    memset(&sentinel, 0xA5, sizeof(sentinel));
    BOOL selected = notify(context, NI_IMEMENUSELECTED, IDM_CANCEL, 0);
    BOOL unknown = notify(context, NI_IMEMENUSELECTED, 0xFFFF, 0);
    bool ok = total > 1 && copied == 1 &&
              items[0].cbSize == sizeof(items[0]) &&
              items[0].dwItemData == 0 &&
              items[0].wID == IDM_HIRAGANA &&
              (items[0].fState & IMFS_CHECKED) != 0 &&
              memcmp(&items[1], &sentinel, sizeof(sentinel)) == 0 &&
              selected && !unknown;

    IMEMENUITEMINFO full[32] = {};
    DWORD fullCount = getMenu(context, IGIMIF_RIGHTMENU, IGIMII_CMODE, NULL,
                              full, sizeof(full));
    ok = ok && total <= _countof(full) && fullCount == total &&
         full[6].wID == IDM_ROMAN_INPUT && (full[6].fState & IMFS_CHECKED) != 0 &&
         full[7].wID == IDM_KANA_INPUT && (full[7].fState & IMFS_CHECKED) == 0;
    input = ImmLockIMC(context);
    if (input) {
        input->fOpen = FALSE;
        input->fdwConversion = 0;
        ImmUnlockIMC(context);
        fullCount = getMenu(context, IGIMIF_RIGHTMENU, IGIMII_CMODE, NULL,
                            full, sizeof(full));
        ok = ok && fullCount == total &&
             full[4].wID == IDM_HALF_ASCII && (full[4].fState & IMFS_CHECKED) != 0 &&
             (full[6].fState & IMFS_CHECKED) == 0 && (full[7].fState & IMFS_CHECKED) != 0;
    } else {
        ok = false;
    }
    ok = ok && getMenu(context, IGIMIF_RIGHTMENU, IGIMII_CMODE, NULL,
                       full, sizeof(full[0]) - 1) == 0 &&
         getMenu(NULL, IGIMIF_RIGHTMENU, IGIMII_CMODE, NULL,
                 full, sizeof(full)) == 0;
    if (!ok) {
        fprintf(stderr, "IME menu test: total=%lu copied=%lu cbSize=%lu data=%llu sentinel=%d selected=%d unknown=%d fullCount=%lu\n",
                total, copied, items[0].cbSize,
                (unsigned long long)items[0].dwItemData,
                memcmp(&items[1], &sentinel, sizeof(sentinel)),
                selected, unknown, fullCount);
    }
    ImmDestroyContext(context);
    if (!ok)
        fprintf(stderr, "IME menu buffer or selection test failed\n");
    return ok;
}

struct LoadData {
    const wchar_t *path;
    HMODULE module;
};

static DWORD WINAPI LoadIme(void *parameter)
{
    LoadData *data = static_cast<LoadData *>(parameter);
    data->module = LoadLibraryW(data->path);
    return data->module != NULL;
}

static DWORD WINAPI UnloadIme(void *parameter)
{
    return FreeLibrary(static_cast<HMODULE>(parameter));
}

static DWORD WINAPI InquireIme(void *parameter)
{
    ImeInquireProc inquire = reinterpret_cast<ImeInquireProc>(parameter);
    IMEINFO info = {};
    TCHAR className[64] = {};
    return inquire(&info, className, IME_SYSINFO_WINLOGON) &&
           lstrcmp(className, TEXT("MZIMEUI")) == 0 &&
           (info.fdwProperty & IME_PROP_UNICODE) != 0;
}

static DWORD WINAPI SelectIme(void *parameter)
{
    ImeSelectProc select = reinterpret_cast<ImeSelectProc>(parameter);
    return select(NULL, TRUE);
}

static void WaitForSuccess(HANDLE thread, DWORD timeout, const char *operation)
{
    DWORD result = WaitForSingleObject(thread, timeout);
    DWORD exitCode = 0;
    if (result != WAIT_OBJECT_0 || !GetExitCodeThread(thread, &exitCode) || !exitCode) {
        fprintf(stderr, "%s failed or timed out (%lu)\n", operation, result);
        TerminateProcess(GetCurrentProcess(), 1);
    }
    CloseHandle(thread);
}

int wmain(int argc, wchar_t **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Expected the path to mzimeja.ime\n");
        return 1;
    }

    HANDLE mutex = CreateMutexW(NULL, FALSE, L"BasicDictObject");
    if (!mutex || WaitForSingleObject(mutex, 3000) != WAIT_OBJECT_0)
        return 1;

    LoadData data = { argv[1], NULL };
    HANDLE thread = CreateThread(NULL, 0, LoadIme, &data, 0, NULL);
    if (!thread)
        return 1;
    WaitForSuccess(thread, 3000, "LoadLibrary while dictionary mutex is held");

    const char *exports[] = {
        "ImeConversionList", "ImeConfigure", "ImeDestroy", "ImeEscape",
        "ImeInquire", "ImeProcessKey", "ImeSelect", "ImeSetActiveContext",
        "ImeToAsciiEx", "NotifyIME", "ImeRegisterWord", "ImeUnregisterWord",
        "ImeGetRegisterWordStyle", "ImeEnumRegisterWord",
        "ImeSetCompositionString", "ImeGetImeMenuItems"
    };
    for (size_t i = 0; i < sizeof(exports) / sizeof(exports[0]); ++i) {
        if (!GetProcAddress(data.module, exports[i])) {
            fprintf(stderr, "Missing IME export: %s\n", exports[i]);
            return 1;
        }
    }

    ImeInquireProc inquire = reinterpret_cast<ImeInquireProc>(
        GetProcAddress(data.module, "ImeInquire"));
    ImeSelectProc select = reinterpret_cast<ImeSelectProc>(
        GetProcAddress(data.module, "ImeSelect"));
    if (!inquire || !select)
        return 1;
    thread = CreateThread(NULL, 0, InquireIme,
                          reinterpret_cast<void *>(inquire), 0, NULL);
    if (!thread)
        return 1;
    WaitForSuccess(thread, 3000, "ImeInquire while dictionary mutex is held");
    const TCHAR *uiClasses[] = {
        TEXT("MZIMEUI"), TEXT("MZIMECompStr"), TEXT("MZIMECand"),
        TEXT("MZIMEStatus"), TEXT("MZIMEGuide")
    };
    for (size_t i = 0; i < sizeof(uiClasses) / sizeof(uiClasses[0]); ++i) {
        WNDCLASSEX wcx = {};
        wcx.cbSize = sizeof(wcx);
        if (!GetClassInfoEx((HINSTANCE)data.module, uiClasses[i], &wcx)) {
            fprintf(stderr, "IME UI classes were not registered\n");
            return 1;
        }
    }
    if (!TestImeMenu(data.module))
        return 1;
    ReleaseMutex(mutex);

    HANDLE threads[2];
    for (int i = 0; i < 2; ++i) {
        threads[i] = CreateThread(NULL, 0, SelectIme,
                                  reinterpret_cast<void *>(select), 0, NULL);
        if (!threads[i])
            return 1;
    }
    for (int i = 0; i < 2; ++i)
        WaitForSuccess(threads[i], 30000, "Concurrent ImeSelect");

    HANDLE mapping = OpenFileMappingW(FILE_MAP_READ, FALSE, L"BasicDictObjectFileMapping");
    if (!mapping) {
        fprintf(stderr, "Basic dictionary was not loaded\n");
        return 1;
    }
    CloseHandle(mapping);

    if (WaitForSingleObject(mutex, 3000) != WAIT_OBJECT_0)
        return 1;
    thread = CreateThread(NULL, 0, UnloadIme, data.module, 0, NULL);
    if (!thread)
        return 1;
    WaitForSuccess(thread, 3000, "FreeLibrary while dictionary mutex is held");
    ReleaseMutex(mutex);
    CloseHandle(mutex);
    return 0;
}
