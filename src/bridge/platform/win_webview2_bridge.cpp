// ============================================================
// Windows WebView2 Bridge — M1 Stub 版本
// 创建 Win32 窗口 + 使用 ShellExecuteEx 打开 HTML（M1 验证用）
// 完整 WebView2 集成将在 M2 实现
// ============================================================
#include "win_webview2_bridge.h"
#include "../../utils/logger.h"
#include <spdlog/spdlog.h>
#include <windows.h>
#include <shlobj.h>

namespace knowledge_desktop {

// 简单的窗口过程（M1 stub）
static LRESULT CALLBACK WndProcStub(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        case WM_SIZE:
            // TODO(M2): 调整 WebView2 大小
            break;
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

WinWebView2Bridge::~WinWebView2Bridge() {
    if (webview_hwnd_) {
        DestroyWindow(webview_hwnd_);
        webview_hwnd_ = nullptr;
    }
}

bool WinWebView2Bridge::initialize(HWND parent_hwnd, const std::string& html_path) {
    spdlog::info("Initializing WinWebView2Bridge (M1 Stub mode)");

    // ---- M1 Stub: 创建一个简单的 Win32 子窗口作为占位 ----
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProcStub;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.lpszClassName = L"KnowledgeDesktopWebView";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    if (!RegisterClassExW(&wc)) {
        spdlog::error("Failed to register window class: {}", GetLastError());
        return false;
    }

    webview_hwnd_ = CreateWindowExW(
        0,
        L"KnowledgeDesktopWebView",
        L"Knowledge Desktop",
        WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
        0, 0, CW_USEDEFAULT, CW_USEDEFAULT,
        parent_hwnd ? parent_hwnd : nullptr,
        nullptr,
        GetModuleHandle(nullptr),
        nullptr
    );

    if (!webview_hwnd_) {
        spdlog::error("Failed to create WebView host window: {}", GetLastError());
        return false;
    }

    // 保存 HTML 路径供后续使用
    html_path_ = html_path;
    
    // ---- M1 Stub: 用默认浏览器打开前端页面做验证 ----
    spdlog::info("M1 Stub: Opening frontend in default browser for verification");
    
    int len = MultiByteToWideChar(CP_UTF8, 0, html_path.c_str(), -1, nullptr, 0);
    std::wstring w_path(len - 1, 0);
    MultiByteToWideChar(CP_UTF8, 0, html_path.c_str(), -1, &w_path[0], len);

    SHELLEXECUTEINFOW sei = { sizeof(sei) };
    sei.lpVerb = L"open";
    sei.lpFile = w_path.c_str();
    sei.nShow = SW_SHOWNORMAL;
    ShellExecuteExW(&sei);

    initialized_ = true;
    spdlog::info("WinWebView2Bridge initialized successfully (M1 Stub)");
    return true;
}

void WinWebView2Bridge::postWebMessage(const std::string& json_str) {
    if (!initialized_) {
        spdlog::warn("Bridge not initialized, cannot post message");
        return;
    }
    // TODO(M2): 通过 WebView2 PostWebMessageAsJson 发送
    spdlog::debug("[STUB] postWebMessage: {} bytes", json_str.size());
}

void WinWebView2Bridge::setOnWebMessageReceived(WebMessageReceivedCallback cb) {
    on_message_ = std::move(cb);
    // TODO(M2): 注册到 WebView2 WebMessageReceived 事件
}

} // namespace knowledge_desktop
