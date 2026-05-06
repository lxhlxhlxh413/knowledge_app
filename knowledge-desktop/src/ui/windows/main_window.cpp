/**
 * @file main_window.cpp
 * @brief MainWindow 实现 — Win32 三栏布局 + 消息处理 + 引擎联动
 */
#define _WIN32_WINNT 0x0601   // Win7+ (needed for TOOLBARCLASSW, Common Controls)
#include "ui/windows/main_window.h"
#include "ui/resource.h"
#include "ui/windows/sidebar.h"      // Sidebar 辅助函数
#include "ui/windows/doc_list.h"      // DocList 辅助函数
#include "ui/windows/detail_pane.h"   // DetailPane 辅助函数
#include "ui/windows/dialogs/create_kb_dlg.h"
#include "ui/windows/toolbar.h"
#include "ui/windows/statusbar.h"

// Engine
#include "engine/app_core.h"
#include "engine/managers/kb_manager.h"
#include "engine/managers/doc_manager.h"
#include "utils/logger.h"

extern "C" {
#include <spdlog/spdlog.h>
}

#include <shlobj.h>
#include <commctrl.h>  // Common Controls (TreeView, ListView, Toolbar, StatusBar)
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "ole32.lib")

#include <string>
#include <vector>
#include <cstdio>    // for snprintf

namespace kb {

// ─── 辅助函数 ──────────────────────────────
static void SetFont(HWND hwnd, HFONT hFont) {
    SendMessage(hwnd, WM_SETFONT, (WPARAM)hFont, TRUE);
}

// UTF-8 → Wide String (unused helper, kept for future use)
static std::wstring Utf8ToWide(const std::string& utf8) {
    if (utf8.empty()) return L"";
    int needed = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, nullptr, 0);
    if (needed <= 0) return L"";
    std::wstring w(needed - 1, 0);
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, &w[0], needed);
    return w;
}

// ─── 静态: WndProc → 实例映射 ──────────────
static MainWindow* g_mainWnd = nullptr;

MainWindow::MainWindow()  = default;
MainWindow::~MainWindow() { if (g_mainWnd == this) g_mainWnd = nullptr; }

