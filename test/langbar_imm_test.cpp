#include "../ime/mzimeja.h"
#include <msctf.h>
#include <ctfutb.h>
#include <olectl.h>
#include <stdio.h>
#include "../ime/langbar_compat.h"
#include "../ime/langbar_imm.h"
#include "../ime/resource.h"

extern "C" void PASCAL ShowUIWindows(HWND hwnd, BOOL show);

class TestMenu : public ITfMenu {
public:
    UINT ids[32];
    DWORD flags[32];
    unsigned count;
    unsigned failAt;

    TestMenu() : count(0), failAt(32) {}
    STDMETHODIMP QueryInterface(REFIID, void **object) {
        if (object)
            *object = NULL;
        return E_NOINTERFACE;
    }
    STDMETHODIMP_(ULONG) AddRef() { return 1; }
    STDMETHODIMP_(ULONG) Release() { return 1; }
    STDMETHODIMP AddMenuItem(UINT id, DWORD state, HBITMAP, HBITMAP,
                             const WCHAR *, ULONG, ITfMenu **) {
        if (count == failAt)
            return E_FAIL;
        if (count >= _countof(ids))
            return E_UNEXPECTED;
        ids[count] = id;
        flags[count] = state;
        ++count;
        return S_OK;
    }
};

class TestSink : public ITfLangBarItemSink {
public:
    ULONG refs;
    TestSink() : refs(1) {}
    STDMETHODIMP QueryInterface(REFIID riid, void **object) {
        if (!object)
            return E_POINTER;
        *object = NULL;
        if (!IsEqualIID(riid, IID_ITfLangBarItemSink) &&
            !IsEqualIID(riid, IID_IUnknown))
            return E_NOINTERFACE;
        *object = static_cast<ITfLangBarItemSink *>(this);
        AddRef();
        return S_OK;
    }
    STDMETHODIMP_(ULONG) AddRef() { return ++refs; }
    STDMETHODIMP_(ULONG) Release() { return --refs; }
    STDMETHODIMP OnUpdate(DWORD) { return S_OK; }
};

class VisibilityItem : public ITfLangBarItem {
public:
    DWORD status;
    HRESULT result;
    VisibilityItem() : status(0), result(S_OK) {}
    STDMETHODIMP QueryInterface(REFIID, void **) { return E_NOINTERFACE; }
    STDMETHODIMP_(ULONG) AddRef() { return 1; }
    STDMETHODIMP_(ULONG) Release() { return 1; }
    STDMETHODIMP GetInfo(TF_LANGBARITEMINFO *) { return E_NOTIMPL; }
    STDMETHODIMP GetStatus(DWORD *value) { *value = status; return result; }
    STDMETHODIMP Show(BOOL) { return E_NOTIMPL; }
    STDMETHODIMP GetTooltipString(BSTR *) { return E_NOTIMPL; }
};

class VisibilityManager : public ITfLangBarMgr {
public:
    DWORD flags;
    HRESULT result;
    VisibilityManager() : flags(0), result(S_OK) {}
    STDMETHODIMP QueryInterface(REFIID, void **) { return E_NOINTERFACE; }
    STDMETHODIMP_(ULONG) AddRef() { return 1; }
    STDMETHODIMP_(ULONG) Release() { return 1; }
    STDMETHODIMP AdviseEventSink(ITfLangBarEventSink *, HWND, DWORD, DWORD *) { return E_NOTIMPL; }
    // The method name differs between the Microsoft and MinGW headers.
    STDMETHODIMP UnadviseEventSink(DWORD) { return E_NOTIMPL; }
    STDMETHODIMP UnAdviseEventSink(DWORD) { return E_NOTIMPL; }
    STDMETHODIMP GetThreadMarshalInterface(DWORD, DWORD, REFIID, IUnknown **) { return E_NOTIMPL; }
    STDMETHODIMP GetThreadLangBarItemMgr(DWORD, ITfLangBarItemMgr **, DWORD *) { return E_NOTIMPL; }
    STDMETHODIMP GetInputProcessorProfiles(DWORD, ITfInputProcessorProfiles **, DWORD *) { return E_NOTIMPL; }
    STDMETHODIMP RestoreLastFocus(DWORD *, BOOL) { return E_NOTIMPL; }
    STDMETHODIMP SetModalInput(ITfLangBarEventSink *, DWORD, DWORD) { return E_NOTIMPL; }
    STDMETHODIMP ShowFloating(DWORD) { return E_NOTIMPL; }
    STDMETHODIMP GetShowFloatingStatus(DWORD *value) { *value = flags; return result; }
};

