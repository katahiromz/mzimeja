#include <windows.h>
#include <msctf.h>
#include <oleauto.h>
#include <olectl.h>
#include <strsafe.h>
#include <new>
#include "langbar_compat.h"

#define MZIME_ARRAY_COUNT(array) (sizeof(array) / sizeof((array)[0]))

namespace {

const CLSID CLSID_MZimeLangBar =
    {0x64beae6f, 0x67d9, 0x4c0c, {0xa8, 0x0c, 0x51, 0xe7, 0x85, 0xa9, 0x0d, 0x12}};
const GUID GUID_MZimeLangBarProfile =
    {0x2040a6d9, 0xf597, 0x4630, {0x8e, 0x3e, 0x18, 0x18, 0x3d, 0x17, 0x7b, 0x32}};
const GUID GUID_MZimeLangBarItem =
    {0xd77d4fd8, 0xce65, 0x4bb0, {0x92, 0xae, 0x76, 0x33, 0xe7, 0x7d, 0x57, 0xc3}};
const IID IID_MZimeLangBarItemButton =
    {0x28c7f1d0, 0xde25, 0x11d2, {0xaf, 0xdd, 0x00, 0x10, 0x5a, 0x27, 0x99, 0xb5}};

HINSTANCE g_instance = NULL;
LONG g_objectCount = 0;
LONG g_lockCount = 0;

HRESULT CreateInstance(REFIID riid, void **object);

class LangBarItem final : public ITfLangBarItemButton, public ITfSource {
public:
    LangBarItem() : m_refCount(1), m_visible(TRUE), m_sink(NULL) {
        InterlockedIncrement(&g_objectCount);
    }

    ~LangBarItem() {
        if (m_sink)
            m_sink->Release();
        InterlockedDecrement(&g_objectCount);
    }

    STDMETHODIMP QueryInterface(REFIID riid, void **object) override {
        if (!object)
            return E_POINTER;
        *object = NULL;
        if (IsEqualIID(riid, IID_IUnknown) ||
            IsEqualIID(riid, IID_ITfLangBarItem) ||
            IsEqualIID(riid, IID_MZimeLangBarItemButton))
        {
            *object = static_cast<ITfLangBarItemButton *>(this);
            AddRef();
            return S_OK;
        }
        if (IsEqualIID(riid, IID_ITfSource)) {
            *object = static_cast<ITfSource *>(this);
            AddRef();
            return S_OK;
        }
        return E_NOINTERFACE;
    }

    STDMETHODIMP_(ULONG) AddRef() override {
        return InterlockedIncrement(&m_refCount);
    }

    STDMETHODIMP_(ULONG) Release() override {
        ULONG count = InterlockedDecrement(&m_refCount);
        if (!count)
            delete this;
        return count;
    }

    STDMETHODIMP GetInfo(TF_LANGBARITEMINFO *info) override {
        if (!info)
            return E_POINTER;
        ZeroMemory(info, sizeof(*info));
        info->clsidService = CLSID_MZimeLangBar;
        info->guidItem = GUID_MZimeLangBarItem;
        info->dwStyle = TF_LBI_STYLE_BTN_BUTTON;
        return StringCchCopyW(info->szDescription, MZIME_ARRAY_COUNT(info->szDescription),
                              L"MZ-IME (IMM bridge pending)");
    }

    STDMETHODIMP GetStatus(DWORD *status) override {
        if (!status)
            return E_POINTER;
        *status = m_visible ? TF_LBI_STATUS_DISABLED : TF_LBI_STATUS_HIDDEN;
        return S_OK;
    }

    STDMETHODIMP Show(BOOL show) override {
        m_visible = show;
        return S_OK;
    }

    STDMETHODIMP GetTooltipString(BSTR *tooltip) override {
        if (!tooltip)
            return E_POINTER;
        *tooltip = SysAllocString(L"The TSF language bar shell is not connected to IMM mode state yet.");
        return *tooltip ? S_OK : E_OUTOFMEMORY;
    }

