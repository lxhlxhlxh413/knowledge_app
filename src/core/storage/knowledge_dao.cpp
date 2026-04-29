/**
 * @file knowledge_dao.cpp
 * @brief Full CRUD implementation for knowledge_bases table
 */
#include "core/storage/knowledge_dao.h"
#include "utils/uuid_generator.h"
#include "utils/logger.h"
#include <ctime>
extern "C" {
#include <sqlite3.h>
}

namespace kb {

// ─── Helpers ──────────────────────────────────────────────
static std::string nowStr() {
    char buf[32]; time_t t = std::time(nullptr);
    std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%S", std::localtime(&t));
    return buf;
}

static KnowledgeBase rowToKB(sqlite3_stmt* s) {
    KnowledgeBase kb;
    kb.id          = (const char*)sqlite3_column_text(s, 0);
    kb.name        = (const char*)sqlite3_column_text(s, 1);
    kb.description = (const char*)sqlite3_column_text(s,2) ? (const char*)sqlite3_column_text(s,2) : "";
    kb.icon        = (const char*)sqlite3_column_text(s,3) ? (const char*)sqlite3_column_text(s,3) : "\xF0\x9F\x93\x9A";
    kb.storagePath = (const char*)sqlite3_column_text(s,4);
    kb.isEncrypted = sqlite3_column_int(s,5) != 0;
    kb.createdAt   = (const char*)sqlite3_column_text(s,6);
    kb.updatedAt   = (const char*)sqlite3_column_text(s,7);
    return kb;
}

static int docCountFor(sqlite3* db, const std::string& kbId) {
    sqlite3_stmt* st = nullptr;
    if (sqlite3_prepare_v2(db,"SELECT COUNT(*) FROM documents WHERE kb_id=? AND is_trashed=0",-1,&st,nullptr)!=SQLITE_OK) return 0;
    sqlite3_bind_text(st,1,kbId.c_str(),-1,SQLITE_TRANSIENT);
    int c = 0; if (sqlite3_step(st)==SQLITE_ROW) c=sqlite3_column_int(st,0);
    sqlite3_finalize(st); return c;
}

// ════════════════════════════════════════════════════════════

KnowledgeDAO::KnowledgeDAO(Database* db) : db_(db) {}

bool KnowledgeDAO::create(KnowledgeBase& kb) {
    if (!db_ || !db_->isOpen()) return false;
    kb.id = UuidGenerator::generate();
    auto now = nowStr(); kb.createdAt = now; kb.updatedAt = now;

    static const char* SQL =
        "INSERT INTO knowledge_bases(id,name,description,icon,storage_path,is_encrypted,created_at,updated_at)"
        " VALUES(?,?,?,?,?,?,?,?)";

    sqlite3_stmt* st = nullptr;
    if (sqlite3_prepare_v2(db_->rawHandle(),SQL,-1,&st,nullptr)!=SQLITE_OK) return false;
    #define BT(i,v) sqlite3_bind_text(st,i,(v).c_str(),-1,SQLITE_TRANSIENT)
    #define BI(i,v) sqlite3_bind_int(st,i,(v)?1:0)
    BT(1,kb.id); BT(2,kb.name); BT(3,kb.description); BT(4,kb.icon);
    BT(5,kb.storagePath); BI(6,kb.isEncrypted); BT(7,kb.createdAt); BT(8,kb.updatedAt);
    #undef BT; #undef BI

    bool ok = (sqlite3_step(st) == SQLITE_DONE);
    sqlite3_finalize(st);
    if (ok) LOG_INFO("KB created: {} ({})", kb.name, kb.id);
    else LOG_ERROR("KB insert failed: {}", sqlite3_errmsg(db_->rawHandle()));
    return ok;
}

std::optional<KnowledgeBase> KnowledgeDAO::findById(const std::string& id) {
    if (!db_ || !db_->isOpen()) return {};
    static const char* SQL = "SELECT id,name,description,icon,storage_path,is_encrypted,created_at,updated_at FROM knowledge_bases WHERE id=?";
    sqlite3_stmt* st=nullptr;
    if (sqlite3_prepare_v2(db_->rawHandle(),SQL,-1,&st,nullptr)!=SQLITE_OK) return {};
    sqlite3_bind_text(st,1,id.c_str(),-1,SQLITE_TRANSIENT);

    std::optional<KnowledgeBase> r;
    if (sqlite3_step(st)==SQLITE_ROW){ r=rowToKB(st); r->docCount=docCountFor(db_->rawHandle(),id); }
    sqlite3_finalize(st); return r;
}

std::optional<KnowledgeBase> KnowledgeDAO::findByPath(const std::string& path) {
    if (!db_||!db_->isOpen()) return {};
    static const char* SQL="SELECT id,name,description,icon,storage_path,is_encrypted,created_at,updated_at FROM knowledge_bases WHERE storage_path=?";
    sqlite3_stmt* st=nullptr;
    if (sqlite3_prepare_v2(db_->rawHandle(),SQL,-1,&st,nullptr)!=SQLITE_OK) return {};
    sqlite3_bind_text(st,1,path.c_str(),-1,SQLITE_TRANSIENT);
    std::optional<KnowledgeBase> r;
    if (sqlite3_step(st)==SQLITE_ROW) r=rowToKB(st);
    sqlite3_finalize(st); return r;
}

std::vector<KnowledgeBase> KnowledgeDAO::listAll() {
    std::vector<KnowledgeBase> list;
    if (!db_||!db_->isOpen()) return list;
    static const char* SQL="SELECT id,name,description,icon,storage_path,is_encrypted,created_at,updated_at FROM knowledge_bases ORDER BY updated_at DESC";
    sqlite3_stmt* st=nullptr;
    if (sqlite3_prepare_v2(db_->rawHandle(),SQL,-1,&st,nullptr)!=SQLITE_OK) return list;

    while (sqlite3_step(st)==SQLITE_ROW){
        auto kb=rowToKB(st);
        kb.docCount=docCountFor(db_->rawHandle(),kb.id);
        list.push_back(std::move(kb));
    }
    sqlite3_finalize(st); return list;
}

bool KnowledgeDAO::update(const KnowledgeBase& kb) {
    if (!db_||!db_->isOpen()) return false;
    static const char* SQL="UPDATE knowledge_bases SET name=?,description=?,icon=?,updated_at=? WHERE id=?";
    sqlite3_stmt* st=nullptr;
    if (sqlite3_prepare_v2(db_->rawHandle(),SQL,-1,&st,nullptr)!=SQLITE_OK) return false;
    sqlite3_bind_text(st,1,kb.name.c_str(),-1,SQLITE_TRANSIENT);
    sqlite3_bind_text(st,2,kb.description.c_str(),-1,SQLITE_TRANSIENT);
    sqlite3_bind_text(st,3,kb.icon.c_str(),-1,SQLITE_TRANSIENT);
    sqlite3_bind_text(st,4,nowStr().c_str(),-1,SQLITE_TRANSIENT);
    sqlite3_bind_text(st,5,kb.id.c_str(),-1,SQLITE_TRANSIENT);
    bool ok=(sqlite3_step(st)==SQLITE_DONE);
    sqlite3_finalize(st); return ok;
}

bool KnowledgeDAO::remove(const std::string& id,bool /*hardDelete*/) {
    if(!db_||!db_->isOpen()) return false;
    sqlite3_stmt* st=nullptr;
    if(sqlite3_prepare_v2(db_->rawHandle(),"DELETE FROM knowledge_bases WHERE id=?",-1,&st,nullptr)!=SQLITE_OK) return false;
    sqlite3_bind_text(st,1,id.c_str(),-1,SQLITE_TRANSIENT);
    bool ok=(sqlite3_step(st)==SQLITE_DONE);
    sqlite3_finalize(st); return ok;
}

bool KnowledgeDAO::touch(const std::string& id) {
    if (!db_||!db_->isOpen()) return false;
    sqlite3_stmt* st=nullptr;
    if (sqlite3_prepare_v2(db_->rawHandle(),"UPDATE knowledge_bases SET updated_at=? WHERE id=?",-1,&st,nullptr)!=SQLITE_OK) return false;
    sqlite3_bind_text(st,1,nowStr().c_str(),-1,SQLITE_TRANSIENT);
    sqlite3_bind_text(st,2,id.c_str(),-1,SQLITE_TRANSIENT);
    bool ok=(sqlite3_step(st)==SQLITE_DONE);
    sqlite3_finalize(st); return ok;
}

} // namespace kb
