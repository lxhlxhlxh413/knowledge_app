/**
 * @file create_kb_dlg.cpp
 * @brief 新建知识库对话框实现
 */
#include "ui/windows/dialogs/create_kb_dlg.h"
#include "ui/resource.h"

#include <shlobj.h>
#include <windowsx.h>    // ComboBox_* macros
#pragma comment(lib, "ole32.lib")

namespace kb {

static void CenterWindow(HWND hWnd);  // 前向声明

static CreateKbDlg* g_dlg = nullptr;

INT_PTR CALLBACK CreateKbDlg::DlgProc(HWND hDlg, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_INITDIALOG) {
        g_dlg = reinterpret_cast<CreateKbDlg*>(lp);
        g_dlg->hDlg_ = hDlg;
    }
    if (g_dlg && g_dlg->hDlg_ == hDlg)
        return g_dlg->handleMsg(hDlg, msg, wp, lp);
    return FALSE;
}

INT_PTR CreateKbDlg::handleMsg(HWND hDlg, UINT msg, WPARAM wp, LPARAM /*lp*/) {
    switch (msg) {
        case WM_INITDIALOG: {
            // 填充图标下拉列表
            HWND hCombo = GetDlgItem(hDlg, IDC_KB_ICON);
            const char* icons[] = {"\xF0\x9F\x93\x9A",  // 📚
                                   "\xF0\x9F\x92\xBC",  // 💼
                                   "\xF0\x9F\x8E\x93",  // 🎓
                                   "\xF0\x9F\x94\xAC",  // 🔬
                                   "\xF0\x9F\xA1\xA1"};  // 💡
            for (auto icon : icons) {
                size_t n = MultiByteToWideChar(CP_UTF8, 0, icon, -1, nullptr, 0);
                std::wstring w(n, 0);
                MultiByteToWideChar(CP_UTF8, 0, icon, -1, &w[0], (int)n);
                ComboBox_AddString(hCombo, w.c_str());
            }
            ComboBox_SetCurSel(hCombo, 0);

            // 默认路径
            char buf[MAX_PATH] = {};
            if (SHGetFolderPathA(NULL, CSIDL_MYDOCUMENTS, NULL, 0, buf) == S_OK) {
                SetWindowTextA(GetDlgItem(hDlg, IDC_KB_PATH), buf);
            }

            CenterWindow(hDlg);  // 居中
            return TRUE;
        }

        case WM_COMMAND: {
            WORD id = LOWORD(wp), code = HIWORD(wp);
            if (id == IDC_KB_BROWSE && code == BN_CLICKED) {
                onBrowse(hDlg);
                return TRUE;
            }
            if (id == IDC_KB_OK && code == BN_CLICKED) {
                // 读取各字段
                char tmp[MAX_PATH * 4] = {};
                GetWindowTextA(GetDlgItem(hDlg, IDC_KB_NAME), tmp, sizeof(tmp));
                name_ = tmp;

                GetWindowTextA(GetDlgItem(hDlg, IDC_KB_PATH), tmp, sizeof(tmp));
                path_ = tmp;

                GetWindowTextA(GetDlgItem(hDlg, IDC_KB_DESC), tmp, sizeof(tmp));
                desc_ = tmp;

                // 图标选择
                HWND hCombo = GetDlgItem(hDlg, IDC_KB_ICON);
                int sel = ComboBox_GetCurSel(hCombo);
                const char* icons[] = {"\xF0\x9F\x93\x9A","\xF0\x9F\x92\xBC","\xF0\x9F\x8E\x93","\xF0\x9F\x94\xAC","\xF0\x9F\xA1\xA1"};
                if (sel >= 0 && sel < 5) icon_ = icons[sel];

                // 简单校验
                if (name_.empty()) {
                    MessageBoxA(hDlg, "请输入知识库名称", "提示", MB_OK | MB_ICONWARNING);
                    SetFocus(GetDlgItem(hDlg, IDC_KB_NAME));
                    return TRUE;
                }
                if (path_.empty()) {
                    MessageBoxA(hDlg, "请选择存储路径", "提示", MB_OK | MB_ICONWARNING);
                    return TRUE;
                }
                EndDialog(hDlg, IDOK);
                g_dlg = nullptr;
                return TRUE;
            }
            if (id == IDC_KB_CANCEL || id == IDCANCEL) {
                EndDialog(hDlg, IDCANCEL);
                g_dlg = nullptr;
                return TRUE;
            }
            break;
        }
    }
    return FALSE;
}

void CreateKbDlg::onBrowse(HWND hDlg) {
    char path[MAX_PATH] = {};
    BROWSEINFOA bi = {};
    bi.hwndOwner = hDlg;
    bi.lpszTitle = "选择知识库存储目录";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;

    PIDLIST_ABSOLUTE pidl = SHBrowseForFolderA(&bi);
    if (pidl) {
        SHGetPathFromIDListA(pidl, path);
        CoTaskMemFree(pidl);

        // 追加子文件夹名
        char nameTmp[MAX_PATH] = {};
        GetWindowTextA(GetDlgItem(hDlg, IDC_KB_NAME), nameTmp, sizeof(nameTmp));

        std::string fullPath = path;
        if (nameTmp[0]) {
            fullPath += "\\";
            fullPath += nameTmp;
        } else {
            fullPath += "\\新知识库";
        }

        SetWindowTextA(GetDlgItem(hDlg, IDC_KB_PATH), fullPath.c_str());
    }
}

bool CreateKbDlg::showModal(HINSTANCE hInst, HWND hwndParent) {
    name_.clear(); path_.clear(); desc_.clear(); icon_ = "\xF0\x9F\x93\x9A";
    INT_PTR ret = DialogBoxParamW(hInst, MAKEINTRESOURCEW(IDD_CREATE_KB),
                                  hwndParent, DlgProc, (LPARAM)this);
    return ret == IDOK;
}

// 辅助：居中窗口
static void CenterWindow(HWND hWnd) {
    RECT rc; GetWindowRect(hWnd, &rc);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    int sx = GetSystemMetrics(SM_CXSCREEN);
    int sy = GetSystemMetrics(SM_CYSCREEN);
    SetWindowPos(hWnd, nullptr, (sx-w)/2, (sy-h)/2, 0, 0,
                 SWP_NOSIZE | SWP_NOZORDER);
}

} // namespace kb
