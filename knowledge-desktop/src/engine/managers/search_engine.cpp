/**
 * @file search_engine.cpp
 * @brief SearchEngine 实现 — FTS5 全文搜索
 */
#include "engine/managers/search_engine.h"
#include "core/storage/database.h"
#include "utils/logger.h"
#include <ctime>

extern "C" {
#include <sqlite3.h>
#include <spdlog/spdlog.h>
}

namespace kb {

SearchEngine::SearchEngine(Database* db) : db_(db) {
    spdlog::info("SearchEngine created");
}

SearchResult SearchEngine::keywordSearch(
    const std::string& query, const std::string* kbId,
    int /*page*/, int /*size*/)
{
    SearchResult result;

    if (!db_ || !db_->isOpen())
        return result;

    clock_t start = clock();

    // FTS5 搜索
    std::string sql;
    if (kbId && !kbId->empty()) {
        sql = "SELECT d.id, d.title, highlight(fts_docs, 2, '[', ']'), rank "
              "FROM fts_docs JOIN documents d ON fts_docs.rowid=d.rowid "
              "WHERE fts_docs MATCH ? AND d.kb_id=? AND d.is_trashed=0 "
              "ORDER BY rank LIMIT 50";
    } else {
        sql = "SELECT d.id, d.title, highlight(fts_docs, 2, '[', ']'), rank "
              "FROM fts_docs JOIN documents d ON fts_docs.rowid=d.rowid "
              "WHERE fts_docs MATCH ? AND d.is_trashed=0 "
              "ORDER BY rank LIMIT 50";
    }

    sqlite3_stmt* st = nullptr;
    if (sqlite3_prepare_v2(db_->rawHandle(), sql.c_str(), -1, &st, nullptr) != SQLITE_OK) {
        spdlog::error("FTS prepare failed: {}", sqlite3_errmsg(db_->rawHandle()));
        result.timeMs_ = (int)((clock() - start) * 1000 / CLOCKS_PER_SEC);
        return result;
    }

    // 绑定查询参数（FTS5 用简单 MATCH，不做特殊字符转义——M3 完善）
    sqlite3_bind_text(st, 1, query.c_str(), -1, SQLITE_TRANSIENT);
    if (kbId && !kbId->empty())
        sqlite3_bind_text(st, 2, kbId->c_str(), -1, SQLITE_TRANSIENT);

    while (sqlite3_step(st) == SQLITE_ROW) {
        SearchHit hit;
        hit.docId   = (const char*)sqlite3_column_text(st, 0);
        hit.title   = (const char*)sqlite3_column_text(st, 1) ? (const char*)sqlite3_column_text(st, 1) : "";
        hit.snippet = (const char*)sqlite3_column_text(st, 2) ? (const char*)sqlite3_column_text(st, 2) : "";
        hit.score   = sqlite3_column_double(st, 3);
        result.hits_.push_back(std::move(hit));
    }

    sqlite3_finalize(st);

    result.total_ = result.hits_.size();  // TODO: COUNT 查询获取精确总数
    result.timeMs_ = (int)((clock() - start) * 1000 / CLOCKS_PER_SEC);

    spdlog::debug("FTS search: '{}' → {} hits in {}ms", query, result.hits_.size(), result.timeMs_);
    return result;
}

} // namespace kb
