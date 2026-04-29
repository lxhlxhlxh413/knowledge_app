/**
 * @file main.cpp
 * @brief Knowledge Desktop M1 entry point
 *
 * Startup:
 *   1. Initialize logger
 *   2. Load config
 *   3. Create JsBridge + open database
 *   4. Register all command handlers
 *   5. Create Win32 host window
 *   6. Initialize WebView2 (stub: ShellExecute)
 *   7. Enter message loop
 */

#include "bridge/js_bridge.h"
#include "bridge/platform/win_webview2_bridge.h"
#include "utils/config.h"
#include "utils/logger.h"
#include <spdlog/spdlog.h>

#include <iostream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#endif

namespace kb {
using knowledge_desktop::WinWebView2Bridge;

static std::string getAppDataDir() {
    char buf[MAX_PATH] = {};
#ifdef _WIN32
    if (SHGetFolderPathA(NULL, CSIDL_LOCAL_APPDATA, NULL, 0, buf) == S_OK) {
        return std::string(buf) + "\\KnowledgeDesktop";
    }
    return R"(D:\KnowledgeDesktop\data)";
#else
    return "~/KnowledgeDesktop/data";
#endif
}

// ─── 窗口过程 ────────────────────────────────────────
static LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
        case WM_SIZE: {
            // 调整 WebView2 子窗口大小（M2 完整实现）
            HWND child = GetWindow(hwnd, GW_CHILD);
            if (child) {
                RECT rc; GetClientRect(hwnd, &rc);
                MoveWindow(child, 0, 0, rc.right - rc.left, rc.bottom - rc.top, TRUE);
            }
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

} // namespace kb

// ============================================================
// Entry Point
// ============================================================
int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int nCmdShow) {
    using namespace kb;

    // ─── Step 1: Logger ────────────────────────────
    std::string logDir = getAppDataDir();
#ifdef _WIN32
    { // ensure dir exists
        CreateDirectoryA(logDir.c_str(), nullptr);
    }
#endif
    initLogger(logDir);

    spdlog::info("========================================");
    spdlog::info("Knowledge Desktop v0.1-M1 starting...");
    spdlog::info("App data dir: {}", logDir);

    // ─── Step 2: Config ───────────────────────────
    auto& cfg = Config::instance();
    cfg.load(logDir + "\\config.json");
    spdlog::info("Storage path: {}", cfg.get().defaultStoragePath);

    // ─── Step 3: JsBridge ─────────────────────────
    JsBridge bridge;
    if (!bridge.initialize(logDir)) {
        spdlog::error("Failed to initialize JsBridge");
        return 1;
    }
    spdlog::info("JsBridge ready");

    // ─── Step 4: 主窗口 ──────────────────────────
    WNDCLASSEXW wc = {};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = MainWndProc;
    wc.hInstance     = hInst;
    wc.lpszClassName = L"KnowledgeDesktopMain";
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassExW(&wc);

    HWND hMain = CreateWindowExW(
        0,
        L"KnowledgeDesktopMain",
        L"Knowledge Desktop v0.1",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT,
        1280, 800,
        nullptr, nullptr, hInst, nullptr
    );

    if (!hMain) {
        spdlog::error("Failed to create main window");
        return 1;
    }

    ShowWindow(hMain, nCmdShow);
    UpdateWindow(hMain);

    // ─── Step 5: WebView2 Bridge ──────────────────
    WinWebView2Bridge wvBridge;
    wvBridge.setOnWebMessageReceived([&bridge](const std::string& msg) {
        auto reply = bridge.handleMessage(msg);
        // TODO(M2): post reply back to webview
        spdlog::debug("Bridge reply: {}", reply.substr(0, 200));
    });

    char exeDir[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, exeDir, MAX_PATH);
    std::string exeStr(exeDir);
    auto lastSlash = exeStr.find_last_of("\\/");
    std::string baseDir = (lastSlash != std::string::npos)
                          ? exeStr.substr(0, lastSlash) : "";
    std::string htmlPath = baseDir + "\\..\\frontend\\dist\\index.html";

    if (!wvBridge.initialize(hMain, htmlPath)) {
        spdlog::warn("WebView2 stub initialized in fallback mode");
        // 不退出——主窗口仍然可用
    }

    // ─── Step 6: 消息循环 ────────────────────────
    spdlog::info("Entering message loop...");

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    spdlog::info("Application exit. Code={}", (int)msg.wParam);
    return (int)msg.wParam;
}
