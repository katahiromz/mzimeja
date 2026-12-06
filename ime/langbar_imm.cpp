#include "mzimeja.h"
#include <msctf.h>
#include <ctfutb.h>
#include <oleauto.h>
#include <olectl.h>
#include <new>
#include "langbar_compat.h"
#include "menu.h"
#include "resource.h"
#include "langbar_imm.h"

void MzImeLangBarAddObject();
void MzImeLangBarReleaseObject();

namespace {

const GUID kItemGuid =
    {0x475beb79, 0x7522, 0x40b8, {0xa8, 0xeb, 0x16, 0x21, 0x9d, 0xa2, 0x26, 0x45}};
const IID kItemButtonIID =
    {0x28c7f1d0, 0xde25, 0x11d2, {0xaf, 0xdd, 0x00, 0x10, 0x5a, 0x27, 0x99, 0xb5}};

class ImmLangBarItem : public ITfLangBarItemButton, public ITfSource {
public:
    explicit ImmLangBarItem(HWND hwnd) : refs_(1), hwnd_(hwnd), visible_(TRUE), sink_(NULL) {
        MzImeLangBarAddObject();
    }

    ~ImmLangBarItem() {
        if (sink_)
            sink_->Release();
        MzImeLangBarReleaseObject();
    }

    STDMETHODIMP QueryInterface(REFIID riid, void **object) {
        if (!object)
            return E_POINTER;
        *object = NULL;
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_ITfLangBarItem) ||
            IsEqualIID(riid, kItemButtonIID))
            *object = static_cast<ITfLangBarItemButton *>(this);
        else if (IsEqualIID(riid, IID_ITfSource))
            *object = static_cast<ITfSource *>(this);
        else
            return E_NOINTERFACE;
        AddRef();
        return S_OK;
    }

    STDMETHODIMP_(ULONG) AddRef() { return InterlockedIncrement(&refs_); }
    STDMETHODIMP_(ULONG) Release() {
        ULONG refs = InterlockedDecrement(&refs_);
        if (!refs)
            delete this;
        return refs;
    }

    STDMETHODIMP GetInfo(TF_LANGBARITEMINFO *info) {
        if (!info)
            return E_POINTER;
        ZeroMemory(info, sizeof(*info));
        info->clsidService = CLSID_NULL;
        info->guidItem = kItemGuid;
        info->dwStyle = TF_LBI_STYLE_BTN_MENU;
        return StringCchCopyW(info->szDescription, _countof(info->szDescription), L"MZ-IME");
    }

    STDMETHODIMP GetStatus(DWORD *status) {
        if (!status)
            return E_POINTER;
        *status = (visible_ ? 0 : TF_LBI_STATUS_HIDDEN) |
                  (Context() ? 0 : TF_LBI_STATUS_DISABLED);
        return S_OK;
    }

    STDMETHODIMP Show(BOOL visible) {
        visible_ = visible;
        return S_OK;
    }
    STDMETHODIMP GetTooltipString(BSTR *text) { return AllocateText(text); }
    STDMETHODIMP GetText(BSTR *text) { return AllocateText(text); }
    STDMETHODIMP OnClick(TfLBIClick, POINT, const RECT *) { return S_OK; }

    STDMETHODIMP InitMenu(ITfMenu *menu) {
        if (!menu)
            return E_POINTER;
        HIMC context = Context();
        if (!context)
            return E_FAIL;
        LPINPUTCONTEXT imc = ImmLockIMC(context);
        if (!imc)
            return E_FAIL;
        BOOL open = imc->fOpen;
        DWORD conversion = imc->fdwConversion;
        ImmUnlockIMC(context);

        return ImmLangBar_BuildMenu(menu, open, conversion);
    }

    STDMETHODIMP OnMenuSelect(UINT id) {
        switch (id) {
        case IDM_HIRAGANA: case IDM_FULL_KATAKANA: case IDM_FULL_ASCII:
        case IDM_HALF_KATAKANA: case IDM_HALF_ASCII: case IDM_ROMAN_INPUT:
        case IDM_KANA_INPUT: case IDM_IME_PAD: case IDM_ABOUT:
            break;
        default:
            return E_INVALIDARG;
        }
        HIMC context = Context();
        return context && TheIME.DoCommand(context, id) ? S_OK : E_FAIL;
    }

    STDMETHODIMP GetIcon(HICON *icon) {
        if (!icon)
            return E_POINTER;
        *icon = NULL;
        HIMC context = Context();
        if (!context)
            return S_OK;
        LPINPUTCONTEXT imc = ImmLockIMC(context);
        if (!imc)
            return E_FAIL;
        INPUT_MODE mode = InputModeFromConversionMode(imc->fOpen, imc->fdwConversion);
        ImmUnlockIMC(context);
        static const WCHAR *names[] = {
            L"MODE0ICON", L"MODE1ICON", L"MODE2ICON", L"MODE3ICON", L"MODE4ICON"
        };
        if (mode < IMODE_FULL_HIRAGANA || mode > IMODE_HALF_ASCII)
            return E_FAIL;
        *icon = static_cast<HICON>(LoadImageW(TheIME.m_hInst, names[mode], IMAGE_ICON,
                                              GetSystemMetrics(SM_CXSMICON),
                                              GetSystemMetrics(SM_CYSMICON), 0));
        return *icon ? S_OK : E_FAIL;
    }

    STDMETHODIMP AdviseSink(REFIID riid, IUnknown *sink, DWORD *cookie) {
        if (!sink || !cookie)
            return E_POINTER;
        *cookie = 0;
        if (!IsEqualIID(riid, IID_ITfLangBarItemSink))
            return CONNECT_E_CANNOTCONNECT;
        if (sink_)
            return CONNECT_E_ADVISELIMIT;
        HRESULT hr = sink->QueryInterface(IID_ITfLangBarItemSink,
                                           reinterpret_cast<void **>(&sink_));
        if (SUCCEEDED(hr))
            *cookie = 1;
        return hr;
    }

    STDMETHODIMP UnadviseSink(DWORD cookie) {
        if (cookie != 1 || !sink_)
            return CONNECT_E_NOCONNECTION;
        ITfLangBarItemSink *sink = sink_;
        sink_ = NULL;
        sink->Release();
        return S_OK;
    }

    void Detach() { hwnd_ = NULL; }
    void Update() {
        ITfLangBarItemSink *sink = sink_;
        if (sink) {
            sink->AddRef();
            HRESULT hr = sink->OnUpdate(TF_LBI_ICON | TF_LBI_STATUS);
            if (FAILED(hr))
                DPRINTA("Language bar update failed: 0x%08lX\n", hr);
            sink->Release();
        }
    }