static bool TestVisibility()
{
    VisibilityManager manager;
    VisibilityItem item;
    BOOL visible = FALSE;
    if (ImmLangBar_GetDisplayVisibility(&manager, &item, NULL) != E_POINTER ||
        ImmLangBar_GetDisplayVisibility(NULL, &item, &visible) != S_OK || visible)
        return false;
    const DWORD shown[] = { TF_SFT_SHOWNORMAL, TF_SFT_DOCK, TF_SFT_DESKBAND };
    for (unsigned i = 0; i < _countof(shown); ++i) {
        manager.flags = shown[i];
        if (ImmLangBar_GetDisplayVisibility(&manager, &item, &visible) != S_OK || !visible)
            return false;
    }
    manager.flags = TF_SFT_HIDDEN;
    if (ImmLangBar_GetDisplayVisibility(&manager, &item, &visible) != S_OK || visible)
        return false;
    manager.flags = TF_SFT_MINIMIZED;
    if (ImmLangBar_GetDisplayVisibility(&manager, &item, &visible) != S_OK || visible)
        return false;
    manager.flags = TF_SFT_SHOWNORMAL;
    item.status = TF_LBI_STATUS_HIDDEN;
    if (ImmLangBar_GetDisplayVisibility(&manager, &item, &visible) != S_OK || visible)
        return false;
    item.status = TF_LBI_STATUS_DISABLED;
    if (ImmLangBar_GetDisplayVisibility(&manager, &item, &visible) != S_OK || visible)
        return false;
    item.status = 0;
    manager.result = E_FAIL;
    if (ImmLangBar_GetDisplayVisibility(&manager, &item, &visible) != E_FAIL || visible)
        return false;
    manager.result = S_OK;
    item.result = E_FAIL;
    return ImmLangBar_GetDisplayVisibility(&manager, &item, &visible) == E_FAIL && !visible;
}

static bool TestStatusWindowSuppression()
{
    WNDCLASS wc = {};
    wc.lpfnWndProc = DefWindowProc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.lpszClassName = TEXT("MzimejaLangBarTest");
    wc.cbWndExtra = UIEXTRASIZE;
    if (!RegisterClass(&wc))
        return false;
    HWND server = CreateWindow(wc.lpszClassName, TEXT(""), WS_POPUP,
                               0, 0, 100, 100, NULL, NULL, wc.hInstance, NULL);
    HWND status = CreateWindow(wc.lpszClassName, TEXT(""), WS_POPUP,
                               0, 0, 100, 100, NULL, NULL, wc.hInstance, NULL);
    HWND candidate = CreateWindow(wc.lpszClassName, TEXT(""), WS_POPUP,
                                  0, 0, 100, 100, NULL, NULL, wc.hInstance, NULL);
    HGLOBAL handle = GlobalAlloc(GHND, sizeof(UIEXTRA));
    bool ok = server && status && candidate && handle;
    if (ok) {
        SetUIExtraToServerWnd(server, handle);
        UIEXTRA *extra = LockUIExtra(server);
        if (!extra) {
            ok = false;
        } else {
            extra->hwndStatus = status;
            extra->hwndCand = candidate;
            extra->langBarVisible = TRUE;
            ok = StatusWnd_Create(server, extra) == NULL;
            UnlockUIExtra(server);
            ShowUIWindows(server, TRUE);
            ok = ok && !IsWindowVisible(status) && IsWindowVisible(candidate);
            extra = LockUIExtra(server);
            extra->langBarVisible = FALSE;
            UnlockUIExtra(server);
            ShowUIWindows(server, TRUE);
            ok = ok && IsWindowVisible(status);
            ShowUIWindows(server, FALSE);
            ok = ok && !IsWindowVisible(status) && !IsWindowVisible(candidate);
        }
        SetUIExtraToServerWnd(server, NULL);
    }
    if (handle) GlobalFree(handle);
    if (candidate) DestroyWindow(candidate);
    if (status) DestroyWindow(status);
    if (server) DestroyWindow(server);
    UnregisterClass(wc.lpszClassName, wc.hInstance);
    return ok;
}

