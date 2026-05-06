/**
 * @file main.cpp
 * @brief Knowledge Desktop M2 Entry Point
 *
 * V3.1 单进程架构启动流程:
 *   1. 初始化日志
 *   2. 获取应用数据目录
 *   3. AppCore::initialize() — 打开数据库 + 创建所有 Manager
 *   4. MainWindow::create() — Win32 三栏布局
 *   5. 注册 KB 变更回调（自动刷新 UI）
 *   6. 进入消息循环
 */

// Engine
#include "engine/app_core.h"
#include "engine/managers/kb_manager.h"
#include "engine/managers/doc_manager.h"
#include "utils/logger.h"

// UI
#include "ui/windows/main_window.h"

extern "C" {
#include <spdlog/spdlog.h>
}

#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#endif

namespace kb {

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

} // namespace kb

// ============================================================
// Entry Point
// ============================================================
int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int nCmdShow) {
    using namespace kb;

    // ─── Step 1: 日志初始化 ──────────────
    std::string logDir = getAppDataDir();
#ifdef _WIN32
    CreateDirectoryA(logDir.c_str(), nullptr);
#endif
    initLogger(logDir);

    spdlog::info("========================================");
    spdlog::info("Knowledge Desktop v0.2-M2 starting...");
    spdlog::info("App data dir: {}", logDir);

    // ─── Step 2: 引擎初始化 ──────────────
    if (!AppCore::get().initialize(logDir)) {
        spdlog::error("AppCore initialization failed!");
        MessageBoxW(nullptr,
            L"Engine init failed. Check app data directory.",
            L"Knowledge Desktop", MB_OK | MB_ICONERROR);
        return 1;
    }

    // ─── Step 3: 注册数据变更回调 ─────────
    // 当知识库列表变化时，MainWindow 自动刷新侧边栏
    auto* mainWindow = new MainWindow();

    // ─── Step 4: 创建主窗口 ──────────────
    if (!mainWindow->create(hInst, nCmdShow)) {
        spdlog::error("Failed to create main window");
        AppCore::get().shutdown();
        return 1;
    }

    // Step 5: 设置 KB 变更自动刷新
    AppCore::get().getKBManager().onKBChanged([mainWindow]() {
        mainWindow->refreshKBList();
    });

    AppCore::get().getDocManager().onDocChanged([mainWindow]() {
        auto* kb = AppCore::get().getKBManager().currentKB();
        if (kb) mainWindow->refreshDocList(kb->id);
    });

    // ─── Step 6: 消息循环 ──────────────
    spdlog::info("Entering message loop...");

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    // 清理
    delete mainWindow;

    spdlog::info("Application exit. Code={}", (int)msg.wParam);
    return (int)msg.wParam;
}
