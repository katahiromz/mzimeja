// uicand.cpp --- mzimeja candidate window UI
// 候補ウィンドウ。
//////////////////////////////////////////////////////////////////////////////

#include "mzimeja.h"
#include "candidate_position.h"

// 寸法。
#define CX_HEADER 32
#define CX_BORDER ::GetSystemMetrics(SM_CXBORDER)
#define CY_BORDER ::GetSystemMetrics(SM_CYBORDER)

extern "C" {

//////////////////////////////////////////////////////////////////////////////

// 候補ウィンドウの当たり判定。
DWORD CandWnd_HitTest(HWND hWnd, POINT pt, InputContext *lpIMC)
{
    DWORD ret = 0xFFFFFFFF;
    int height = ::GetSystemMetrics(SM_CYEDGE);
    HDC hDC = ::CreateCompatibleDC(NULL);
    ASSERT(hDC != NULL);
    HFONT hFont = (HFONT)::GetWindowLongPtr(hWnd, FIGWLP_FONT);
    HFONT hOldFont = (HFONT)::SelectObject(hDC, hFont);
    CandInfo *lpCandInfo = lpIMC->LockCandInfo(); // 候補情報をロックする。
    ASSERT(lpCandInfo != NULL);
    if (lpCandInfo) {
        if (lpCandInfo->dwCount > 0) { // 候補があれば
            CANDINFOEXTRA *pExtra = lpCandInfo->GetExtra(); // 余剰情報を取得。
            DWORD iList = 0;
            if (pExtra) iList = pExtra->iClause;
            CandList *lpCandList = lpCandInfo->GetList(iList);
            DWORD i, end = lpCandList->GetPageEnd();
            for (i = lpCandList->dwPageStart; i < end; ++i) {
                WCHAR *psz = lpCandList->GetCandString(i);
                SIZE siz;
                ::GetTextExtentPoint32W(hDC, psz, ::lstrlenW(psz), &siz);
                INT cy = siz.cy + CY_BORDER * 2;
                if (height <= pt.y && pt.y < height + cy) {
                    ret = i - lpCandList->dwPageStart;
                    break;
                }
                height += cy;
            }
        }
        lpIMC->UnlockCandInfo();
    }
    ::SelectObject(hDC, hOldFont);
    ::DeleteDC(hDC);
    return ret;
}

// 候補ウィンドウがクリックされた。
void CandWnd_OnClick(HWND hWnd)
{
    POINT pt;
    ::GetCursorPos(&pt);
    ::ScreenToClient(hWnd, &pt);

    DWORD dwSelection = 0xFFFFFFFF;
    HWND hSvrWnd = (HWND) ::GetWindowLongPtr(hWnd, FIGWLP_SERVERWND);
    HIMC hIMC = (HIMC) ::GetWindowLongPtr(hSvrWnd, IMMGWLP_IMC);
    if (hIMC) {
        InputContext *lpIMC = TheIME.LockIMC(hIMC);
        if (lpIMC) {
            dwSelection = CandWnd_HitTest(hWnd, pt, lpIMC);
            if (dwSelection != 0xFFFFFFFF)
                lpIMC->SelectCand(dwSelection);
            TheIME.UnlockIMC(hIMC);
        }
    }
} // CandWnd_OnClick

// 候補ウィンドウのウィンドウプロシージャ。
LRESULT CALLBACK
CandWnd_WindowProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    HWND hUIWnd;

    switch (message) {
    case WM_ERASEBKGND:
        return TRUE; // ちらつきを防止するため、ここで背景を描画しない。

    case WM_PAINT:
        CandWnd_Paint(hWnd);
        break;

    case WM_LBUTTONUP:
        CandWnd_OnClick(hWnd);
        break;

    case WM_SETCURSOR:
        if (HIWORD(lParam) == WM_LBUTTONUP)
            CandWnd_OnClick(hWnd);
        ::SetCursor(::LoadCursor(NULL, IDC_ARROW));
        break;

    case WM_MOVE:
        hUIWnd = (HWND)GetWindowLongPtr(hWnd, FIGWLP_SERVERWND);
        if (::IsWindow(hUIWnd)) ::SendMessage(hUIWnd, WM_UI_CANDMOVE, 0, 0);
        break;

    default:
        if (!IsImeMessage(message))
            return ::DefWindowProc(hWnd, message, wParam, lParam);
        break;
    }
    return 0;
} // CandWnd_WindowProc