LRESULT CALLBACK MainWindow::WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    // 首次收到消息时绑定实例指针
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCT*>(lp);
        g_mainWnd = static_cast<MainWindow*>(cs->lpCreateParams);
    }

    if (g_mainWnd && g_mainWnd->hwnd_ == hwnd) {
        return g_mainWnd->handleMsg(msg, wp, lp);
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// ─── 创建窗口 ──────────────────────────────
bool MainWindow::create(HINSTANCE hInst, int nCmdShow) {
    hInst_ = hInst;

    // 注册窗口类
    WNDCLASSEXW wc = {};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.lpszClassName = APP_CLASS;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon         = LoadIcon(nullptr, IDI_APPLICATION);
    wc.hIconSm       = LoadIcon(nullptr, IDI_APPLICATION);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    if (!RegisterClassExW(&wc)) {
        spdlog::error("RegisterClass failed");
        return false;
    }

    // 创建主窗口
    hwnd_ = CreateWindowExW(
        0, APP_CLASS, WINDOW_TITLE,
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT,
        WINDOW_WIDTH, WINDOW_HEIGHT,
        nullptr, nullptr, hInst, this);  // this → WM_NCCREATE 绑定

    if (!hwnd_) {
        spdlog::error("CreateWindow failed");
        return false;
    }

    // 启用拖放文件
    DragAcceptFiles(hwnd_, TRUE);

    // 创建子控件
    createChildren();

    ShowWindow(hwnd_, nCmdShow);
    UpdateWindow(hwnd_);

    spdlog::info("MainWindow created OK");
    return true;
}

// ─── 创建子控件 ──────────────────────────
void MainWindow::createChildren() {
    // ─── ToolBar ─────────────────────────
    hToolbar_ = CreateWindowExW(
        0, L"ToolbarWindow32", L"",
        WS_CHILD | WS_VISIBLE | TBSTYLE_FLAT | TBSTYLE_TOOLTIPS | CCS_NODIVIDER,
        0, 0, 0, TOOLBAR_HEIGHT, hwnd_,
        (HMENU)IDC_TOOLBAR, hInst_, nullptr);
    SendMessage(hToolbar_, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);

    // 工具栏按钮
    TBBUTTON btns[] = {
        { 0, ID_TOOL_NEWKB,    TBSTATE_ENABLED, BTNS_BUTTON, 0, 0 },
        { 1, ID_TOOL_IMPORT,   TBSTATE_ENABLED, BTNS_BUTTON, 0, 0 },
        { 2, ID_TOOL_SETTINGS, TBSTATE_ENABLED, BTNS_BUTTON, 0, 0 },
    };
    SendMessage(hToolbar_, TB_ADDBUTTONS, 3, (LPARAM)btns);

    // ─── 搜索框（嵌入工具栏区域）─────────
    hSearchBox_ = CreateWindowExW(
        WS_EX_CLIENTEDGE, L"EDIT", L"\xF0\x9F\x94\x8D \xE6\x90\x9C\xE7\xB4\xA2... (Ctrl+K)",  // 🔍 搜索...
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        200, 4, 300, 24, hwnd_, (HMENU)IDC_SEARCH_BOX, hInst_, nullptr);
    SetFont(hSearchBox_, (HFONT)GetStockObject(DEFAULT_GUI_FONT));

    // ─── 侧边栏容器 ───────────────────────
    hSidebar_ = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE,
        0, TOOLBAR_HEIGHT, SIDEBAR_WIDTH, 200,
        hwnd_, (HMENU)IDC_SIDEBAR, hInst_, nullptr);

    // TreeView（知识库列表）
    hKbTree_ = CreateWindowExW(
        WS_EX_CLIENTEDGE, WC_TREEVIEW, L"",
        WS_CHILD | WS_VISIBLE |
        TVS_HASBUTTONS | TVS_HASLINES | TVS_LINESATROOT | TVS_SHOWSELALWAYS,
        4, 4, SIDEBAR_WIDTH - 8, 300,
        hSidebar_, (HMENU)IDC_KB_TREEVIEW, hInst_, nullptr);
    SetFont(hKbTree_, (HFONT)GetStockObject(DEFAULT_GUI_FONT));

    // ─── 文档列表 ListView ─────────────────
    hDocList_ = CreateWindowExW(
        WS_EX_CLIENTEDGE, WC_LISTVIEW, L"",
        WS_CHILD | WS_VISIBLE |
        LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        SIDEBAR_WIDTH + 2, TOOLBAR_HEIGHT, 400, 500,
        hwnd_, (HMENU)IDC_DOCLIST, hInst_, nullptr);
    SetFont(hDocList_, (HFONT)GetStockObject(DEFAULT_GUI_FONT));

    // 设置列头
    LVCOLUMN lvc = {};
    lvc.mask = LVCF_TEXT | LVCF_WIDTH;
    lvc.cx = 260;  lvc.pszText = const_cast<LPWSTR>(L"标题");
    ListView_InsertColumn(hDocList_, 0, &lvc);
    lvc.cx = 80;   lvc.pszText = const_cast<LPWSTR>(L"类型");
    ListView_InsertColumn(hDocList_, 1, &lvc);
    lvc.cx = 100;  lvc.pszText = const_cast<LPWSTR>(L"修改时间");
    ListView_InsertColumn(hDocList_, 2, &lvc);
    lvc.cx = 60;   lvc.pszText = const_cast<LPWSTR>(L"大小");
    ListView_InsertColumn(hDocList_, 3, &lvc);

    // 扩展样式：整行选中 + 网格线
    ListView_SetExtendedListViewStyle(hDocList_,
        LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

    // ─── 详情面板 EditControl ──────────────
    hDetailPane_ = CreateWindowExW(
        WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE |
        ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
        SIDEBAR_WIDTH * 2 + 4, TOOLBAR_HEIGHT, 300, 500,
        hwnd_, (HMENU)IDC_DETAIL_PANE, hInst_, nullptr);
    SetFont(hDetailPane_, (HFONT)GetStockObject(DEFAULT_GUI_FONT));

    // ─── StatusBar ─────────────────────────
    hStatusBar_ = CreateWindowExW(
        0, STATUSCLASSNAMEW, L"就绪",
        WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
        0, 0, 0, STATUSBAR_HEIGHT,
        hwnd_, (HMENU)IDC_STATUSBAR, hInst_, nullptr);

    // 初始布局
    RECT rc; GetClientRect(hwnd_, &rc);
    layoutChildren();

    // 加载知识库到侧边栏
    refreshKBList();
}

// ─── 布局子控件 ──────────────────────────
void MainWindow::layoutChildren() {
    if (!hwnd_) return;
    RECT rc; GetClientRect(hwnd_, &rc);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;

    // StatusBar 高度
    int sbHeight = STATUSBAR_HEIGHT;
    if (hStatusBar_) {
        SendMessage(hStatusBar_, WM_SIZE, 0, 0);
        RECT sbRc; GetWindowRect(hStatusBar_, &sbRc);
        sbHeight = sbRc.bottom - sbRc.top;
    }

    int clientH = h - sbHeight;

    // ToolBar + SearchBox
    MoveWindow(hToolbar_,  0, 0, w, TOOLBAR_HEIGHT, TRUE);
    if (hSearchBox_)
        MoveWindow(hSearchBox_, 200, 4, 300, 24, TRUE);

    // 三栏主区域
    int contentTop = TOOLBAR_HEIGHT;
    int contentH   = clientH - contentTop;

    // 左侧边栏
    MoveWindow(hSidebar_,  0, contentTop, SIDEBAR_WIDTH, contentH, TRUE);
    MoveWindow(hKbTree_,  4, 4, SIDEBAR_WIDTH - 8, contentH - 8, TRUE);

    // 中间文档列表（剩余空间的 ~45%）
    int midWidth = (int)((w - SIDEBAR_WIDTH) * 0.45f);
    MoveWindow(hDocList_, SIDEBAR_WIDTH + 2, contentTop, midWidth - 2, contentH, TRUE);

    // 右侧详情面板（剩余空间）
    int rightX = SIDEBAR_WIDTH + midWidth;
    int rightW = w - rightX - 2;
    MoveWindow(hDetailPane_, rightX, contentTop, rightW, contentH, TRUE);

    // 更新状态栏文字
    if (hStatusBar_) {
        auto& app = AppCore::get();
        std::wstring status = L"就绪";
        auto* kb = app.getKBManager().currentKB();
        if (kb) {
            status += L" | ";
            size_t needed = MultiByteToWideChar(CP_UTF8, 0, kb->name.c_str(), -1, nullptr, 0);
            std::wstring wName(needed, 0);
            MultiByteToWideChar(CP_UTF8, 0, kb->name.c_str(), -1, &wName[0], (int)needed);
            status += wName;
        }
        SetWindowTextW(hStatusBar_, status.c_str());
    }
}

// ════════════════════════════════════════════
//  消息处理
// ════════════════════════════════════════════

LRESULT MainWindow::handleMsg(UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CREATE:
            return 0;

        case WM_SIZE:
            onSize((short)LOWORD(lp), (short)HIWORD(lp));
            return 0;

        case WM_COMMAND:
            onCommand(wp, lp);
            return 0;

        case WM_NOTIFY:
            onNotify(reinterpret_cast<NMHDR*>(lp));
            return 0;

        case WM_DROPFILES:
            onDropFiles((HDROP)wp);
            return 0;

        case WM_CLOSE: {
            // 确认关闭
            int ret = MessageBoxW(hwnd_, L"确定退出 Knowledge Desktop 吗？",
                                  WINDOW_TITLE, MB_OKCANCEL | MB_ICONQUESTION);
            if (ret != IDOK) return 0;
            DestroyWindow(hwnd_);
            return 0;
        }

        case WM_DESTROY:
            AppCore::get().shutdown();
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd_, msg, wp, lp);
}