    STDMETHODIMP OnClick(TfLBIClick, POINT, const RECT *) override {
        return E_NOTIMPL;
    }

    STDMETHODIMP InitMenu(ITfMenu *) override {
        return E_NOTIMPL;
    }

    STDMETHODIMP OnMenuSelect(UINT) override {
        return E_NOTIMPL;
    }

    STDMETHODIMP GetIcon(HICON *icon) override {
        if (!icon)
            return E_POINTER;
        *icon = LoadIconW(NULL, IDI_APPLICATION);
        return *icon ? S_OK : E_FAIL;
    }

    STDMETHODIMP GetText(BSTR *text) override {
        if (!text)
            return E_POINTER;
        *text = SysAllocString(L"MZ-IME");
        return *text ? S_OK : E_OUTOFMEMORY;
    }

    STDMETHODIMP AdviseSink(REFIID riid, IUnknown *sink, DWORD *cookie) override {
        if (!sink || !cookie)
            return E_POINTER;
        *cookie = 0;
        if (!IsEqualIID(riid, IID_ITfLangBarItemSink))
            return CONNECT_E_CANNOTCONNECT;
        if (m_sink)
            return CONNECT_E_ADVISELIMIT;
        HRESULT hr = sink->QueryInterface(IID_ITfLangBarItemSink,
                                          reinterpret_cast<void **>(&m_sink));
        if (SUCCEEDED(hr))
            *cookie = 1;
        return hr;
    }

    STDMETHODIMP UnadviseSink(DWORD cookie) override {
        if (cookie != 1 || !m_sink)
            return CONNECT_E_NOCONNECTION;
        m_sink->Release();
        m_sink = NULL;
        return S_OK;
    }

private:
    LONG m_refCount;
    BOOL m_visible;
    ITfLangBarItemSink *m_sink;
};

class TextService final : public ITfTextInputProcessor {
public:
    TextService() : m_refCount(1), m_item(NULL), m_itemManager(NULL), m_msctf(NULL) {
        InterlockedIncrement(&g_objectCount);
    }

    ~TextService() {
        Deactivate();
        InterlockedDecrement(&g_objectCount);
    }

    STDMETHODIMP QueryInterface(REFIID riid, void **object) override {
        if (!object)
            return E_POINTER;
        *object = NULL;
        if (IsEqualIID(riid, IID_IUnknown) ||
            IsEqualIID(riid, IID_ITfTextInputProcessor))
        {
            *object = static_cast<ITfTextInputProcessor *>(this);
            AddRef();
            return S_OK;
        }
        return E_NOINTERFACE;
    }

    STDMETHODIMP_(ULONG) AddRef() override {
        return InterlockedIncrement(&m_refCount);
    }

    STDMETHODIMP_(ULONG) Release() override {
        ULONG count = InterlockedDecrement(&m_refCount);
        if (!count)
            delete this;
        return count;
    }

    STDMETHODIMP Activate(ITfThreadMgr *, TfClientId) override {
        if (m_itemManager)
            return S_OK;

        m_msctf = LoadLibraryW(L"msctf.dll");
        if (!m_msctf)
            return HRESULT_FROM_WIN32(GetLastError());
        typedef HRESULT (WINAPI *CreateLangBarItemMgrProc)(ITfLangBarItemMgr **);
        CreateLangBarItemMgrProc createManager =
            reinterpret_cast<CreateLangBarItemMgrProc>(
                GetProcAddress(m_msctf, "TF_CreateLangBarItemMgr"));
        if (!createManager) {
            FreeLibrary(m_msctf);
            m_msctf = NULL;
            return HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND);
        }
        HRESULT hr = createManager(&m_itemManager);
        if (FAILED(hr)) {
            FreeLibrary(m_msctf);
            m_msctf = NULL;
            return hr;
        }