int wmain()
{
    TestMenu menu;
    DWORD conversion = IME_CMODE_NATIVE | IME_CMODE_FULLSHAPE | IME_CMODE_ROMAN;
    bool ok = TestVisibility() && TestStatusWindowSuppression() &&
              ImmLangBar_BuildMenu(NULL, TRUE, conversion) == E_POINTER &&
              ImmLangBar_BuildMenu(&menu, TRUE, conversion) == S_OK &&
              menu.count == 15 &&
              menu.ids[0] == IDM_HIRAGANA &&
              (menu.flags[0] & TF_LBMENUF_RADIOCHECKED) &&
              !(menu.flags[1] & TF_LBMENUF_RADIOCHECKED) &&
              (menu.flags[5] & TF_LBMENUF_SEPARATOR) &&
              menu.ids[6] == IDM_ROMAN_INPUT &&
              (menu.flags[6] & TF_LBMENUF_RADIOCHECKED) &&
              (menu.flags[9] & TF_LBMENUF_GRAYED);
    TestMenu closed;
    ok = ok && ImmLangBar_BuildMenu(&closed, FALSE, 0) == S_OK &&
         closed.ids[4] == IDM_HALF_ASCII &&
         (closed.flags[4] & TF_LBMENUF_RADIOCHECKED) &&
         closed.ids[7] == IDM_KANA_INPUT &&
         (closed.flags[7] & TF_LBMENUF_RADIOCHECKED);
    TestMenu failing;
    failing.failAt = 2;
    ok = ok && ImmLangBar_BuildMenu(&failing, TRUE, conversion) == E_FAIL &&
         failing.count == 2;
    ITfLangBarItemButton *item = ImmLangBar_CreateItem(NULL);
    if (!item) {
        fprintf(stderr, "Could not create IMM language bar item\n");
        return 1;
    }
    TF_LANGBARITEMINFO info = {};
    DWORD status = 0;
    ok = ok && item->GetInfo(&info) == S_OK &&
         IsEqualCLSID(info.clsidService, CLSID_NULL) &&
         (info.dwStyle & TF_LBI_STYLE_BTN_MENU) != 0 &&
         item->GetStatus(&status) == S_OK && (status & TF_LBI_STATUS_DISABLED) &&
         !(status & TF_LBI_STATUS_HIDDEN) &&
         item->Show(FALSE) == S_OK && item->GetStatus(&status) == S_OK &&
         (status & TF_LBI_STATUS_HIDDEN) && item->Show(TRUE) == S_OK &&
         item->GetStatus(&status) == S_OK && !(status & TF_LBI_STATUS_HIDDEN) &&
         item->InitMenu(NULL) == E_POINTER && item->InitMenu(&menu) == E_FAIL &&
         item->OnMenuSelect(IDM_HIRAGANA) == E_FAIL &&
         item->OnMenuSelect(0xFFFF) == E_INVALIDARG;
    ITfSource *source = NULL;
    HRESULT sourceHr = item->QueryInterface(IID_ITfSource,
                                             reinterpret_cast<void **>(&source));
    if (SUCCEEDED(sourceHr) && source) {
        TestSink sink;
        DWORD cookie = 0;
        DWORD duplicateCookie = 0;
        HRESULT adviseHr = source->AdviseSink(IID_ITfLangBarItemSink, &sink, &cookie);
        ok = ok && adviseHr == S_OK && cookie != 0 && sink.refs == 2 &&
             source->AdviseSink(IID_ITfLangBarItemSink, &sink, &duplicateCookie) == CONNECT_E_ADVISELIMIT;
        if (SUCCEEDED(adviseHr)) {
            HRESULT unadviseHr = source->UnadviseSink(cookie);
            ok = ok && unadviseHr == S_OK && sink.refs == 1 &&
                 source->UnadviseSink(cookie) == CONNECT_E_NOCONNECTION;
        }
        source->Release();
    } else {
        ok = false;
    }
    item->Release();
    if (!ok)
        fprintf(stderr, "IMM language bar menu conversion failed\n");
    return ok ? 0 : 1;
}
