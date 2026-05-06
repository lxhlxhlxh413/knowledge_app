/**
 * @file app_core.cpp
 * @brief AppCore 实现 — 初始化/关闭/Manager 持有
 */
#include "engine/app_core.h"
#include "engine/managers/kb_manager.h"
#include "engine/managers/doc_manager.h"
#include "engine/managers/folder_manager.h"
#include "engine/managers/tag_manager.h"
#include "engine/managers/search_engine.h"
#include "core/storage/database.h"
#include "utils/logger.h"

extern "C" {
#include <spdlog/spdlog.h>
}

namespace kb {

// ─── PIMPL 实现 ──────────────────────────────
struct AppCore::Impl {
    std::string appDataDir_;
    bool ready_ = false;

    // 存储
    std::unique_ptr<Database> db_;

    // Managers（按依赖顺序：DB → KB → Doc → Folder → Tag → Search）
    std::unique_ptr<KBManager>      kbMgr_;
    std::unique_ptr<DocManager>     docMgr_;
    std::unique_ptr<FolderManager>  folderMgr_;
    std::unique_ptr<TagManager>     tagMgr_;
    std::unique_ptr<SearchEngine>   searchEngine_;
};

// ─── 单例访问 ──────────────────────────────
AppCore& AppCore::get() {
    static AppCore instance;
    return instance;
}

// ─── 初始化 ────────────────────────────────
bool AppCore::initialize(const std::string& appDataDir) {
    if (impl_ && impl_->ready_) {
        spdlog::warn("AppCore already initialized");
        return true;
    }

    impl_ = std::make_unique<Impl>();
    impl_->appDataDir_ = appDataDir;

    spdlog::info("=== AppCore initializing ===");
    spdlog::info("App data dir: {}", appDataDir);

    // 1. 打开主数据库
    impl_->db_ = std::make_unique<Database>();
    std::string dbPath = appDataDir + "\\app.kdb";
    if (!impl_->db_->open(dbPath)) {
        spdlog::error("Failed to open database: {}", dbPath);
        impl_.reset();
        return false;
    }
    impl_->db_->initSchema();
    spdlog::info("Database ready: {}", dbPath);

    // 2. 创建 Manager 实例（按顺序，后者可能引用前者）
    impl_->kbMgr_       = std::make_unique<KBManager>(impl_->db_.get());
    impl_->docMgr_      = std::make_unique<DocManager>(impl_->db_.get());
    impl_->folderMgr_   = std::make_unique<FolderManager>(impl_->db_.get());
    impl_->tagMgr_      = std::make_unique<TagManager>(impl_->db_.get());
    impl_->searchEngine_= std::make_unique<SearchEngine>(impl_->db_.get());

    impl_->ready_ = true;

    spdlog::info("=== AppCore initialized OK ===");
    return true;
}

// ─── 关闭 ──────────────────────────────────
void AppCore::shutdown() {
    if (!impl_) return;

    spdlog::info("=== AppCore shutting down ===");

    // 反序销毁
    impl_->searchEngine_.reset();
    impl_->tagMgr_.reset();
    impl_->folderMgr_.reset();
    impl_->docMgr_.reset();
    impl_->kbMgr_.reset();

    if (impl_->db_) {
        impl_->db_->close();
        impl_->db_.reset();
    }

    impl_->ready_ = false;
    impl_.reset();

    spdlog::info("AppCore shutdown complete");
}

bool AppCore::isReady() const {
    return impl_ && impl_->ready_;
}

const std::string& AppCore::appDataDir() const {
    static const std::string EMPTY;
    return impl_ ? impl_->appDataDir_ : EMPTY;
}

// ─── Manager 访问器 ─────────────────────────
IKBManager& AppCore::getKBManager()     { return *impl_->kbMgr_; }
IDocManager& AppCore::getDocManager()    { return *impl_->docMgr_; }
IFolderManager& AppCore::getFolderManager() { return *impl_->folderMgr_; }
ITagManager& AppCore::getTagManager()    { return *impl_->tagMgr_; }
ISearchEngine& AppCore::getSearchEngine() { return *impl_->searchEngine_; }

} // namespace kb
