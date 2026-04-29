/**
 * @file database.cpp
 * @brief SQLite implementation + complete schema DDL for all tables
 */
#include "core/storage/database.h"
#include "utils/logger.h"
extern "C" {
#include <sqlite3.h>
}

namespace kb {

// ════════════════════════════════════════════════════════════
//  Schema DDL — All 11 Tables
// ════════════════════════════════════════════════════════════
static const char* SCHEMA_SQL[] = {
    // 1: Knowledge Bases
R"(
CREATE TABLE IF NOT EXISTS knowledge_bases (
    id           TEXT PRIMARY KEY,
    name         TEXT NOT NULL,
    description  TEXT DEFAULT '',
    icon         TEXT DEFAULT '📚',
    storage_path TEXT NOT NULL UNIQUE,
    is_encrypted INTEGER DEFAULT 0,
    created_at   TEXT NOT NULL,
    updated_at   TEXT NOT NULL
);
)",

    // 2: Documents + Indexes
R"(
CREATE TABLE IF NOT EXISTS documents (
    id            TEXT PRIMARY KEY,
    kb_id         TEXT NOT NULL REFERENCES knowledge_bases(id) ON DELETE CASCADE,
    folder_id     TEXT REFERENCES folders(id) ON DELETE SET NULL,
    title         TEXT NOT NULL DEFAULT '',
    file_type     TEXT NOT NULL DEFAULT '',
    file_path     TEXT NOT NULL DEFAULT '',
    file_size     INTEGER DEFAULT 0,
    raw_content   TEXT DEFAULT '',
    content_hash  TEXT DEFAULT '',
    metadata      TEXT DEFAULT '{}',
    author        TEXT DEFAULT '',
    keywords      TEXT DEFAULT '',
    summary       TEXT DEFAULT '',
    custom_fields TEXT DEFAULT '{}',
    is_favorite   INTEGER DEFAULT 0,
    is_trashed    INTEGER DEFAULT 0,
    created_at    TEXT NOT NULL,
    updated_at    TEXT NOT NULL
);
CREATE INDEX IF NOT EXISTS idx_docs_kb       ON documents(kb_id);
CREATE INDEX IF NOT EXISTS idx_docs_folder   ON documents(folder_id);
CREATE INDEX IF NOT EXISTS idx_docs_hash     ON documents(content_hash);
CREATE INDEX IF NOT EXISTS idx_docs_trashed  ON documents(is_trashed);
CREATE INDEX IF NOT EXISTS idx_docs_updated  ON documents(updated_at DESC);
)",

    // 3: FTS5 Full-Text Search Virtual Table
R"(
CREATE VIRTUAL TABLE IF NOT EXISTS fts_docs USING fts5(
    kb_id, title, content, file_type,
    content=documents,
    content_rowid=rowid
);
)",

    // 4: Folders (adjacency list tree)
R"(
CREATE TABLE IF NOT EXISTS folders (
    id         TEXT PRIMARY KEY,
    kb_id      TEXT NOT NULL REFERENCES knowledge_bases(id) ON DELETE CASCADE,
    parent_id  TEXT REFERENCES folders(id) ON DELETE CASCADE,
    name       TEXT NOT NULL,
    sort_order INTEGER DEFAULT 0,
    created_at TEXT NOT NULL
);
CREATE INDEX IF NOT EXISTS idx_folders_kb     ON folders(kb_id);
CREATE INDEX IF NOT EXISTS idx_folders_parent ON folders(parent_id);
)",

    // 5: Tags
R"(
CREATE TABLE IF NOT EXISTS tags (
    id         TEXT PRIMARY KEY,
    kb_id      TEXT NOT NULL REFERENCES knowledge_bases(id) ON DELETE CASCADE,
    name       TEXT NOT NULL,
    color      TEXT DEFAULT '#808080',
    group_name TEXT DEFAULT '',
    created_at TEXT NOT NULL,
    UNIQUE(kb_id, name)
);
CREATE INDEX IF NOT EXISTS idx_tags_kb ON tags(kb_id);
)",

    // 6: Document ↔ Tag (M:N)
R"(
CREATE TABLE IF NOT EXISTS document_tags (
    doc_id TEXT NOT NULL REFERENCES documents(id) ON DELETE CASCADE,
    tag_id TEXT NOT NULL REFERENCES tags(id)     ON DELETE CASCADE,
    PRIMARY KEY(doc_id, tag_id)
);
)",

    // 7: Bidirectional Links