        m_item = new (std::nothrow) LangBarItem();
        if (!m_item) {
            m_itemManager->Release();
            m_itemManager = NULL;
            FreeLibrary(m_msctf);
            m_msctf = NULL;
            return E_OUTOFMEMORY;
        }

        hr = m_itemManager->AddItem(m_item);
        if (FAILED(hr)) {
            m_item->Release();
            m_item = NULL;
            m_itemManager->Release();
            m_itemManager = NULL;
            FreeLibrary(m_msctf);
            m_msctf = NULL;
        }
        return hr;
    }

    STDMETHODIMP Deactivate() override {
        HRESULT hr = S_OK;
        if (m_itemManager && m_item)
            hr = m_itemManager->RemoveItem(m_item);
        if (m_item) {
            m_item->Release();
            m_item = NULL;
        }
        if (m_itemManager) {
            m_itemManager->Release();
            m_itemManager = NULL;
        }
        if (m_msctf) {
            FreeLibrary(m_msctf);
            m_msctf = NULL;
        }
        return hr;
    }

private:
    LONG m_refCount;
    LangBarItem *m_item;
    ITfLangBarItemMgr *m_itemManager;
    HMODULE m_msctf;
};

class ClassFactory final : public IClassFactory {
public:
    ClassFactory() : m_refCount(1) {
        InterlockedIncrement(&g_objectCount);
    }

    ~ClassFactory() {
        InterlockedDecrement(&g_objectCount);
    }

    STDMETHODIMP QueryInterface(REFIID riid, void **object) override {
        if (!object)
            return E_POINTER;
        *object = NULL;
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_IClassFactory)) {
            *object = static_cast<IClassFactory *>(this);
            AddRef();
            return S_OK;
        }
        return E_NOINTERFACE;
    }

    STDMETHODIMP_(ULONG) AddRef() override {
        return InterlockedIncrement(&m_refCount);
    }

    STDMETHODIMP_(ULONG) Release() override {
        ULONG count = InterlockedDecrement(&m_refCount);
        if (!count)
            delete this;
        return count;
    }

    STDMETHODIMP CreateInstance(IUnknown *outer, REFIID riid, void **object) override {
        if (outer)
            return CLASS_E_NOAGGREGATION;
        return ::CreateInstance(riid, object);
    }

    STDMETHODIMP LockServer(BOOL lock) override {
        if (lock)
            InterlockedIncrement(&g_lockCount);
        else
            InterlockedDecrement(&g_lockCount);
        return S_OK;
    }

private:
    LONG m_refCount;
};

HRESULT CreateInstance(REFIID riid, void **object) {
    if (!object)
        return E_POINTER;
    *object = NULL;
    TextService *service = new (std::nothrow) TextService();
    if (!service)
        return E_OUTOFMEMORY;
    HRESULT hr = service->QueryInterface(riid, object);
    service->Release();
    return hr;
}

HRESULT WriteRegistryString(HKEY root, const WCHAR *subkey, const WCHAR *name,
                            const WCHAR *value) {
    HKEY key = NULL;
    LSTATUS status = RegCreateKeyExW(root, subkey, 0, NULL, 0, KEY_WRITE, NULL, &key, NULL);
    if (status != ERROR_SUCCESS)
        return HRESULT_FROM_WIN32(status);
    status = RegSetValueExW(key, name, 0, REG_SZ,
                            reinterpret_cast<const BYTE *>(value),
                            static_cast<DWORD>((lstrlenW(value) + 1) * sizeof(WCHAR)));
    RegCloseKey(key);
    return HRESULT_FROM_WIN32(status);
}

