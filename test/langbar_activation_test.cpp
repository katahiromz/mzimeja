#define WINVER 0x0501
#define _WIN32_WINNT 0x0501
#include <windows.h>
#include <msctf.h>
#include <stdio.h>

static const CLSID CLSID_MZimeLangBar =
    {0x64beae6f, 0x67d9, 0x4c0c, {0xa8, 0x0c, 0x51, 0xe7, 0x85, 0xa9, 0x0d, 0x12}};

class RejectingThreadManager : public ITfThreadMgr {
public:
    bool queried;
    RejectingThreadManager() : queried(false) {}
    STDMETHODIMP QueryInterface(REFIID riid, void **object) {
        if (!object)
            return E_POINTER;
        *object = NULL;
        queried = IsEqualIID(riid, IID_ITfLangBarItemMgr) != FALSE;
        return E_NOINTERFACE;
    }
    STDMETHODIMP_(ULONG) AddRef() { return 1; }
    STDMETHODIMP_(ULONG) Release() { return 1; }
    STDMETHODIMP Activate(TfClientId *) { return E_NOTIMPL; }
    STDMETHODIMP Deactivate() { return E_NOTIMPL; }
    STDMETHODIMP CreateDocumentMgr(ITfDocumentMgr **) { return E_NOTIMPL; }
    STDMETHODIMP EnumDocumentMgrs(IEnumTfDocumentMgrs **) { return E_NOTIMPL; }
    STDMETHODIMP GetFocus(ITfDocumentMgr **) { return E_NOTIMPL; }
    STDMETHODIMP SetFocus(ITfDocumentMgr *) { return E_NOTIMPL; }
    STDMETHODIMP AssociateFocus(HWND, ITfDocumentMgr *, ITfDocumentMgr **) { return E_NOTIMPL; }
    STDMETHODIMP IsThreadFocus(BOOL *) { return E_NOTIMPL; }
    STDMETHODIMP GetFunctionProvider(REFCLSID, ITfFunctionProvider **) { return E_NOTIMPL; }
    STDMETHODIMP EnumFunctionProviders(IEnumTfFunctionProviders **) { return E_NOTIMPL; }
    STDMETHODIMP GetGlobalCompartment(ITfCompartmentMgr **) { return E_NOTIMPL; }
};

typedef HRESULT (WINAPI *GetClassObjectProc)(REFCLSID, REFIID, void **);

int wmain(int argc, wchar_t **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Expected the path to mzimeja.ime\n");
        return 1;
    }
    HMODULE module = LoadLibraryW(argv[1]);
    if (!module) {
        fprintf(stderr, "Could not load IME\n");
        return 1;
    }
    GetClassObjectProc getClassObject = reinterpret_cast<GetClassObjectProc>(
        GetProcAddress(module, "DllGetClassObject"));
    IClassFactory *factory = NULL;
    ITfTextInputProcessor *service = NULL;
    HRESULT hr = getClassObject ?
        getClassObject(CLSID_MZimeLangBar, IID_IClassFactory,
                       reinterpret_cast<void **>(&factory)) : E_FAIL;
    if (SUCCEEDED(hr))
        hr = factory->CreateInstance(NULL, IID_ITfTextInputProcessor,
                                     reinterpret_cast<void **>(&service));
    bool ok = SUCCEEDED(hr) && service;
    if (ok) {
        RejectingThreadManager threadManager;
        ok = service->Activate(NULL, 0) == E_INVALIDARG &&
             service->Activate(&threadManager, 0) == E_NOINTERFACE &&
             threadManager.queried && service->Deactivate() == S_OK;
    }
    if (service)
        service->Release();
    if (factory)
        factory->Release();
    FreeLibrary(module);
    if (!ok)
        fprintf(stderr, "TSF activation did not use the supplied thread manager\n");
    return ok ? 0 : 1;
}