void MainWindow::onSize(int /*w*/, int /*h*/) {
    layoutChildren();
}

void MainWindow::onCommand(WPARAM wp, LPARAM /*lp*/) {
    WORD id = LOWORD(wp);
    switch (id) {
        case ID_TOOL_NEWKB:     onNewKB(); break;
        case ID_TOOL_IMPORT:    onImportFiles(); break;
        case ID_TOOL_SETTINGS:  onSettings(); break;
        case IDM_FILE_NEWKB:    onNewKB(); break;
        case IDM_FILE_IMPORT:   onImportFiles(); break;
        case IDM_FILE_EXIT:     PostMessage(hwnd_, WM_CLOSE, 0, 0); break;
        case IDM_EDIT_SETTINGS: onSettings(); break;
        case IDM_HELP_ABOUT:    onAbout(); break;
        default:
            if (id >= ID_QE_RECENT && id <= ID_QE_SETTINGS)
                onQuickEntryClicked(id);
            break;
    }
}

void MainWindow::onNotify(NMHDR* nmhdr) {
    if (nmhdr->hwndFrom == hKbTree_) {
        if (nmhdr->code == TVN_SELCHANGED)
            onKBTreeSelected();
    } else if (nmhdr->hwndFrom == hDocList_) {
        if (nmhdr->code == NM_DBLCLK)
            onDocListDblClick();
    }
}