HRESULT RegisterComClass() {
    WCHAR clsid[40];
    WCHAR key[96];
    WCHAR module[MAX_PATH];
    StringFromGUID2(CLSID_MZimeLangBar, clsid, MZIME_ARRAY_COUNT(clsid));
    HRESULT hr = StringCchPrintfW(key, MZIME_ARRAY_COUNT(key), L"CLSID\\%s", clsid);
    if (FAILED(hr))
        return hr;
    hr = WriteRegistryString(HKEY_CLASSES_ROOT, key, NULL, L"MZ-IME TSF language bar shell");
    if (FAILED(hr))
        return hr;
    hr = StringCchCatW(key, MZIME_ARRAY_COUNT(key), L"\\InprocServer32");
    if (FAILED(hr))
        return hr;
    if (!GetModuleFileNameW(g_instance, module, MZIME_ARRAY_COUNT(module)))
        return HRESULT_FROM_WIN32(GetLastError());
    hr = WriteRegistryString(HKEY_CLASSES_ROOT, key, NULL, module);
    if (FAILED(hr))
        return hr;
    return WriteRegistryString(HKEY_CLASSES_ROOT, key, L"ThreadingModel", L"Apartment");
}

HRESULT RegisterTextService() {
    ITfInputProcessorProfiles *profiles = NULL;
    ITfCategoryMgr *categories = NULL;
    HRESULT hr = CoCreateInstance(CLSID_TF_InputProcessorProfiles, NULL,
                                  CLSCTX_INPROC_SERVER, IID_ITfInputProcessorProfiles,
                                  reinterpret_cast<void **>(&profiles));
    if (FAILED(hr))
        return hr;

    hr = profiles->Register(CLSID_MZimeLangBar);
    if (hr == TF_E_ALREADY_EXISTS)
        hr = S_OK;
    if (SUCCEEDED(hr)) {
        WCHAR module[MAX_PATH];
        DWORD length = GetModuleFileNameW(g_instance, module, MZIME_ARRAY_COUNT(module));
        if (!length)
            hr = HRESULT_FROM_WIN32(GetLastError());
        else if (length >= MZIME_ARRAY_COUNT(module))
            hr = HRESULT_FROM_WIN32(ERROR_INSUFFICIENT_BUFFER);
        else
            hr = profiles->AddLanguageProfile(CLSID_MZimeLangBar, 0x0411,
                                               GUID_MZimeLangBarProfile,
                                               L"MZ-IME language bar shell",
                                               static_cast<ULONG>(lstrlenW(L"MZ-IME language bar shell")),
                                               module, length, 0);
        if (hr == TF_E_ALREADY_EXISTS)
            hr = S_OK;
    }
    if (SUCCEEDED(hr)) {
        hr = CoCreateInstance(CLSID_TF_CategoryMgr, NULL, CLSCTX_INPROC_SERVER,
                              IID_ITfCategoryMgr,
                              reinterpret_cast<void **>(&categories));
        if (SUCCEEDED(hr))
            hr = categories->RegisterCategory(CLSID_MZimeLangBar,
                                               GUID_TFCAT_TIP_KEYBOARD,
                                               CLSID_MZimeLangBar);
        if (hr == TF_E_ALREADY_EXISTS)
            hr = S_OK;
    }

    if (categories)
        categories->Release();
    profiles->Release();
    return hr;
}