// 候補ウィンドウの位置を計算する。
static BOOL
GetCandPosFromCompWnd(InputContext *lpIMC, UIEXTRA *lpUIExtra, LPPOINT lppt, LPSIZE psizText)
{
    BOOL ret = FALSE;
    FOOTMARK_FORMAT("%p, %p, %p\n", lpIMC, lpUIExtra, lppt);

    DWORD iClause = 0;
    CandInfo *lpCandInfo = lpIMC->LockCandInfo();
    if (lpCandInfo) {
        if (lpCandInfo->dwCount > 0) ret = TRUE;
        CANDINFOEXTRA *pExtra = lpCandInfo->GetExtra();
        if (pExtra) {
            iClause = pExtra->iClause;
        }
        lpIMC->UnlockCandInfo();

        if (ret) {
            HWND hCompWnd = GetCandPosHintFromComp(lpUIExtra, lpIMC, iClause, lppt, psizText);
            ret = ::IsWindowVisible(hCompWnd);
        }
    }

    return ret;
}

// 候補ウィンドウを作成する。
void CandWnd_Create(HWND hUIWnd, UIEXTRA *lpUIExtra, InputContext *lpIMC)
{
    POINT pt;
    SIZE sizText;
    FOOTMARK_FORMAT("%p, %p, %p\n", hUIWnd, lpUIExtra, lpIMC);

    if (GetCandPosFromCompWnd(lpIMC, lpUIExtra, &pt, &sizText)) {
        lpUIExtra->ptCand.x = pt.x;
        lpUIExtra->ptCand.y = pt.y;
    }

    if (!::IsWindow(lpUIExtra->hwndCand)) {
        lpUIExtra->hwndCand =
                ::CreateWindowEx(WS_EX_WINDOWEDGE, szCandClassName, NULL,
                                 WS_COMPDEFAULT | WS_DLGFRAME,
                                 lpUIExtra->ptCand.x, lpUIExtra->ptCand.y,
                                 1, 1, hUIWnd, NULL, TheIME.m_hInst, NULL);
    }

    ::SetWindowLongPtr(lpUIExtra->hwndCand, FIGWLP_SERVERWND, (LONG_PTR)hUIWnd);
    ::SetWindowLongPtr(lpUIExtra->hwndCand, FIGWLP_FONT, (LONG_PTR)lpUIExtra->hFont);
    ::ShowWindow(lpUIExtra->hwndCand, SW_HIDE);
} // CandWnd_Create

// 候補ウィンドウのフォントを設定する。
void CandWnd_SetFont(UIEXTRA *lpUIExtra)
{
    ::SetWindowLongPtr(lpUIExtra->hwndCand, FIGWLP_FONT, (LONG_PTR)lpUIExtra->hFont);
}

BOOL CandWnd_GetPageText(const CandList *lpCandList, WCHAR *psz, size_t cch)
{
    DWORD size = lpCandList->dwPageSize;
    if (!size || lpCandList->dwCount <= size)
        return FALSE;

    DWORD page = lpCandList->dwPageStart / size + 1;
    DWORD pages = (lpCandList->dwCount - 1) / size + 1;
    return SUCCEEDED(StringCchPrintfW(psz, cch, L"%lu / %lu",
                                     (unsigned long)page, (unsigned long)pages));
}