private:
    HIMC Context() const {
        if (!hwnd_ || !IsWindow(hwnd_))
            return NULL;
        return reinterpret_cast<HIMC>(GetWindowLongPtr(hwnd_, IMMGWLP_IMC));
    }

    static HRESULT AllocateText(BSTR *text) {
        if (!text)
            return E_POINTER;
        *text = SysAllocString(L"MZ-IME");
        return *text ? S_OK : E_OUTOFMEMORY;
    }

    LONG refs_;
    HWND hwnd_;
    BOOL visible_;
    ITfLangBarItemSink *sink_;
};

} // namespace

extern "C" ITfLangBarItemButton *ImmLangBar_CreateItem(HWND hwnd)
{
    return new (std::nothrow) ImmLangBarItem(hwnd);
}

extern "C" HRESULT ImmLangBar_BuildMenu(ITfMenu *menu, BOOL open, DWORD conversion)
{
    if (!menu)
        return E_POINTER;
    IMEMENUITEMINFO items[32];
    DWORD count = BuildImeMenuItems(open, conversion, items, sizeof(items));
    for (DWORD i = 0; i < count; ++i) {
        DWORD flags = 0;
        if (items[i].fType & IMFT_SEPARATOR)
            flags |= TF_LBMENUF_SEPARATOR;
        if (items[i].fState & IMFS_CHECKED)
            flags |= (items[i].fType & IMFT_RADIOCHECK) ?
                     TF_LBMENUF_RADIOCHECKED : TF_LBMENUF_CHECKED;
        if (items[i].fState & MFS_GRAYED)
            flags |= TF_LBMENUF_GRAYED;
        HRESULT hr = menu->AddMenuItem(items[i].wID, flags, NULL, NULL,
                                       items[i].szString,
                                       lstrlenW(items[i].szString), NULL);
        if (FAILED(hr))
            return hr;
    }
    return S_OK;
}

struct ImmLangBar {
    HMODULE module;
    ITfLangBarItemMgr *manager;
    ITfLangBarMgr *displayManager;
    ImmLangBarItem *item;
    bool uninitialize;
    bool added;
    bool updating;
    bool destroyPending;
    ImmLangBar() : module(NULL), manager(NULL), displayManager(NULL), item(NULL), uninitialize(false),
                   added(false), updating(false), destroyPending(false) {}
};

