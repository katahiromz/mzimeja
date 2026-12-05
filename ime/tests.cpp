// tests.cpp --- mzimeja のテスト。
//////////////////////////////////////////////////////////////////////////////

#include "mzimeja.h"
#include <shlobj.h>
#include <strsafe.h>
#include <clocale>
#include <io.h>
#include <fcntl.h>
#include "resource.h"

//////////////////////////////////////////////////////////////////////////////

// テストエントリーを処理する。
void DoEntry(const std::wstring& pre, LPCWSTR post = NULL, BOOL show_graphviz = FALSE)
{
    MzConvResult result;
    TheIME.ConvertMultiClause(pre, result, show_graphviz);
    std::wstring got = result.get_str();
    wprintf(L"%ls\n\n", got.c_str());
    if (post)
    {
        if (got != post)
        {
            wprintf(L"%ls\n\n", result.get_str(true).c_str());
            ASSERT(0);
        }
    }
    else
    {
        wprintf(L"%ls\n\n", result.get_str(true).c_str());
    }
}

// 動詞のテスト。
void DoDoushi(void)
{
    DoEntry(L"よせる。よせない。よせるとき。よせれば。よせろよ。よせてよ。",
            L"寄せる|。|寄せない|。|寄せる|とき|。|寄せれ|ば|。|寄せろよ|。|寄せて|よ|。");

    DoEntry(L"たべる。たべない。たべます。たべた。たべるとき。たべれば。たべろ。たべよう。",
            L"食べる|。|食べない|。|食べ|ます|。|食べ|た|。|食べる|とき|。|食べれ|ば|。|食べろ|。|食べよう|。");

    DoEntry(L"かきます。かいて。かかない。かく。かいた。かける。かこう。",
            L"書き|ます|。|書いて|。|書か|ない|。|書く|。|書いた|。|書ける|。|書こう|。");
    DoEntry(L"かけ。かくな。かけば。かかれる。かかせる。かかせられる。",
            L"書け|。|書くな|。|書け|ば|。|書か|れる|。|書か|せる|。|書かせ|られる|。");

    DoEntry(L"なかないで。ないた。なける。なこう。",
            L"泣か|ない|で|。|泣いた|。|泣ける|。|泣こう|。");
    DoEntry(L"よぶ。よんで。よばない。よべる。", L"呼ぶ|。|呼んで|。|呼ば|ない|。|呼べる|。");
    DoEntry(L"もつ。もって。もたない。もった。もてる。もとう。",
            L"持つ|。|持って|。|持た|ない|。|持った|。|持てる|。|持とう|。");

    DoEntry(L"みます。みて。みない。みる。みた。みられる。みよう。",
            L"見|ます|。|見て|。|見ない|。|見る|。|見た|。|見られる|。|見よう|。");
    DoEntry(L"みろ。みるな。みれば。みられる。みさせる。みさせられる。",
            L"見ろ|。|見るな|。|見れ|ば|。|見られる|。|見させる|。|見させ|られる|。");

    DoEntry(L"やってみます。やってみて。やってみない。やってみる。やってみた。やってみられる。やってみよう。",
            L"やってみ|ます|。|やってみて|。|やってみない|。|やってみる|。|やってみ|た|。|やってみ|られる|。|やってみよう|。");
    DoEntry(L"やってみろ。やってみるな。やってみれば。やってみられる。やってみさせる。",
            L"やってみろ|。|やってみるな|。|やってみれ|ば|。|やってみ|られる|。|やってみ|させる|。");

    DoEntry(L"きます。こない。くる。かえってきた。こられる。かえってこよう。",
            L"来|ます|。|来|ない|。|来る|。|帰って来|た|。|来られる|。|帰って来|よう|。");
    DoEntry(L"こい。くるな。くれば。こられる。こさせる。こさせられる。",
            L"来い|。|来るな|。|来れ|ば|。|来られる|。|来させる|。|来させ|られる|。");

    DoEntry(L"やってきます。やってきて。やってこない。やってくる。やってきた。やってこられる。やってこよう。",
            L"やって来|ます|。|やって来|て|。|やって来|ない|。|やって来る|。|やって来|た|。|やって来|られる|。|やって来|よう|。");
    DoEntry(L"やってこい。やってくるな。やってくれば。やってこられる。やってこさせる。やってこさせられる。",
            L"やって来い|。|やって来るな|。|やって来れ|ば|。|やって来|られる|。|やって来|させる|。|やって来させ|られる|。");

    DoEntry(L"かいてんします。かいてんして。かいてんしない。",
            L"回転|し|ます|。|回転|し|て|。|回転|し|ない|。");
    DoEntry(L"かいてんする。かいてんした。かいてんできる。かいてんしよう。",
            L"回転|する|。|回転し|た|。|回転|出来る|。|回転|し|よう|。");
    DoEntry(L"かいてんしろ。かいてんするな。かいてんすれば。",
            L"回転|しろ|。|回転|する|な|。|回転|すれ|ば|。");
    DoEntry(L"かいてんされる。かいてんさせる。かいてんさせられる。",
            L"回転さ|れる|。|回転|さ|せる|。|回転|さ|せ|られる|。");

    DoEntry(L"とうたつします。とうたつしてください。とうたつしないでください。",
            L"到達|し|ます|。|到達|し|て|下さい|。|到達|し|ない|で|下さい|。");
    DoEntry(L"とうたつするよ。とうたつしたぞ。とうたつできるな。とうたつしよう。",
            L"到達|する|よ|。|到達し|た|ぞ|。|到達|出来るな|。|到達|し|よう|。");
    DoEntry(L"とうたつしろ。とうたつするな。とうたつされる。",
            L"到達|しろ|。|到達|する|な|。|到達さ|れる|。");
    DoEntry(L"とうたつさせる。とうたつさせられる。",
            L"到達|さ|せる|。|到達|さ|せ|られる|。");

    DoEntry(L"たぶんこれはとまんない");
}

