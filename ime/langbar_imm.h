#pragma once

struct ImmLangBar;
struct ITfMenu;
struct ITfLangBarItemButton;

#ifdef __cplusplus
extern "C" {
#endif
ImmLangBar *ImmLangBar_Create(HWND hwnd);
ITfLangBarItemButton *ImmLangBar_CreateItem(HWND hwnd);
HRESULT ImmLangBar_BuildMenu(ITfMenu *menu, BOOL open, DWORD conversion);
void ImmLangBar_Update(ImmLangBar *bar);
void ImmLangBar_Destroy(ImmLangBar *bar);
#ifdef __cplusplus
}
#endif