// WM_PAINT
void CandWnd_Paint(HWND hCandWnd)
{
    RECT rc;
    ::GetClientRect(hCandWnd, &rc);

    PAINTSTRUCT ps;
    HDC hDC = ::BeginPaint(hCandWnd, &ps);

    // ちらつきを防止するため、メモリービットマップを使用する。
    HDC hdcMem = ::CreateCompatibleDC(hDC);
    HBITMAP hbm = ::CreateCompatibleBitmap(hDC, rc.right, rc.bottom);
    HGDIOBJ hbmOld = ::SelectObject(hdcMem, hbm);

    // 背景を塗りつぶす。
    ::FillRect(hdcMem, &rc, (HBRUSH)(COLOR_WINDOW + 1));

    ::SetBkMode(hdcMem, TRANSPARENT);
    HWND hSvrWnd = (HWND) ::GetWindowLongPtr(hCandWnd, FIGWLP_SERVERWND);

    HIMC hIMC = (HIMC) ::GetWindowLongPtr(hSvrWnd, IMMGWLP_IMC);
    if (hIMC) {
        InputContext *lpIMC = TheIME.LockIMC(hIMC);
        if (lpIMC) {
            HFONT hFont = (HFONT)::GetWindowLongPtr(hCandWnd, FIGWLP_FONT);
            HFONT hOldFont = (HFONT)::SelectObject(hdcMem, hFont);
            CandInfo *lpCandInfo = lpIMC->LockCandInfo();
            if (lpCandInfo) {
                INT x1 = ::GetSystemMetrics(SM_CXEDGE);
                INT x2 = ::GetSystemMetrics(SM_CXEDGE) + CX_HEADER + CX_BORDER * 2;
                INT y = ::GetSystemMetrics(SM_CYEDGE);
                CANDINFOEXTRA *pExtra = lpCandInfo->GetExtra();
                DWORD iList = 0;
                if (pExtra) iList = pExtra->iClause;
                CandList *lpCandList = lpCandInfo->GetList(iList);
                WCHAR sz[4];
                DWORD i, k = 1, end = lpCandList->GetPageEnd();
                for (i = lpCandList->dwPageStart; i < end; ++i, ++k) {
                    // get size of cand string
                    WCHAR *psz = lpCandList->GetCandString(i);
                    SIZE siz;
                    ::GetTextExtentPoint32W(hdcMem, psz, lstrlenW(psz), &siz);

                    // draw header
                    RECT rcHeader;
                    ::SetRect(&rcHeader, x1, y + CY_BORDER,
                              x1 + CX_HEADER, y + siz.cy + CY_BORDER * 2);
                    ::DrawFrameControl(hdcMem, &rcHeader, DFC_BUTTON,
                                       DFCS_BUTTONPUSH | DFCS_ADJUSTRECT);
                    StringCchPrintf(sz, _countof(sz), TEXT("%u"), k);
                    ::SetTextColor(hdcMem, ::GetSysColor(COLOR_BTNTEXT));
                    ::InflateRect(&rcHeader, -::GetSystemMetrics(SM_CXBORDER), 0);
                    ::DrawTextW(hdcMem, sz, -1, &rcHeader,
                                DT_SINGLELINE | DT_RIGHT | DT_VCENTER | DT_NOCLIP | DT_NOPREFIX);

                    // draw text
                    RECT rcText;
                    ::SetRect(&rcText, x2, y + CY_BORDER,
                              rc.right, y + siz.cy + CY_BORDER * 2);
                    ::InflateRect(&rcHeader, -CX_BORDER, -CY_BORDER);
                    if (lpCandList->dwSelection == i) {
                        ::SetTextColor(hdcMem, ::GetSysColor(COLOR_HIGHLIGHTTEXT));
                        ::FillRect(hdcMem, &rcText, (HBRUSH)(COLOR_HIGHLIGHT + 1));
                    } else {
                        ::SetTextColor(hdcMem, ::GetSysColor(COLOR_WINDOWTEXT));
                        ::FillRect(hdcMem, &rcText, (HBRUSH)(COLOR_WINDOW + 1));
                    }
                    ::DrawTextW(hdcMem, psz, -1, &rcText,
                                DT_SINGLELINE | DT_LEFT | DT_VCENTER | DT_NOCLIP | DT_NOPREFIX);

                    // go to next line
                    y += siz.cy + CY_BORDER * 2;
                }
                WCHAR pageText[24];
                if (CandWnd_GetPageText(lpCandList, pageText, _countof(pageText))) {
                    RECT rcPage = { x1, y + CY_BORDER, rc.right - x1, rc.bottom };
                    ::SetTextColor(hdcMem, ::GetSysColor(COLOR_WINDOWTEXT));
                    ::DrawTextW(hdcMem, pageText, -1, &rcPage,
                                DT_SINGLELINE | DT_RIGHT | DT_NOPREFIX);
                }
                lpIMC->UnlockCandInfo();
            }
            ::SelectObject(hdcMem, hOldFont);
            TheIME.UnlockIMC(hIMC);
        }
    }

    // ビット群を転送する（hDC ← hdcMem）。
    ::BitBlt(hDC, 0, 0, rc.right, rc.bottom, hdcMem, 0, 0, SRCCOPY);

    // 後始末。
    ::DeleteObject(::SelectObject(hdcMem, hbmOld));
    ::DeleteDC(hdcMem);

    // 描画を終了する。
    ::EndPaint(hCandWnd, &ps);
} // CandWnd_Paint