HRESULT UnregisterTextService() {
    ITfInputProcessorProfiles *profiles = NULL;
    ITfCategoryMgr *categories = NULL;
    HRESULT result = CoCreateInstance(CLSID_TF_InputProcessorProfiles, NULL,
                                      CLSCTX_INPROC_SERVER, IID_ITfInputProcessorProfiles,
                                      reinterpret_cast<void **>(&profiles));
    if (SUCCEEDED(result)) {
        HRESULT hr = profiles->RemoveLanguageProfile(CLSID_MZimeLangBar, 0x0411,
                                                     GUID_MZimeLangBarProfile);
        if (FAILED(hr) && hr != TF_E_DISCONNECTED)
            result = hr;
        hr = profiles->Unregister(CLSID_MZimeLangBar);
        if (FAILED(hr) && hr != TF_E_DISCONNECTED)
            result = hr;
        profiles->Release();
    }

    HRESULT hr = CoCreateInstance(CLSID_TF_CategoryMgr, NULL, CLSCTX_INPROC_SERVER,
                                  IID_ITfCategoryMgr,
                                  reinterpret_cast<void **>(&categories));
    if (SUCCEEDED(hr)) {
        hr = categories->UnregisterCategory(CLSID_MZimeLangBar,
                                             GUID_TFCAT_TIP_KEYBOARD,
                                             CLSID_MZimeLangBar);
        if (FAILED(hr) && hr != TF_E_DISCONNECTED)
            result = hr;
        categories->Release();
    } else if (SUCCEEDED(result)) {
        result = hr;
    }
    return result;
}

HRESULT DeleteComClass() {
    WCHAR clsid[40];
    WCHAR key[96];
    StringFromGUID2(CLSID_MZimeLangBar, clsid, MZIME_ARRAY_COUNT(clsid));
    HRESULT hr = StringCchPrintfW(key, MZIME_ARRAY_COUNT(key),
                                  L"CLSID\\%s\\InprocServer32", clsid);
    if (FAILED(hr))
        return hr;
    LSTATUS status = RegDeleteKeyW(HKEY_CLASSES_ROOT, key);
    if (status != ERROR_SUCCESS && status != ERROR_FILE_NOT_FOUND)
        return HRESULT_FROM_WIN32(status);
    hr = StringCchPrintfW(key, MZIME_ARRAY_COUNT(key), L"CLSID\\%s", clsid);
    if (FAILED(hr))
        return hr;
    status = RegDeleteKeyW(HKEY_CLASSES_ROOT, key);
    if (status != ERROR_SUCCESS && status != ERROR_FILE_NOT_FOUND)
        return HRESULT_FROM_WIN32(status);
    return S_OK;
}

HRESULT BeginRegistration(BOOL *uninitialize) {
    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    *uninitialize = SUCCEEDED(hr);
    return hr == RPC_E_CHANGED_MODE ? S_OK : hr;
}

} // namespace

void MzImeLangBarSetInstance(HINSTANCE instance) {
    g_instance = instance;
}

extern "C" HRESULT WINAPI DllCanUnloadNow() {
    return (g_objectCount == 0 && g_lockCount == 0) ? S_OK : S_FALSE;
}

extern "C" HRESULT WINAPI
DllGetClassObject(REFCLSID clsid, REFIID riid, void **object) {
    if (!IsEqualCLSID(clsid, CLSID_MZimeLangBar))
        return CLASS_E_CLASSNOTAVAILABLE;
    ClassFactory *factory = new (std::nothrow) ClassFactory();
    if (!factory)
        return E_OUTOFMEMORY;
    HRESULT hr = factory->QueryInterface(riid, object);
    factory->Release();
    return hr;
}

extern "C" HRESULT WINAPI DllRegisterServer() {
    BOOL uninitialize = FALSE;
    HRESULT hr = BeginRegistration(&uninitialize);
    if (FAILED(hr))
        return hr;
    hr = RegisterComClass();
    if (SUCCEEDED(hr)) {
        hr = RegisterTextService();
        if (FAILED(hr)) {
            UnregisterTextService();
            DeleteComClass();
        }
    } else {
        DeleteComClass();
    }
    if (uninitialize)
        CoUninitialize();
    return hr;
}

extern "C" HRESULT WINAPI DllUnregisterServer() {
    BOOL uninitialize = FALSE;
    HRESULT hr = BeginRegistration(&uninitialize);
    if (FAILED(hr))
        return hr;
    hr = UnregisterTextService();
    HRESULT classHr = DeleteComClass();
    if (SUCCEEDED(hr))
        hr = classHr;
    if (uninitialize)
        CoUninitialize();
    return hr;
}
