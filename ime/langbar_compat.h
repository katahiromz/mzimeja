#pragma once

#include <msctf.h>

#ifndef TF_LBI_STYLE_BTN_BUTTON
#define TF_LBI_STYLE_BTN_BUTTON 0x00010000
#endif

#ifndef TF_LBI_STATUS_HIDDEN
#define TF_LBI_STATUS_HIDDEN 0x00000001
#endif

#ifndef TF_LBI_STATUS_DISABLED
#define TF_LBI_STATUS_DISABLED 0x00000002
#endif

#ifndef __ITfLangBarItemButton_INTERFACE_DEFINED__
struct ITfMenu;

typedef enum TfLBIClick {
    TF_LBI_CLK_RIGHT = 1,
    TF_LBI_CLK_LEFT = 2
} TfLBIClick;

MIDL_INTERFACE("28c7f1d0-de25-11d2-afdd-00105a2799b5")
ITfLangBarItemButton : public ITfLangBarItem {
    virtual HRESULT STDMETHODCALLTYPE OnClick(TfLBIClick click, POINT point,
                                               const RECT *area) = 0;
    virtual HRESULT STDMETHODCALLTYPE InitMenu(ITfMenu *menu) = 0;
    virtual HRESULT STDMETHODCALLTYPE OnMenuSelect(UINT id) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetIcon(HICON *icon) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetText(BSTR *text) = 0;
};
#endif