SIZE CandWnd_CalcSize(UIEXTRA *lpUIExtra, InputContext *lpIMC)
{
    INT width1 = 0, height = 0;

    // 準備。
    HDC hDC = ::CreateCompatibleDC(NULL);
    HFONT hFont = (HFONT)::GetWindowLongPtr(lpUIExtra->hwndCand, FIGWLP_FONT);
    HFONT hOldFont = (HFONT)::SelectObject(hDC, hFont);

    // 候補情報をロックする。
    CandInfo *lpCandInfo = lpIMC->LockCandInfo();
    if (lpCandInfo) {
        // 候補があれば
        if (lpCandInfo->dwCount > 0) {
            // 現在の候補リストのインデックスを取得する。
            CANDINFOEXTRA *pExtra = lpCandInfo->GetExtra();
            DWORD iList = 0;
            if (pExtra) iList = pExtra->iClause;

            // 候補リストとページ終端を取得する。
            CandList *lpCandList = lpCandInfo->GetList(iList);
            DWORD i, end = lpCandList->GetPageEnd();
            // 候補リスト中のページ内の候補ごとにサイズを取得し、幅を拡張し、高さを加算する。
            for (i = lpCandList->dwPageStart; i < end; ++i) {
                WCHAR *psz = lpCandList->GetCandString(i);
                SIZE siz;
                ::GetTextExtentPoint32W(hDC, psz, ::lstrlenW(psz), &siz);
                if (width1 < siz.cx) width1 = siz.cx;
                height += siz.cy + CY_BORDER * 2;
            }
            WCHAR pageText[24];
            if (CandWnd_GetPageText(lpCandList, pageText, _countof(pageText))) {
                SIZE siz;
                ::GetTextExtentPoint32W(hDC, pageText, ::lstrlenW(pageText), &siz);
                if (width1 + CX_HEADER < siz.cx) width1 = siz.cx - CX_HEADER;
                height += siz.cy + CY_BORDER * 2;
            }
        } else {
            FOOTMARK_POINT();
            lpCandInfo->Dump();
            ASSERT(0);
        }
        lpIMC->UnlockCandInfo();
    }

    // 後始末。
    ::SelectObject(hDC, hOldFont);
    ::DeleteDC(hDC);

    // 求められた幅と高さに応じて戻り値を設定する。
    SIZE ret;
    ret.cx = width1 + CX_HEADER + CX_BORDER * 4;
    ret.cy = height + CY_BORDER * 2;
    return ret;
} // CandWnd_CalcSize

void CandWnd_Resize(UIEXTRA *lpUIExtra, InputContext *lpIMC)
{
    if (::IsWindow(lpUIExtra->hwndCand)) {
        SIZE siz = CandWnd_CalcSize(lpUIExtra, lpIMC);
        siz.cx += 4 * GetSystemMetrics(SM_CXEDGE);
        siz.cy += 4 * GetSystemMetrics(SM_CYEDGE);

        RECT rc;
        ::GetWindowRect(lpUIExtra->hwndCand, &rc);
        DPRINTA("%d, %d, %d, %d\n", rc.left, rc.top, siz.cx, siz.cy);
        ::MoveWindow(lpUIExtra->hwndCand, rc.left, rc.top, siz.cx, siz.cy, TRUE);
    }
} // CandWnd_Resize

// 候補ウィンドウを隠す。
void CandWnd_Hide(UIEXTRA *lpUIExtra)
{
    RECT rc;
    FOOTMARK_FORMAT("%p\n", lpUIExtra);

    if (::IsWindow(lpUIExtra->hwndCand)) {
        ::GetWindowRect(lpUIExtra->hwndCand, (LPRECT)&rc);
        lpUIExtra->ptCand.x = rc.left;
        lpUIExtra->ptCand.y = rc.top;
        DPRINTA("%d, %d, %d, %d\n", -1, -1, 0, 0);
        ::MoveWindow(lpUIExtra->hwndCand, -1, -1, 0, 0, TRUE);
        ::ShowWindow(lpUIExtra->hwndCand, SW_HIDE);
    }
} // CandWnd_Hide

