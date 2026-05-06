/**
 * @file main_window.h
 * @brief MainWindow — Win32 三栏布局主窗口
 *
 * 布局:
 *   ┌────────── ToolBar ──────────────────┐
 *   ├────Sidebar──┤──DocList──┤─DetailPane─┤
 *   │  (TreeView) │ (ListView)│ (EditCtrl) │
 *   ├─────────────┴──────────┴─────────────┤
 *   ─────────── StatusBar ─────────────────
 */
#pragma once
#include <windows.h>
#include <string>

namespace kb {

class MainWindow {
public:
    MainWindow();
    ~MainWindow();

    // 创建并显示窗口
    bool create(HINSTANCE hInst, int nCmdShow);

    // 获取原生句柄
    HWND hwnd() const { return hwnd_; }

    // 刷新知识库列表（侧边栏 TreeView）
    void refreshKBList();

    // 刷新文档列表（中间 ListView）
    void refreshDocList(const std::string& kbId);

    // 显示文档预览（右侧 EditControl）
    void showDocPreview(const std::string& title, const std::string& content);

private:
    // 窗口过程（静态回调）
    static LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
    // 实例方法处理消息
    LRESULT handleMsg(UINT, WPARAM, LPARAM);

    // 子控件创建
    void createChildren();
    void layoutChildren();          // WM_SIZE 布局重算

    // 消息处理分发
    void onCommand(WPARAM wp, LPARAM lp);       // WM_COMMAND
    void onNotify(NMHDR* nmhdr);                // WM_NOTIFY
    void onDropFiles(HDROP hdrop);              // WM_DROPFILES
    void onSize(int w, int h);                  // WM_SIZE

    // 工具栏操作
    void onNewKB();
    void onImportFiles();
    void onSettings();
    void onAbout();

    // 侧边栏操作
    void onKBTreeSelected();     // TVN_SELCHANGED
    void onQuickEntryClicked(int id);

    // 文档列表操作
    void onDocListDblClick();    // NM_DBLCLK

    // 数据成员
    HWND hwnd_ = nullptr;

    // 子控件句柄
    HWND hToolbar_      = nullptr;
    HWND hSidebar_      = nullptr;
    HWND hKbTree_       = nullptr;   // 侧边栏内 TreeView
    HWND hQuickPanel_   = nullptr;   // 快捷入口面板
    HWND hDocList_      = nullptr;   // 中间 ListView
    HWND hDetailPane_   = nullptr;   // 右侧 EditControl
    HWND hStatusBar_    = nullptr;
    HWND hSearchBox_    = nullptr;   // 搜索框

    HINSTANCE hInst_ = nullptr;
};

} // namespace kb
