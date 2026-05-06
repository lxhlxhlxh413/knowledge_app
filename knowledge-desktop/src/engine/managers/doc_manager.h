/**
 * @file doc_manager.h
 * @brief IDocManager 接口 + DocManager 实现
 */
#pragma once
#include <string>
#include <vector>
#include <functional>
#include "engine/managers/kb_manager.h"  // 复用 Result<T>

namespace kb {

struct DocInfo {
    std::string id;
    std::string kbId;
    std::string folderId;
    std::string title;
    std::string fileType;       // 扩展名: .md, .txt, .pdf ...
    std::string filePath;
    int64_t     fileSize = 0;
    std::string rawContent;
    std::string contentHash;
    bool        isFavorite = false;
    bool        isTrashed  = false;
    std::string createdAt;
    std::string updatedAt;
};

struct PaginatedResult {
    std::vector<DocInfo> items_;
    int64_t totalCount_ = 0;
    int     page_       = 1;
    int     pageSize_   = 50;

    const std::vector<DocInfo>& items() const { return items_; }
    int64_t total() const { return totalCount_; }
};

class IDocManager {
public:
    virtual ~IDocManager() = default;

    // 导入文件到知识库
    virtual std::vector<Result<DocInfo>> import(
        const std::string& kbId,
        const std::vector<std::string>& filePaths,
        const std::string& folderId = "") = 0;

    // 分页列出知识库文档
    virtual PaginatedResult listByKb(
        const std::string& kbId,
        const std::string& folderId = "",
        int page = 1, int size = 50) = 0;

    // 获取单个文档（含内容）
    virtual Result<DocInfo> get(const std::string& docId) = 0;

    // 保存文档内容
    virtual Result<int> save(const std::string& docId, const std::string& content) = 0;

    // 删除/回收站
    virtual Result<void> remove(const std::string& docId, bool hardDelete = false) = 0;

    using ChangeCallback = std::function<void()>;
    virtual void onDocChanged(ChangeCallback cb) = 0;
};

class DocManager : public IDocManager {
public:
    explicit DocManager(class Database* db);
    ~DocManager() override = default;

    std::vector<Result<DocInfo>> import(
        const std::string&, const std::vector<std::string>&, const std::string&) override;
    PaginatedResult listByKb(const std::string&, const std::string&, int, int) override;
    Result<DocInfo> get(const std::string&) override;
    Result<int> save(const std::string&, const std::string&) override;
    Result<void> remove(const std::string&, bool) override;
    void onDocChanged(ChangeCallback cb) override;

private:
    class Database* db_;
    ChangeCallback changeCb_;

    static DocInfo toDocInfo(const class Document& raw);
};

} // namespace kb