void MainWindow::onDropFiles(HDROP hdrop) {
    UINT count = DragQueryFileW(hdrop, 0xFFFFFFFF, nullptr, 0);
    if (count == 0) { DragFinish(hdrop); return; }

    auto* kb = AppCore::get().getKBManager().currentKB();
    if (!kb) {
        MessageBoxW(hwnd_, L"请先创建或打开一个知识库", L"提示", MB_OK | MB_ICONWARNING);
        DragFinish(hdrop);
        return;
    }

    std::vector<std::string> paths;
    paths.reserve(count);
    wchar_t buf[MAX_PATH] = {};
    for (UINT i = 0; i < count; i++) {
        DragQueryFileW(hdrop, i, buf, MAX_PATH);
        char narrow[MAX_PATH] = {};
        WideCharToMultiByte(CP_UTF8, 0, buf, -1, narrow, MAX_PATH, nullptr, nullptr);
        paths.push_back(narrow);
    }
    DragFinish(hdrop);

    // 调用引擎导入
    auto results = AppCore::get().getDocManager().import(kb->id, paths);
    int okCount = 0;
    for (auto& r : results) if (r.ok()) okCount++;

    wchar_t msg[128];
    wsprintfW(msg, L"导入完成：%d/%d 个文件成功", okCount, (int)results.size());
    MessageBoxW(hwnd_, msg, L"导入结果", MB_OK | MB_ICONINFORMATION);

    refreshDocList(kb->id);
}

// ════════════════════════════════════════════
//  操作处理
// ════════════════════════════════════════════

void MainWindow::onNewKB() {
    CreateKbDlg dlg;
    if (dlg.showModal(hInst_, hwnd_)) {
        refreshKBList();
        // 自动切换到新创建的 KB
        auto kbs = AppCore::get().getKBManager().listAll();
        if (!kbs.empty()) {
            auto r = AppCore::get().getKBManager().open(kbs.back().id);
            if (r.ok()) refreshDocList(r.data().id);
        }
    }
}

void MainWindow::onImportFiles() {
    auto* kb = AppCore::get().getKBManager().currentKB();
    if (!kb) {
        MessageBoxW(hwnd_, L"请先创建或打开一个知识库", L"提示", MB_OK | MB_ICONWARNING);
        return;
    }

    // 文件选择对话框
    OPENFILENAMEA ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd_;
    ofn.lpstrFilter =
        "所有支持文件\0*.txt;*.md;*.csv;*.html;*.htm;*.c;*.cpp;*.h;*.hpp;"
        "*.py;*.js;*.ts;*.java;*.go;*.rs;*.json;*.xml;*.yaml;*.yml\0"
        "文本文件 (*.txt)\0*.txt\0"
        "Markdown (*.md)\0*.md\0"
        "代码文件\0*.c;*.cpp;*.h;*.hpp;*.py;*.js;*.java\0"
        "所有文件 (*.*)\0*.*\0";
    ofn.nMaxFile = MAX_PATH * 16;
    char files[MAX_PATH * 16] = "";
    ofn.lpstrFile = files;
    ofn.nMaxFile = MAX_PATH * 16;
    ofn.Flags = OFN_ALLOWMULTISELECT | OFN_EXPLORER | OFN_FILEMUSTEXIST;
    ofn.lpstrTitle = "选择要导入的文件";

    if (!GetOpenFileNameA(&ofn)) return;

    // 解析多选路径
    std::vector<std::string> paths;
    char* p = files;
    if (*p) {
        std::string dirPath(p);
        p += dirPath.size() + 1;
        while (*p) {
            std::string fname(p);
            paths.push_back(dirPath + "\\" + fname);
            p += fname.size() + 1;
        }
    }

    if (paths.empty()) return;

    auto results = AppCore::get().getDocManager().import(kb->id, paths);
    int okCount = 0;
    for (auto& r : results) if (r.ok()) okCount++;

    wchar_t msg[128];
    wsprintfW(msg, L"导入完成：%d/%d 个文件成功", okCount, (int)results.size());
    MessageBoxW(hwnd_, msg, L"导入结果", MB_OK | MB_ICONINFORMATION);

    refreshDocList(kb->id);
}