extern "C" ImmLangBar *ImmLangBar_Create(HWND hwnd)
{
    ImmLangBar *bar = new (std::nothrow) ImmLangBar;
    if (!bar)
        return NULL;
    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (SUCCEEDED(hr))
        bar->uninitialize = true;
    else {
        DPRINTA("Language bar COM initialization failed: 0x%08lX\n", hr);
        ImmLangBar_Destroy(bar);
        return NULL;
    }

    WCHAR path[MAX_PATH];
    UINT length = GetSystemDirectoryW(path, _countof(path));
    if (!length || length >= _countof(path) ||
        FAILED(StringCchCatW(path, _countof(path), L"\\msctf.dll")) ||
        !(bar->module = LoadLibraryW(path))) {
        DPRINTA("TSF is unavailable: %lu\n", GetLastError());
        ImmLangBar_Destroy(bar);
        return NULL;
    }
    typedef HRESULT (WINAPI *CreateManager)(ITfLangBarItemMgr **);
    CreateManager create = reinterpret_cast<CreateManager>(
        GetProcAddress(bar->module, "TF_CreateLangBarItemMgr"));
    hr = create ? create(&bar->manager) : HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND);
    if (SUCCEEDED(hr) && bar->manager) {
        bar->item = static_cast<ImmLangBarItem *>(ImmLangBar_CreateItem(hwnd));
        hr = bar->item ? bar->manager->AddItem(bar->item) : E_OUTOFMEMORY;
        bar->added = SUCCEEDED(hr);
    } else if (SUCCEEDED(hr)) {
        hr = E_FAIL;
    }
    if (FAILED(hr)) {
        DPRINTA("Language bar initialization failed: 0x%08lX\n", hr);
        ImmLangBar_Destroy(bar);
        return NULL;
    }
    typedef HRESULT (WINAPI *CreateDisplayManager)(ITfLangBarMgr **);
    CreateDisplayManager createDisplay = reinterpret_cast<CreateDisplayManager>(
        GetProcAddress(bar->module, "TF_CreateLangBarMgr"));
    hr = createDisplay ? createDisplay(&bar->displayManager) :
                         HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND);
    if (FAILED(hr) || !bar->displayManager)
        DPRINTA("Language bar display status unavailable: 0x%08lX\n", hr);
    return bar;
}

extern "C" HRESULT ImmLangBar_GetDisplayVisibility(ITfLangBarMgr *manager,
                                                    ITfLangBarItem *item, BOOL *visible)
{
    if (!visible)
        return E_POINTER;
    *visible = FALSE;
    if (!manager || !item)
        return S_OK;
    DWORD itemStatus = 0;
    HRESULT hr = item->GetStatus(&itemStatus);
    if (FAILED(hr) || (itemStatus & (TF_LBI_STATUS_HIDDEN | TF_LBI_STATUS_DISABLED)))
        return hr;
    DWORD flags = 0;
    hr = manager->GetShowFloatingStatus(&flags);
    if (SUCCEEDED(hr))
        *visible = (flags & (TF_SFT_SHOWNORMAL | TF_SFT_DOCK | TF_SFT_DESKBAND)) != 0;
    return hr;
}

extern "C" BOOL ImmLangBar_GetVisibility(ImmLangBar *bar, BOOL *visible)
{
    if (!visible)
        return FALSE;
    *visible = FALSE;
    if (!bar)
        return TRUE;
    if (bar->updating)
        return FALSE;
    bar->updating = true;
    HRESULT hr = ImmLangBar_GetDisplayVisibility(bar->displayManager, bar->item, visible);
    if (FAILED(hr))
        DPRINTA("Language bar display status failed: 0x%08lX\n", hr);
    bar->updating = false;
    if (bar->destroyPending)
        ImmLangBar_Destroy(bar);
    return TRUE;
}

extern "C" void ImmLangBar_Update(ImmLangBar *bar)
{
    if (bar && bar->item && !bar->updating) {
        bar->updating = true;
        ImmLangBarItem *item = bar->item;
        item->AddRef();
        item->Update();
        item->Release();
        bar->updating = false;
        if (bar->destroyPending)
            ImmLangBar_Destroy(bar);
    }
}

extern "C" void ImmLangBar_Destroy(ImmLangBar *bar)
{
    if (!bar)
        return;
    if (bar->updating) {
        bar->item->Detach();
        bar->destroyPending = true;
        return;
    }
    if (bar->item) {
        bar->item->Detach();
        if (bar->manager && bar->added) {
            HRESULT hr = bar->manager->RemoveItem(bar->item);
            if (FAILED(hr))
                DPRINTA("Language bar removal failed: 0x%08lX\n", hr);
        }
        bar->item->Release();
    }
    if (bar->manager)
        bar->manager->Release();
    if (bar->displayManager)
        bar->displayManager->Release();
    if (bar->module)
        FreeLibrary(bar->module);
    if (bar->uninitialize)
        CoUninitialize();
    delete bar;
}
