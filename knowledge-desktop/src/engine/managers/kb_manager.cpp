/**
 * @file kb_manager.cpp
 * @brief KBManager 实现 — 对接 KnowledgeDAO
 */
#include "engine/managers/kb_manager.h"
#include "core/storage/database.h"
#include "core/storage/knowledge_dao.h"
#include "utils/logger.h"

extern "C" {
#include <spdlog/spdlog.h>
}

#ifdef _WIN32
#include <windows.h>
#include <shlwapi.h>
#pragma comment(lib, "shlwapi.lib")
#endif

namespace kb {

// ─── 构造 ──────────────────────────────────
KBManager::KBManager(Database* db) : db_(db) {
    dao_ = std::make_unique<KnowledgeDAO>(db);
    spdlog::info("KBManager created");
}

// ─── DAO → KbInfo 转换 ─────────────────────
KbInfo KBManager::toKbInfo(const KnowledgeBase& raw) {
    KbInfo info;
    info.id          = raw.id;
    info.name        = raw.name;
    info.description = raw.description;
    info.icon        = raw.icon;
    info.storagePath = raw.storagePath;
    info.isEncrypted = raw.isEncrypted;
    info.docCount    = raw.docCount;
    info.createdAt   = raw.createdAt;
    info.updatedAt   = raw.updatedAt;
    return info;
}

// ─── create ────────────────────────────────
Result<KbInfo> KBManager::create(
    const std::string& name, const std::string& storagePath,
    const std::string& description, const std::string& icon)
{
    // 1. 校验名称
    if (name.empty() || name.size() > 50)
        return Result<KbInfo>::fail("名称必填且不超过50字符");
    for (char c : name) {
        if (c == '/' || c == '\\' || c == ':' || c == '*' ||
            c == '?' || c == '"' || c == '<' || c == '>' || c == '|')
            return Result<KbInfo>::fail("名称不允许包含 /\\:*?\"<>|");
    }

    // 2. 校验路径
    if (storagePath.empty())
        return Result<KbInfo>::fail("存储路径必填");

    // 检查路径是否已被使用
    auto existing = dao_->findByPath(storagePath);
    if (existing.has_value())
        return Result<KbInfo>::fail("该路径下已存在知识库: " + existing->name);

    // 3. 创建目录结构
#ifdef _WIN32
    // 主目录
    if (!CreateDirectoryA(storagePath.c_str(), nullptr)) {
        if (GetLastError() != ERROR_ALREADY_EXISTS)
            return Result<KbInfo>::fail("无法创建目录: " + storagePath);
    }
    // 子目录
    std::string subdirs[] = {"\\files", "\\vectors", "\\models", "\\backups"};
    for (auto& sd : subdirs)
        CreateDirectoryA((storagePath + sd).c_str(), nullptr);
#else
    // TODO: POSIX mkdir
#endif

    // 4. 写入数据库
    KnowledgeBase raw;
    raw.name        = name;
    raw.description = description;
    raw.icon        = icon.empty() ? "\xF0\x9F\x93\x9A" : icon;  // 📚
    raw.storagePath = storagePath;

    if (!dao_->create(raw))
        return Result<KbInfo>::fail("数据库写入失败");

    spdlog::info("KB created: {} @ {}", name, storagePath);

    // 5. 通知 UI 刷新
    if (changeCb_) changeCb_;

    return Result<KbInfo>::success(toKbInfo(raw));
}

// ─── listAll ──────────────────────────────
std::vector<KbInfo> KBManager::listAll() {
    auto rawList = dao_->listAll();
    std::vector<KbInfo> result;
    result.reserve(rawList.size());
    for (auto& r : rawList)
        result.push_back(toKbInfo(r));
    return result;
}

// ─── open ─────────────────────────────────
Result<KbInfo> KBManager::open(const std::string& kbId) {
    auto opt = dao_->findById(kbId);
    if (!opt.has_value())
        return Result<KbInfo>::fail("知识库不存在: " + kbId);

    currentKb_ = std::make_unique<KbInfo>(toKbInfo(*opt));
    dao_->touch(kbId);  // 更新 updated_at

    spdlog::info("KB opened: {}", currentKb_->name);
    return Result<KbInfo>::success(*currentKb_);
}

// ─── remove ───────────────────────────────
Result<void> KBManager::remove(const std::string& kbId, bool hardDelete) {
    // 如果删除的是当前打开的，先关闭
    if (currentKb_ && currentKb_->id == kbId)
        currentKb_.reset();

    if (!dao_->remove(kbId, hardDelete))
        return Result<void>::fail("删除失败（可能不存在）");

    spdlog::info("KB removed: {} (hard={})", kbId, hardDelete);

    if (changeCb_) changeCb_;
    return Result<void>::success();
}

// ─── update ──────────────────────────────
Result<void> KBManager::update(const std::string& kbId,
                               const std::string* name,
                               const std::string* description,
                               const std::string* icon)
{
    auto opt = dao_->findById(kbId);
    if (!opt.has_value())
        return Result<void>::fail("知识库不存在");

    if (name)        opt->name        = *name;
    if (description) opt->description = *description;
    if (icon)        opt->icon        = *icon;

    if (!dao_->update(*opt))
        return Result<void>::fail("更新失败");

    // 如果更新的是当前打开的，同步内存
    if (currentKb_ && currentKb_->id == kbId) {
        if (name)        currentKb_->name        = *name;
        if (description) currentKb_->description = *description;
        if (icon)        currentKb_->icon        = *icon;
    }

    if (changeCb_) changeCb_;
    return Result<void>::success();
}

// ─── currentKB ────────────────────────────
KbInfo* KBManager::currentKB() {
    return currentKb_.get();
}

// ─── onKBChanged ─────────────────────────
void KBManager::onKBChanged(ChangeCallback cb) {
    changeCb_ = std::move(cb);
}

} // namespace kb