void MainWindow::onSettings() {
    MessageBoxW(hwnd_, L"设置功能将在 M3 实现", L"提示", MB_OK | MB_ICONINFORMATION);
}

void MainWindow::onAbout() {
    MessageBoxW(hwnd_,
        L"Knowledge Desktop v0.2-M2\n"
        L"本地知识库桌面客户端\n\n"
        L"技术栈: C++17 / Win32 / SQLite",
        L"关于", MB_OK | MB_ICONINFORMATION);
}

void MainWindow::onQuickEntryClicked(int id) {
    spdlog::debug("Quick entry clicked: {}", id);
    // TODO(M3): 实现最近/收藏/回收站/设置快捷入口
}

void MainWindow::onKBTreeSelected() {
    HTREEITEM sel = TreeView_GetSelection(hKbTree_);
    if (!sel) return;

    // 从 TreeView item data 中获取 KB ID
    TVITEM tvi = {};
    tvi.mask = TVIF_HANDLE | TVIF_PARAM;
    tvi.hItem = sel;
    TreeView_GetItem(hKbTree_, &tvi);

    if (tvi.lParam) {
        auto* kbId = reinterpret_cast<std::string*>(tvi.lParam);
        auto result = AppCore::get().getKBManager().open(*kbId);
        if (result.ok())
            refreshDocList(result.data().id);
    }
}

void MainWindow::onDocListDblClick() {
    int idx = ListView_GetNextItem(hDocList_, -1, LVNI_SELECTED);
    if (idx < 0) return;

    // 获取标题文本 (使用 Wide 版本)
    wchar_t text[MAX_PATH] = {};
    LVITEM lvi = {};
    lvi.iItem = idx;
    lvi.iSubItem = 0;
    lvi.mask = LVIF_TEXT;
    lvi.pszText = text;
    lvi.cchTextMax = MAX_PATH;
    ListView_GetItem(hDocList_, &lvi);

    // TODO: 存储每行的 docId，这里需要从内部数据获取完整文档
    // M2 简化：显示标题作为预览
    std::wstring wTitle(text);
    char narrow[MAX_PATH] = {};
    WideCharToMultiByte(CP_UTF8, 0, wTitle.c_str(), -1, narrow, MAX_PATH, nullptr, nullptr);
    showDocPreview(narrow, "(文档内容加载中...)");
}

// ════════════════════════════════════════════
//  公共方法
// ════════════════════════════════════════════

void MainWindow::refreshKBList() {
    if (!hKbTree_) return;

    // 清空现有项
    TreeView_DeleteAllItems(hKbTree_);

    // 加载知识库列表
    auto kbs = AppCore::get().getKBManager().listAll();

    // 根节点 (使用宽字符)
    TVINSERTSTRUCT tvis = {};
    tvis.hParent = TVI_ROOT;
    tvis.hInsertAfter = TVI_LAST;
    tvis.item.mask = TVIF_TEXT | TVIF_IMAGE | TVIF_SELECTEDIMAGE | TVIF_PARAM;

    static wchar_t rootText[] = L"知识库";
    tvis.item.pszText = rootText;

    HTREEITEM root = TreeView_InsertItem(hKbTree_, &tvis);

    for (auto& kb : kbs) {
        static std::vector<std::unique_ptr<std::string>> kbIdStorage;  // 生命周期管理

        auto kbIdPtr = std::make_unique<std::string>(kb.id);
        auto rawPtr = kbIdPtr.get();
        kbIdStorage.push_back(std::move(kbIdPtr));

        // 名称转宽字符
        size_t needed = MultiByteToWideChar(CP_UTF8, 0, kb.name.c_str(), -1, nullptr, 0);
        std::wstring wName(needed, 0);
        MultiByteToWideChar(CP_UTF8, 0, kb.name.c_str(), -1, &wName[0], (int)needed);

        // 图标转宽字符（emoji）
        size_t iconNeeded = MultiByteToWideChar(CP_UTF8, 0, kb.icon.c_str(), -1, nullptr, 0);
        std::wstring wIcon(iconNeeded, 0);
        MultiByteToWideChar(CP_UTF8, 0, kb.icon.c_str(), -1, &wIcon[0], (int)iconNeeded);
        std::wstring display = wIcon + L" " + wName;

        tvis.hParent = root;
        tvis.item.pszText = const_cast<LPWSTR>(display.c_str());
        tvis.item.lParam = (LPARAM)rawPtr;
        TreeView_InsertItem(hKbTree_, &tvis);
    }

    TreeView_Expand(hKbTree_, root, TVE_EXPAND);
}

