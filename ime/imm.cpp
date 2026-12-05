// imm.cpp --- IME/IMM related
//////////////////////////////////////////////////////////////////////////////

#include "mzimeja.h"
#include "resource.h"

extern "C" {

//////////////////////////////////////////////////////////////////////////////

// ImeInquire - IMEの問合せ時に呼び出される関数。
// IMEのプロパティやUIサーバーのウィンドウクラス名を格納する。
BOOL WINAPI ImeInquire(LPIMEINFO lpIMEInfo, TCHAR *lpszClassName,
                       DWORD dwSystemInfoFlags)
{
    FOOTMARK_FORMAT("(%p, %p, 0x%08lX)\n",
                    lpIMEInfo, lpszClassName, dwSystemInfoFlags);

    TheIME.RecordSystemInfoFlags(dwSystemInfoFlags);
    if (!TheIME.EnsureClassesRegistered())
        FOOTMARK_RETURN_INT(FALSE);

    lpIMEInfo->dwPrivateDataSize = sizeof(UIEXTRA);
    lpIMEInfo->fdwProperty =
        IME_PROP_KBD_CHAR_FIRST |
        //IME_PROP_NEED_ALTKEY | // Altキーが必要
        IME_PROP_UNICODE | // Unicode実装
        IME_PROP_COMPLETE_ON_UNSELECT |
        IME_PROP_AT_CARET; // 変換ウィンドウ（合成文字列／候補などの UI）が「キャレット位置（入力カーソル位置）」に表示されるタイプの IME である
    lpIMEInfo->fdwConversionCaps = IME_CMODE_LANGUAGE | IME_CMODE_FULLSHAPE |
                                   IME_CMODE_ROMAN | IME_CMODE_CHARCODE;
    lpIMEInfo->fdwSentenceCaps = 0;
    lpIMEInfo->fdwUICaps = UI_CAP_2700;

    lpIMEInfo->fdwSCSCaps = 0;
    //lpIMEInfo->fdwSCSCaps = SCS_CAP_COMPSTR | SCS_CAP_MAKEREAD |
    //                        SCS_CAP_SETRECONVERTSTRING;

    lpIMEInfo->fdwSelectCaps = SELECT_CAP_CONVERSION;

    StringCchCopy(lpszClassName, 64, szUIServerClassName);

    FOOTMARK_RETURN_INT(TRUE);
}

// 変換リスト。
DWORD WINAPI ImeConversionList(HIMC hIMC, LPCTSTR lpSource,
                               LPCANDIDATELIST lpCandList, DWORD dwBufLen,
                               UINT uFlags)
{
    FOOTMARK_FORMAT("(%p, %S, %p, 0x%08lX, 0x%08X)\n",
                    hIMC, lpSource, lpCandList, dwBufLen, uFlags);

    FOOTMARK_RETURN_LONG(0);
}

// IME破棄。
BOOL WINAPI ImeDestroy(UINT uForce)
{
    FOOTMARK_FORMAT("(0x%08X)\n", uForce);

    FOOTMARK_RETURN_INT(TRUE);
}

// IME拡張機能。
LRESULT WINAPI ImeEscape(HIMC hIMC, UINT uSubFunc, LPVOID lpData)
{
    LRESULT ret = FALSE;
    FOOTMARK_FORMAT("(%p, %u, %p)\n", hIMC, uSubFunc, lpData);

    switch (uSubFunc) {
    case IME_ESC_QUERY_SUPPORT:
        switch (*(LPUINT)lpData) {
        case IME_ESC_QUERY_SUPPORT:
        case IME_ESC_GETHELPFILENAME:
            ret = TRUE;
            break;

        default:
            ret = FALSE;
            break;
        }
        break;

    case IME_ESC_GETHELPFILENAME:
    {
        std::wstring pathname;
        if (FindLocalFile(pathname, L"README_ja.txt") ||
            FindAppFile(pathname, L"README_ja.txt") ||
            Config_GetSz(L"ReadMeFile", pathname))
        {
            StringCchCopy((TCHAR *)lpData, MAX_PATH, pathname.c_str());
            ret = TRUE;
        }
    }
    break;

    default:
        ret = FALSE;
        break;
    }

    FOOTMARK_RETURN_LPARAM(ret);
}

// IMEのアクティブコンテキストを設定。
BOOL WINAPI ImeSetActiveContext(HIMC hIMC, BOOL fFlag)
{
    FOOTMARK_FORMAT("(%p, %u)\n", hIMC, fFlag);

    TheIME.UpdateIndicIcon(hIMC);

    FOOTMARK_RETURN_INT(TRUE);
}

// IMEに通知。
BOOL WINAPI NotifyIME(HIMC hIMC, DWORD dwAction, DWORD dwIndex, DWORD dwValue)
{
    InputContext *lpIMC;
    BOOL ret = FALSE;
    CandInfo *lpCandInfo;
    CandList *lpCandList;

    FOOTMARK_FORMAT("(%p, 0x%08lX, 0x%08lX, 0x%08lX)\n",
                    hIMC, dwAction, dwIndex, dwValue);

    switch (dwAction) {
    case NI_CONTEXTUPDATED:
        DPRINTA("NI_CONTEXTUPDATED\n");
        switch (dwValue) {
        case IMC_SETOPENSTATUS:
            DPRINTA("IMC_SETOPENSTATUS\n");
            lpIMC = TheIME.LockIMC(hIMC);
            if (lpIMC) {
                if (!lpIMC->fOpen) { // Closed
                    if (lpIMC->HasCompStr()) {
                        lpIMC->MakeResult();
                    }
                }
                TheIME.UnlockIMC(hIMC);
            }
            TheIME.UpdateIndicIcon(hIMC);
            ret = TRUE;
            break;

        case IMC_SETCONVERSIONMODE:
            DPRINTA("IMC_SETCONVERSIONMODE\n");
            break;

        case IMC_SETCOMPOSITIONWINDOW:
            DPRINTA("IMC_SETCOMPOSITIONWINDOW\n");
            break;

        default:
            break;
        }
        break;

    case NI_COMPOSITIONSTR:
        DPRINTA("NI_COMPOSITIONSTR\n");
        switch (dwIndex) {
        case CPS_COMPLETE: // make result
            lpIMC = TheIME.LockIMC(hIMC);
            if (lpIMC) {
                lpIMC->MakeResult();
                TheIME.UnlockIMC(hIMC);
            }
            ret = TRUE;
            break;

        case CPS_CONVERT: // do convert
            lpIMC = TheIME.LockIMC(hIMC);
            if (lpIMC) {
                lpIMC->Convert(FALSE);
                ret = TRUE;
                TheIME.UnlockIMC(hIMC);
            }
            break;

        case CPS_REVERT: // do revert
            lpIMC = TheIME.LockIMC(hIMC);
            if (lpIMC) {
                lpIMC->RevertTextForClause();
                TheIME.UnlockIMC(hIMC);
            }
            ret = TRUE;
            break;

        case CPS_CANCEL: // do cancel
            lpIMC = TheIME.LockIMC(hIMC);
            if (lpIMC) {
                lpIMC->CancelText();
                TheIME.UnlockIMC(hIMC);
            }
            ret = TRUE;
            break;

        default:
            break;
        }
        break;

    case NI_OPENCANDIDATE: // open candidate
        DPRINTA("NI_OPENCANDIDATE\n");
        lpIMC = TheIME.LockIMC(hIMC);
        if (lpIMC) {
            lpIMC->OpenCandidate();
            TheIME.UnlockIMC(hIMC);
        }
        break;

    case NI_CLOSECANDIDATE: // close candidate
        DPRINTA("NI_CLOSECANDIDATE\n");
        lpIMC = TheIME.LockIMC(hIMC);
        if (lpIMC) {
            ret = lpIMC->CloseCandidate();
            TheIME.UnlockIMC(hIMC);
        }
        break;

    case NI_SELECTCANDIDATESTR:
        DPRINTA("NI_SELECTCANDIDATESTR\n");
        lpIMC = TheIME.LockIMC(hIMC);
        if (lpIMC) {
            if (dwIndex == 1) {
                ret = lpIMC->SelectCand(dwValue);
            }
            TheIME.UnlockIMC(hIMC);
        }
        break;

    case NI_CHANGECANDIDATELIST:
        DPRINTA("NI_CHANGECANDIDATELIST\n");
        lpIMC = TheIME.LockIMC(hIMC);
        if (lpIMC) {
            if (dwIndex == 1 && lpIMC->HasCandInfo()) ret = TRUE;
            TheIME.UnlockIMC(hIMC);
        }
        break;

    case NI_SETCANDIDATE_PAGESIZE:
        DPRINTA("NI_SETCANDIDATE_PAGESIZE\n");
        lpIMC = TheIME.LockIMC(hIMC);
        if (lpIMC) {
            if (dwIndex == 1 && lpIMC->HasCandInfo()) {
                lpCandInfo = lpIMC->LockCandInfo();
                if (lpCandInfo) {
                    if (lpCandInfo->dwCount > 0) {
                        CandList *lpCandList = lpCandInfo->GetList(0);
                        lpCandList->dwPageSize = dwValue;
                        TheIME.GenerateMessage(WM_IME_NOTIFY, IMN_CHANGECANDIDATE, 1);
                        ret = TRUE;
                    }
                    lpIMC->UnlockCandInfo();
                }
            }
            TheIME.UnlockIMC(hIMC);
        }
        break;

    case NI_SETCANDIDATE_PAGESTART:
        DPRINTA("NI_SETCANDIDATE_PAGESTART\n");
        lpIMC = TheIME.LockIMC(hIMC);
        if (lpIMC) {
            if (dwIndex == 1 && lpIMC->HasCandInfo()) {
                lpCandInfo = lpIMC->LockCandInfo();
                if (lpCandInfo) {
                    lpCandList = lpCandInfo->GetList(0);
                    if (dwValue < lpCandList->dwCount) {
                        lpCandList->dwPageStart = dwValue;
                        TheIME.GenerateMessage(WM_IME_NOTIFY, IMN_CHANGECANDIDATE, 1);
                        ret = TRUE;
                    }
                    lpIMC->UnlockCandInfo();
                }
            }
            TheIME.UnlockIMC(hIMC);
        }
        break;

    case NI_IMEMENUSELECTED:
        DPRINTA("NI_IMEMENUSELECTED\n");
        ret = TheIME.DoCommand(hIMC, dwIndex);
        break;

    default:
        DPRINTA("NI_(unknown)\n");
        break;
    }

    FOOTMARK_RETURN_INT(ret);
}

// IME選択。
BOOL WINAPI ImeSelect(HIMC hIMC, BOOL fSelect)
{
    FOOTMARK_FORMAT("(%p, %u)\n", hIMC, fSelect);

    if (fSelect && !TheIME.EnsureInitialized())
        FOOTMARK_RETURN_INT(FALSE);

    if (hIMC != NULL) {
        InputContext *lpIMC = TheIME.LockIMC(hIMC);
        if (lpIMC) {
            if (fSelect) {
                lpIMC->Initialize();
            }
            TheIME.UnlockIMC(hIMC);
        }
    }

    if (fSelect)
        TheIME.UpdateIndicIcon(hIMC);

    FOOTMARK_RETURN_INT(TRUE);
}

// 未確定文字列を設定。
BOOL WINAPI ImeSetCompositionString(HIMC hIMC, DWORD dwIndex, LPVOID lpComp,
                                    DWORD dwComp, LPVOID lpRead, DWORD dwRead)
{
    FOOTMARK_FORMAT("(%p, 0x%08lX, %p, 0x%08lX, %p, 0x%08lX)\n",
                    hIMC, dwIndex, lpComp, dwComp, lpRead, dwRead);

    switch (dwIndex) {
    case SCS_QUERYRECONVERTSTRING:
        DPRINTA("SCS_QUERYRECONVERTSTRING\n");
        break;

    case SCS_SETRECONVERTSTRING:
        DPRINTA("SCS_SETRECONVERTSTRING\n");
        break;

    default:
        DPRINTA("SCS_(unknown)\n");
        break;
    }

    FOOTMARK_RETURN_INT(FALSE);
}

// メニュー情報。
struct MYMENUITEM
{
    INT nCommandID;
    INT nStringID;
    BOOL bDisabled;
};
static const MYMENUITEM top_menu_items[] =
{
    {IDM_HIRAGANA, IDM_HIRAGANA, FALSE},
    {IDM_FULL_KATAKANA, IDM_FULL_KATAKANA, FALSE},
    {IDM_FULL_ASCII, IDM_FULL_ASCII, FALSE},
    {IDM_HALF_KATAKANA, IDM_HALF_KATAKANA, FALSE},
    {IDM_HALF_ASCII, IDM_HALF_ASCII, FALSE},
    {-1, -1},
    {IDM_ROMAN_INPUT, IDM_ROMAN_INPUT, FALSE},
    {IDM_KANA_INPUT, IDM_KANA_INPUT, FALSE},
    {-1, -1},
    {IDM_ADD_WORD, IDM_ADD_WORD, TRUE},
    {IDM_RECONVERT, IDM_RECONVERT, TRUE},
    {IDM_IME_PAD, IDM_IME_PAD, FALSE},
    {-1, -1},
    {IDM_PROPERTY, IDM_PROPERTY, TRUE},
    {IDM_ABOUT, IDM_ABOUT, FALSE},
};

// IMEメニュー項目を取得。
DWORD WINAPI ImeGetImeMenuItems(HIMC hIMC, DWORD dwFlags, DWORD dwType,
                                LPIMEMENUITEMINFO lpImeParentMenu,
                                LPIMEMENUITEMINFO lpImeMenu, DWORD dwSize)
{
    FOOTMARK_FORMAT("(%p, 0x%08lX, 0x%08lX, %p, %p, 0x%08lX)\n",
                    hIMC, dwFlags, dwType, lpImeParentMenu, lpImeMenu, dwSize);
    DWORD ret = 0;

    if (lpImeMenu == NULL) {
        if (lpImeParentMenu == NULL) {
            if (dwFlags & IGIMIF_RIGHTMENU)
                ret = _countof(top_menu_items);
        }
        FOOTMARK_RETURN_LONG(ret);
    }

    if (lpImeParentMenu == NULL) {
        if (dwFlags & IGIMIF_RIGHTMENU) {
            LPINPUTCONTEXT context = ImmLockIMC(hIMC);
            if (!context)
                FOOTMARK_RETURN_LONG(0);
            BOOL bOpen = context->fOpen;
            DWORD dwConversion = context->fdwConversion;
            ImmUnlockIMC(hIMC);
            INPUT_MODE imode;
            imode = InputModeFromConversionMode(bOpen, dwConversion);

            size_t count = dwSize / sizeof(IMEMENUITEMINFO);
            if (count > _countof(top_menu_items))
                count = _countof(top_menu_items);
            for (size_t i = 0; i < count; ++i) {
                const MYMENUITEM& item = top_menu_items[i];
                ZeroMemory(&lpImeMenu[i], sizeof(lpImeMenu[i]));
                lpImeMenu[i].cbSize = sizeof(IMEMENUITEMINFO);
                lpImeMenu[i].fState = 0;
                switch (item.nCommandID) {
                case -1:
                    lpImeMenu[i].fType = IMFT_SEPARATOR;
                    break;
                case IDM_HIRAGANA:
                    lpImeMenu[i].fType = IMFT_RADIOCHECK;
                    if (imode == IMODE_FULL_HIRAGANA) {
                        lpImeMenu[i].fState = IMFS_CHECKED;
                    }
                    break;
                case IDM_FULL_KATAKANA:
                    lpImeMenu[i].fType = IMFT_RADIOCHECK;
                    if (imode == IMODE_FULL_KATAKANA) {
                        lpImeMenu[i].fState = IMFS_CHECKED;
                    }
                    break;
                case IDM_FULL_ASCII:
                    lpImeMenu[i].fType = IMFT_RADIOCHECK;
                    if (imode == IMODE_FULL_ASCII) {
                        lpImeMenu[i].fState = IMFS_CHECKED;
                    }
                    break;
                case IDM_HALF_KATAKANA:
                    lpImeMenu[i].fType = IMFT_RADIOCHECK;
                    if (imode == IMODE_HALF_KANA) {
                        lpImeMenu[i].fState = IMFS_CHECKED;
                    }
                    break;
                case IDM_HALF_ASCII:
                    lpImeMenu[i].fType = IMFT_RADIOCHECK;
                    if (imode == IMODE_HALF_ASCII) {
                        lpImeMenu[i].fState = IMFS_CHECKED;
                    }
                    break;
                case IDM_ROMAN_INPUT:
                case IDM_KANA_INPUT:
                    lpImeMenu[i].fType = IMFT_RADIOCHECK;
                    if (dwConversion & IME_CMODE_ROMAN) {
                        if (item.nCommandID == IDM_ROMAN_INPUT) {
                            lpImeMenu[i].fState = IMFS_CHECKED;
                        }
                    } else {
                        if (item.nCommandID == IDM_KANA_INPUT) {
                            lpImeMenu[i].fState = IMFS_CHECKED;
                        }
                    }
                    break;
                default:
                    lpImeMenu[i].fType = 0;
                    break;
                }
                if (item.bDisabled) {
                    lpImeMenu[i].fState |= MFS_GRAYED;
                }
                lpImeMenu[i].wID = item.nCommandID;
                lpImeMenu[i].hbmpChecked = 0;
                lpImeMenu[i].hbmpUnchecked = 0;
                if (item.nStringID != -1) {
                    StringCchCopy(lpImeMenu[i].szString, _countof(lpImeMenu[i].szString), TheIME.LoadSTR(item.nStringID));
                } else {
                    lpImeMenu[i].szString[0] = TEXT('\0');
                }
                lpImeMenu[i].hbmpItem = 0;
            }
            ret = (DWORD)count;
        }
    }

    FOOTMARK_RETURN_LONG(ret);
} // ImeGetImeMenuItems

//////////////////////////////////////////////////////////////////////////////

}  // extern "C"

//////////////////////////////////////////////////////////////////////////////
