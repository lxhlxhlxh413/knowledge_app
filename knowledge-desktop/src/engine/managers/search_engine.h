/**
 * @file search_engine.h
 * @brief ISearchEngine 接口 + SearchEngine（M2 FTS5 基础实现）
 */
#pragma once
#include <string>
#include <vector>
#include "engine/managers/doc_manager.h"
#include "engine/managers/kb_manager.h"

namespace kb {

struct SearchHit {
    std::string docId;
    std::string title;
    std::string snippet;     // 高亮摘要
    double      score       = 0.0;
};

struct SearchResult {
    std::vector<SearchHit> hits_;
    int64_t              total_   = 0;
    int                 timeMs_  = 0;
};

class ISearchEngine {
public:
    virtual ~ISearchEngine() = default;
    // 关键词全文搜索 (FTS5)
    virtual SearchResult keywordSearch(
        const std::string& query,
        const std::string* kbId = nullptr,
        int page = 1, int size = 20) = 0;
};

class SearchEngine : public ISearchEngine {
public:
    explicit SearchEngine(class Database* db);
    ~SearchEngine() override = default;

    SearchResult keywordSearch(const std::string& query,
                               const std::string* kbId,
                               int page, int size) override;

private:
    class Database* db_;
};

} // namespace kb
