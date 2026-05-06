/**
 * @file app_core.h
 * @brief AppCore — 全局服务定位器（Service Locator）
 *
 * 单例入口，持有所有 Manager 实例。
 * UI 层通过 AppCore::get().getKBManager() 等方法访问引擎功能。
 * 内部使用 PIMPL 隐藏实现细节，降低编译耦合。
 */
#pragma once
#include <string>
#include <memory>

namespace kb {

// 前置声明各 Manager 接口
class IKBManager;
class IDocManager;
class IFolderManager;
class ITagManager;
class ISearchEngine;

class AppCore {
public:
    static AppCore& get();

    // 初始化引擎（main.cpp 启动时调用一次）
    bool initialize(const std::string& appDataDir);

    // 关闭引擎（WM_DESTROY 时调用）
    void shutdown();

    // 是否已初始化
    bool isReady() const;

    // 获取应用数据目录
    const std::string& appDataDir() const;

    // ─── Manager 访问器 ──────────────────────
    IKBManager&     getKBManager();
    IDocManager&    getDocManager();
    IFolderManager& getFolderManager();
    ITagManager&    getTagManager();
    ISearchEngine&  getSearchEngine();

private:
    AppCore() = default;
    ~AppCore() = default;
    AppCore(const AppCore&) = delete;
    AppCore& operator=(const AppCore&) = delete;

    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace kb
