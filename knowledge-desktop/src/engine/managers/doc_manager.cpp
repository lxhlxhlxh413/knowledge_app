/**
 * @file doc_manager.cpp
 * @brief DocManager 实现 — 对接 DocumentDAO
 */
#include "engine/managers/doc_manager.h"
#include "core/storage/database.h"
#include "core/storage/document_dao.h"
#include "utils/logger.h"
#include <ctime>

extern "C" {
#include <spdlog/spdlog.h>
}

#ifdef _WIN32
#include <windows.h>
#include <shlwapi.h>
#pragma comment(lib, "shlwapi.lib")
#endif

namespace kb {

DocManager::DocManager(Database* db) : db_(db) {
    spdlog::info("DocManager created");
}

// ─── Document → DocInfo 转换 ──────────────
DocInfo DocManager::toDocInfo(const Document& d) {
    DocInfo info;
    info.id         = d.id;
    info.kbId       = d.kbId;
    info.folderId   = d.folderId;
    info.title      = d.title;
    info.fileType   = d.fileType;
    info.filePath   = d.filePath;
    info.fileSize   = d.fileSize;
    info.rawContent = d.rawContent;
    info.contentHash = d.contentHash;
    info.isFavorite = d.isFavorite;
    info.isTrashed  = d.isTrashed;
    info.createdAt  = d.createdAt;
    info.updatedAt  = d.updatedAt;
    return info;
}

// ─── import ───────────────────────────────
std::vector<Result<DocInfo>> DocManager::import(
    const std::string& kbId,
    const std::vector<std::string>& filePaths,
    const std::string& /*folderId*/)
{
    // TODO(M3): 完整导入流程（Parser + FTS 索引）
    // M2 版本：基础文件拷贝 + 数据库记录
    class DocumentDAO dao(db_);
    std::vector<Result<DocInfo>> results;

    for (const auto& srcPath : filePaths) {
        // 检查文件是否存在
#ifdef _WIN32
        DWORD attr = GetFileAttributesA(srcPath.c_str());
        if (attr == INVALID_FILE_ATTRIBUTES) {
            results.push_back(Result<DocInfo>::fail("文件不存在: " + srcPath));
            continue;
        }
#else
        // TODO POSIX
#endif

        // 提取文件名作为标题
        std::string title = srcPath;
        auto pos = srcPath.find_last_of("\\/");
        if (pos != std::string::npos)
            title = srcPath.substr(pos + 1);

        // 提取扩展名
        std::string fileType;
        auto dotPos = title.rfind('.');
        if (dotPos != std::string::npos)
            fileType = title.substr(dotPos);

        // M2 简化：直接读取文件内容（仅文本文件）
        std::string content;
        FILE* f = fopen(srcPath.c_str(), "rb");
        if (f) {
            fseek(f, 0, SEEK_END);
            long sz = ftell(f);
            fseek(f, 0, SEEK_SET);
            if (sz > 0 && sz < 10 * 1024 * 1024) {  // 限制 10MB
                content.resize(sz);
                fread(&content[0], 1, sz, f);
            }
            fclose(f);
        }

        // 构建文档对象并插入数据库
        Document d;
        d.kbId       = kbId;
        d.title      = title;
        d.fileType   = fileType;
        d.filePath   = srcPath;
        d.rawContent = content;

        if (dao.insert(d)) {
            DocInfo info = toDocInfo(d);
            results.push_back(Result<DocInfo>::success(std::move(info)));
            spdlog::info("Doc imported: {}", title);
        } else {
            results.push_back(Result<DocInfo>::fail("数据库写入失败: " + title));
        }
    }

    if (changeCb_) changeCb_;
    return results;
}

// ─── listByKb ────────────────────────────
PaginatedResult DocManager::listByKb(
    const std::string& kbId,
    const std::string& /*folderId*/,
    int page, int size)
{
    DocumentDAO dao(db_);
    PaginatedResult result;
    result.page_     = page;
    result.pageSize_ = size;

    auto docs = dao.listByKB(kbId, "", false, page, size);
    result.totalCount_ = dao.countByKB(kbId, false);

    for (auto& d : docs)
        result.items_.push_back(toDocInfo(d));

    return result;
}

// ─── get ─────────────────────────────────
Result<DocInfo> DocManager::get(const std::string& docId) {
    DocumentDAO dao(db_);
    auto opt = dao.findById(docId);
    if (!opt.has_value())
        return Result<DocInfo>::fail("文档不存在");
    return Result<DocInfo>::success(toDocInfo(*opt));
}

// ─── save ────────────────────────────────
Result<int> DocManager::save(const std::string& docId, const std::string& content) {
    DocumentDAO dao(db_);
    auto opt = dao.findById(docId);
    if (!opt.has_value())
        return Result<int>::fail("文档不存在");

    opt->rawContent = content;

    char buf[32];
    time_t t = std::time(nullptr);
    std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%S", std::localtime(&t));
    opt->updatedAt = buf;

    if (!dao.update(*opt))
        return Result<int>::fail("保存失败");

    spdlog::debug("Doc saved: {}", docId);

    // TODO(M3): 写入 document_versions 快照
    // TODO(M3): 标记 FTS 索引 dirty

    static int verNum = 0;  // M2 stub
    return Result<int>::success(++verNum);
}

// ─── remove ──────────────────────────────
Result<void> DocManager::remove(const std::string& docId, bool hardDelete) {
    DocumentDAO dao(db_);
    bool ok = hardDelete ? dao.remove(docId) : dao.trash(docId);
    if (!ok)
        return Result<void>::fail("删除失败");
    if (changeCb_) changeCb_;
    return Result<void>::success();
}

void DocManager::onDocChanged(ChangeCallback cb) { changeCb_ = std::move(cb); }

} // namespace kb
