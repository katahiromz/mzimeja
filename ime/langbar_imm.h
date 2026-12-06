#pragma once

struct ImmLangBar;
struct ITfMenu;
struct ITfLangBarMgr;
struct ITfLangBarItem;
struct ITfLangBarItemButton;

#ifdef __cplusplus
extern "C" {
#endif
ImmLangBar *ImmLangBar_Create(HWND hwnd);
ITfLangBarItemButton *ImmLangBar_CreateItem(HWND hwnd);
HRESULT ImmLangBar_BuildMenu(ITfMenu *menu, BOOL open, DWORD conversion);
HRESULT ImmLangBar_GetDisplayVisibility(ITfLangBarMgr *manager,
                                        ITfLangBarItem *item, BOOL *visible);
void ImmLangBar_Update(ImmLangBar *bar);
BOOL ImmLangBar_GetVisibility(ImmLangBar *bar, BOOL *visible);
void ImmLangBar_Destroy(ImmLangBar *bar);
#ifdef __cplusplus
}
#endif
