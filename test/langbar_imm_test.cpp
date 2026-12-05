#include "../ime/mzimeja.h"
#include <msctf.h>
#include <olectl.h>
#include <stdio.h>
#include "../ime/langbar_compat.h"
#include "../ime/langbar_imm.h"
#include "../ime/resource.h"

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

int wmain()
{
    TestMenu menu;
    DWORD conversion = IME_CMODE_NATIVE | IME_CMODE_FULLSHAPE | IME_CMODE_ROMAN;
    bool ok = ImmLangBar_BuildMenu(NULL, TRUE, conversion) == E_POINTER &&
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