R"(
CREATE TABLE IF NOT EXISTS links (
    id            TEXT PRIMARY KEY,
    source_doc_id TEXT NOT NULL REFERENCES documents(id) ON DELETE CASCADE,
    target_doc_id TEXT NOT NULL REFERENCES documents(id) ON DELETE CASCADE,
    link_text     TEXT DEFAULT '',
    link_type     TEXT DEFAULT 'wiki',
    created_at    TEXT NOT NULL
);
CREATE INDEX IF NOT EXISTS idx_links_source ON links(source_doc_id);
CREATE INDEX IF NOT EXISTS idx_links_target ON links(target_doc_id);
)",

    // 8: Document Versions
R"(
CREATE TABLE IF NOT EXISTS document_versions (
    id          TEXT PRIMARY KEY,
    doc_id      TEXT NOT NULL REFERENCES documents(id) ON DELETE CASCADE,
    version_num INTEGER NOT NULL,
    content     TEXT DEFAULT '',
    diff_data   TEXT DEFAULT '',
    created_at  TEXT NOT NULL
);
CREATE INDEX IF NOT EXISTS idx_ver_doc ON document_versions(doc_id, version_num DESC);
)",

    // 9: AI Chat Sessions
R"(
CREATE TABLE IF NOT EXISTS chat_sessions (
    id         TEXT PRIMARY KEY,
    kb_id      TEXT NOT NULL REFERENCES knowledge_bases(id),
    title      TEXT DEFAULT '',
    model_name TEXT DEFAULT '',
    created_at TEXT NOT NULL,
    updated_at TEXT NOT NULL
);
)",

    // 10: AI Chat Messages
R"(
CREATE TABLE IF NOT EXISTS chat_messages (
    id          TEXT PRIMARY KEY,
    session_id  TEXT NOT NULL REFERENCES chat_sessions(id) ON DELETE CASCADE,
    role        TEXT NOT NULL,
    content     TEXT NOT NULL DEFAULT '',
    sources     TEXT DEFAULT '[]',
    token_count INTEGER DEFAULT 0,
    created_at  TEXT NOT NULL
);
CREATE INDEX IF NOT EXISTS idx_msgs_session ON chat_messages(session_id);
)",

    // 11: Settings (key-value store)
R"(
CREATE TABLE IF NOT EXISTS settings (
    key   TEXT PRIMARY KEY,
    value TEXT NOT NULL DEFAULT ''
);
)",

    nullptr  // sentinel - marks end of array
};

// ════════════════════════════════════════════════════════════
//  Database Implementation
// ════════════════════════════════════════════════════════════

Database::~Database() { close(); }

bool Database::open(const std::string& dbPath) {
    if (db_) return false;
    int rc = sqlite3_open(dbPath.c_str(), &db_);
    if (rc != SQLITE_OK) { LOG_ERROR("sqlite3_open failed: {} {}", dbPath, sqlite3_errmsg(db_)); db_ = nullptr; return false; }
    path_ = dbPath;
    exec("PRAGMA journal_mode=WAL");
    exec("PRAGMA foreign_keys=ON");
    LOG_INFO("Database opened: {}", dbPath);
    return true;
}

void Database::close() {
    if (db_) { sqlite3_close(db_); db_ = nullptr; LOG_INFO("Database closed"); }
    path_.clear();
}

bool Database::exec(const std::string& sql) {
    if (!db_) return false;
    char* err = nullptr;
    int rc = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &err);
    if (rc != SQLITE_OK && err) { LOG_ERROR("SQL exec error: {}", err); sqlite3_free(err); return false; }
    return true;
}

void Database::initSchema() {
    if (!db_) return;
    for (int i = 0; SCHEMA_SQL[i] != nullptr; ++i) {
        if (exec(SCHEMA_SQL[i])) LOG_DEBUG("Schema[{}] OK", i);
        else LOG_ERROR("Schema[{}] FAILED", i);
    }
    LOG_INFO("Schema initialization complete");
}

bool Database::transaction(std::function<bool()> fn) {
    if (!exec("BEGIN TRANSACTION")) return false;
    try {
        bool ok = fn();
        ok ? exec("COMMIT") : exec("ROLLBACK");
        return ok;
    } catch (...) { exec("ROLLBACK"); throw; }
}

} // namespace kb