// 候補ウィンドウの移動時。
void CandWnd_Move(UIEXTRA *lpUIExtra, InputContext *lpIMC)
{
    FOOTMARK_FORMAT("%p, %p\n", lpUIExtra, lpIMC);

    HWND hwndCand = lpUIExtra->hwndCand;
    if (!::IsWindow(hwndCand) || !lpIMC->HasCandInfo())
        return;

    HWND hSvrWnd = (HWND)::GetWindowLongPtr(hwndCand, FIGWLP_SERVERWND);

    // 現在のウィンドウの長方形を取得。
    RECT rcCand;
    ::GetWindowRect(hwndCand, &rcCand);
    INT cx = rcCand.right - rcCand.left, cy = rcCand.bottom - rcCand.top;

    const CANDIDATEFORM& form = lpIMC->cfCandForm[0];
    POINT pt = { 0, 0 };
    SIZE sizText = { 0, 0 };
    RECT rcExclude = { 0, 0, 0, 0 };
    BOOL bExclude = FALSE;
    BOOL bCompPos = FALSE;
    BOOL bFallback = FALSE;
    if (form.dwIndex != (DWORD)-1 && form.dwStyle == CFS_CANDIDATEPOS) {
        pt = form.ptCurrentPos;
        ::ClientToScreen(lpIMC->hWnd, &pt);
    } else if (form.dwIndex != (DWORD)-1 && form.dwStyle == CFS_EXCLUDE) {
        pt = form.ptCurrentPos;
        rcExclude = form.rcArea;
        ::ClientToScreen(lpIMC->hWnd, &pt);
        ::MapWindowPoints(lpIMC->hWnd, NULL, (LPPOINT)&rcExclude, 2);
        bExclude = TRUE;
    } else if (form.dwIndex == (DWORD)-1 || form.dwStyle == CFS_DEFAULT) {
        bCompPos = GetCandPosFromCompWnd(lpIMC, lpUIExtra, &pt, &sizText);
        if (!bCompPos) {
            bFallback = TRUE;
            IMECHARPOSITION pos = { 0 };
            pos.dwSize = sizeof(pos);
            if (::SendMessage(lpIMC->hWnd, WM_IME_REQUEST, IMR_QUERYCHARPOSITION,
                              (LPARAM)&pos)) {
                pt = pos.pt;
                sizText.cy = pos.cLineHeight;
                pt.y += pos.cLineHeight;
            } else {
                RECT rcClient;
                if (!::GetClientRect(lpIMC->hWnd, &rcClient)) {
                    DPRINTA("Cannot determine candidate position\n");
                    return;
                }
                pt.x = rcClient.left;
                pt.y = rcClient.bottom;
                ::ClientToScreen(lpIMC->hWnd, &pt);
            }
        }
    } else {
        DPRINTA("Unsupported candidate style: 0x%08lX\n", form.dwStyle);
        return;
    }

    if (bExclude || bCompPos || bFallback) {
        RECT rcWork;
        HMONITOR hMonitor = ::MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST);
        MONITORINFO mi = { sizeof(mi) };
        if (::GetMonitorInfo(hMonitor, &mi))
            rcWork = mi.rcWork;
        else
            ::SystemParametersInfo(SPI_GETWORKAREA, 0, &rcWork, FALSE);

        if (bExclude) {
            SIZE size = { cx, cy };
            pt = CandidatePosExclude(pt, rcExclude, rcWork, size, lpUIExtra->bVertical);
        } else if (bCompPos && lpUIExtra->bVertical) {
            pt.x += (pt.x - cx < rcWork.left) ? sizText.cx : -cx;
        } else if (pt.y + cy > rcWork.bottom) {
            pt.y -= cy + sizText.cy;
        }
        if (bFallback) {
            if (pt.x + cx > rcWork.right) pt.x = rcWork.right - cx;
            if (pt.y + cy > rcWork.bottom) pt.y = rcWork.bottom - cy;
            if (pt.x < rcWork.left) pt.x = rcWork.left;
            if (pt.y < rcWork.top) pt.y = rcWork.top;
        }
    }

    lpUIExtra->ptCand = pt;
    // 候補ウィンドウを移動・表示する。
    if (::IsWindow(hwndCand)) {
        DPRINTA("%d, %d, %d, %d\n", pt.x, pt.y, cx, cy);
        ::MoveWindow(hwndCand, pt.x, pt.y, cx, cy, TRUE);
        ::ShowWindow(hwndCand, SW_SHOWNOACTIVATE);
        InvalidateRectWrap(hwndCand, NULL, FALSE, __FILE__, __LINE__);
    }

    // 動いたことをUIサーバーに通知。
    ::SendMessage(hSvrWnd, WM_UI_CANDMOVE, 0, 0);
} // CandWnd_Move

//////////////////////////////////////////////////////////////////////////////

}  // extern "C"

//////////////////////////////////////////////////////////////////////////////