// 形容詞のテスト。
void DoKeiyoushi(void)
{
    DoEntry(L"すくない。すくなかろう。すくなかった。すくなく。すくなければ。",
            L"少ない|。|少なかろう|。|少なかった|。|少なく|。|少なければ|。");
    DoEntry(L"ただしい。ただしかろう。ただしかった。ただしく。ただしければ。",
            L"正しい|。|正しかろう|。|正しかった|。|正しく|。|正しければ|。");
    DoEntry(L"ゆたかだ。ゆたかだろう。ゆたかだった。ゆたかで。ゆたかに。ゆたかなこと。ゆたかならば。",
            L"豊かだ|。|豊かだろう|。|豊かだった|。|豊かで|。|豊かに|。|豊かな|こと|。|豊かならば|。");
    DoEntry(L"わかりづらいので、わかりやすくおねがいします。たべにくいです。たべやすいものがいいです。",
            L"分かりづらい|ので|、|分かりやすく|お願い|し|ます|。|食べにくい|です|。|食べやすい|もの|が|良い|です|。");
}

// フレーズのテスト。
void DoPhrases(void)
{
    DoEntry(L"これをたべないでください。", L"これ|を|食べ|ない|で|下さい|。");
    DoEntry(L"かのじょはにほんごがおじょうずですね。",
            L"彼女|は|日本語|が|お上手|ですね|。");
    DoEntry(L"わたしはしゅうきょうじょうのりゆうでおにくがたべられません。",
            L"私|は|宗教|上|の|理由|で|お肉|が|食べ|られ|ません|。");
    DoEntry(L"そこではなしはおわりになった", L"そこで|話|は|終わり|に|なった");
    DoEntry(L"わたしがわたしたわたをわたがしみたいにたべないでくださいませんか");
    DoEntry(L"あんた、そこにあいはあるんかいな",
            L"アンタ|、|そこに|愛|は|ある|んかいな");
    DoEntry(L"えがいたゆめはおおきかった。",
            L"描いた|夢|は|大きかった|。");
}

// mzimejaのテスト。
void IME_AutoTest(void)
{
    DoEntry(L"てすとです", L"テスト|です");

    DoDoushi();
    DoKeiyoushi();
    DoPhrases();
}

struct INPUT_DATA {
    WCHAR text[512];
};

BOOL OnPsh1(HWND hwnd)
{
    INPUT_DATA* data = (INPUT_DATA*)GetWindowLongPtr(hwnd, DWLP_USER);
    GetDlgItemTextW(hwnd, edt1, data->text, _countof(data->text));
    StrTrimW(data->text, L" \t\r\n");
    if (data->text[0] == 0) {
        MessageBoxW(hwnd, L"空ではない文字列を入力して下さい", NULL, 0);
        return FALSE;
    }
    return TRUE;
}

static INT_PTR CALLBACK
InputDialogProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    switch (uMsg) {
    case WM_INITDIALOG:
        SetWindowLongPtr(hwnd, DWLP_USER, lParam);
        SetDlgItemText(hwnd, edt1, L"かのじょはにほんごがおじょうずですね。");
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case psh1:
            if (OnPsh1(hwnd)) {
                EndDialog(hwnd, psh1);
            }
            break;
        case psh2:
            EndDialog(hwnd, psh2);
            break;
        case IDCANCEL:
            EndDialog(hwnd, IDCANCEL);
            break;
        }
    }
    return 0;
}

// Unicode版のmain関数。
int wmain(int argc, wchar_t **argv)
{
    // wprintfの出力を正しく行うためのおまじない
    _setmode(_fileno(stdout), _O_U8TEXT);
    SetConsoleOutputCP(CP_UTF8);
    std::setlocale(LC_CTYPE, "");

    LPCTSTR pathname = mz_find_local_file(L"basic.dic");
    if (!pathname)
        pathname = mz_find_local_file(L"res/basic.dic");
    if (!g_basic_dict.Load(pathname, L"BasicDictObject")) {
        ASSERT(0);
        return 1;
    }

    pathname = mz_find_local_file(L"name.dic");
    if (!pathname)
        pathname = mz_find_local_file(L"res/name.dic");
    if (!g_name_dict.Load(pathname, L"NameDictPathName")) {
        ASSERT(0);
        return 1;
    }

    for (;;) {
        INPUT_DATA data;
        INT_PTR id = ::DialogBoxParam(GetModuleHandle(NULL), MAKEINTRESOURCE(IDD_INPUTBOX),
                                      NULL, InputDialogProc, (LPARAM)&data);
        if (id == IDCANCEL) // キャンセルまたは閉じる
            break;
        if (id == psh1) { // 手動テスト
            DoEntry(data.text, NULL, TRUE);
            continue;
        }
        if (id == psh2) { // 自動テスト
            // 自動テスト。
            IME_AutoTest();
        }
    }

    g_basic_dict.Unload();
    g_name_dict.Unload();

    return 0;
}

// 古いコンパイラのサポートのため。
int main(void)
{
    int argc;
    LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    int ret = wmain(argc, argv);
    LocalFree(argv);
    return ret;
}