void MainWindow::refreshDocList(const std::string& kbId) {
    if (!hDocList_) return;

    ListView_DeleteAllItems(hDocList_);

    auto paginated = AppCore::get().getDocManager().listByKb(kbId);
    int idx = 0;

    for (auto& doc : paginated.items()) {
        // 标题
        size_t needed = MultiByteToWideChar(CP_UTF8, 0, doc.title.c_str(), -1, nullptr, 0);
        std::wstring wTitle(needed, 0);
        MultiByteToWideChar(CP_UTF8, 0, doc.title.c_str(), -1, &wTitle[0], (int)needed);

        // 类型
        size_t typeNeeded = MultiByteToWideChar(CP_UTF8, 0, doc.fileType.c_str(), -1, nullptr, 0);
        std::wstring wType(typeNeeded, 0);
        MultiByteToWideChar(CP_UTF8, 0, doc.fileType.c_str(), -1, &wType[0], (int)typeNeeded);

        LVITEM lvi = {};
        lvi.mask = LVIF_TEXT;
        lvi.iItem = idx++;
        lvi.iSubItem = 0;
        lvi.pszText = const_cast<LPWSTR>(wTitle.c_str());

        int rowIdx = ListView_InsertItem(hDocList_, &lvi);
        ListView_SetItemText(hDocList_, rowIdx, 1, const_cast<LPWSTR>(wType.c_str()));

        // 时间（截取日期部分）
        std::string datePart = doc.updatedAt.substr(0, 10);
        size_t dateNeeded = MultiByteToWideChar(CP_UTF8, 0, datePart.c_str(), -1, nullptr, 0);
        std::wstring wDate(dateNeeded, 0);
        MultiByteToWideChar(CP_UTF8, 0, datePart.c_str(), -1, &wDate[0], (int)dateNeeded);
        ListView_SetItemText(hDocList_, rowIdx, 2, const_cast<LPWSTR>(wDate.c_str()));

        // 大小格式化
        char sizeStr[32];
        if (doc.fileSize > 1024 * 1024)
            snprintf(sizeStr, sizeof(sizeStr), "%.1fMB", (double)doc.fileSize / 1024.0 / 1024.0);
        else if (doc.fileSize > 1024)
            snprintf(sizeStr, sizeof(sizeStr), "%.1fKB", (double)doc.fileSize / 1024.0);
        else
            snprintf(sizeStr, sizeof(sizeStr), "%lldB", (long long)doc.fileSize);

        size_t szNeeded = MultiByteToWideChar(CP_UTF8, 0, sizeStr, -1, nullptr, 0);
        std::wstring wSz(szNeeded, 0);
        MultiByteToWideChar(CP_UTF8, 0, sizeStr, -1, &wSz[0], (int)szNeeded);
        ListView_SetItemText(hDocList_, rowIdx, 3, const_cast<LPWSTR>(wSz.c_str()));
    }

    // 更新标题栏
    auto* kb = AppCore::get().getKBManager().currentKB();
    if (kb) {
        std::wstring title = WINDOW_TITLE;
        title += L" — ";
        size_t n = MultiByteToWideChar(CP_UTF8, 0, kb->name.c_str(), -1, nullptr, 0);
        std::wstring wn(n, 0);
        MultiByteToWideChar(CP_UTF8, 0, kb->name.c_str(), -1, &wn[0], (int)n);
        title += wn;
        SetWindowTextW(hwnd_, title.c_str());
    }
}

void MainWindow::showDocPreview(const std::string& title, const std::string& content) {
    if (!hDetailPane_) return;

    size_t tNeeded = MultiByteToWideChar(CP_UTF8, 0, title.c_str(), -1, nullptr, 0);
    std::wstring wTitle(tNeeded, 0);
    MultiByteToWideChar(CP_UTF8, 0, title.c_str(), -1, &wTitle[0], (int)tNeeded);

    size_t cNeeded = MultiByteToWideChar(CP_UTF8, 0, content.c_str(), -1, nullptr, 0);
    std::wstring wContent(cNeeded, 0);
    MultiByteToWideChar(CP_UTF8, 0, content.c_str(), -1, &wContent[0], (int)cNeeded);

    SetWindowTextW(hDetailPane_, wContent.c_str());
}

} // namespace kb
