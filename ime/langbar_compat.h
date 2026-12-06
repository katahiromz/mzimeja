#pragma once

#include <msctf.h>

#ifndef TF_SFT_SHOWNORMAL
#define TF_SFT_SHOWNORMAL 0x00000001
#define TF_SFT_DOCK 0x00000002
#define TF_SFT_MINIMIZED 0x00000004
#define TF_SFT_HIDDEN 0x00000008
#define TF_SFT_DESKBAND 0x00000800
#endif

#ifndef TF_LBI_STYLE_BTN_BUTTON
#define TF_LBI_STYLE_BTN_BUTTON 0x00010000
#endif

#ifndef TF_LBI_STYLE_BTN_MENU
#define TF_LBI_STYLE_BTN_MENU 0x00020000
#endif

#ifndef TF_LBI_ICON
#define TF_LBI_ICON 0x00000001
#endif

#ifndef TF_LBI_STATUS
#define TF_LBI_STATUS 0x00010000
#endif

#ifndef TF_LBMENUF_CHECKED
#define TF_LBMENUF_CHECKED 0x01
#define TF_LBMENUF_SEPARATOR 0x04
#define TF_LBMENUF_RADIOCHECKED 0x08
#define TF_LBMENUF_GRAYED 0x10
#endif

#ifndef TF_LBI_STATUS_HIDDEN
#define TF_LBI_STATUS_HIDDEN 0x00000001
#endif

#ifndef __ITfMenu_INTERFACE_DEFINED__
#define __ITfMenu_INTERFACE_DEFINED__
MIDL_INTERFACE("6f8a98e4-aaa0-4f15-8c5b-07e0df0a3dd8")
ITfMenu : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE AddMenuItem(UINT id, DWORD flags,
        HBITMAP bitmap, HBITMAP mask, const WCHAR *text, ULONG length,
        ITfMenu **submenu) = 0;
};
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
