/**
 * @file knowledge_dao.h
 * @brief Knowledge Base CRUD — complete implementation
 */
#pragma once
#include <string>
#include <vector>
#include <optional>
#include "core/storage/database.h"

namespace kb {

struct KnowledgeBase {
    std::string id, name, description, icon = "\xF0\x9F\x93\x9A"; // 📚
    std::string storagePath;
    bool isEncrypted = false;
    std::string createdAt, updatedAt;
    int docCount = 0;  // runtime computed
};

class KnowledgeDAO {
public:
    explicit KnowledgeDAO(Database* db);
    bool create(KnowledgeBase& kb);          // insert new record
    std::optional<KnowledgeBase> findById(const std::string& id);
    std::optional<KnowledgeBase> findByPath(const std::string& path);
    std::vector<KnowledgeBase> listAll();     // with doc_count
    bool update(const KnowledgeBase& kb);
    bool remove(const std::string& id, bool hardDelete = false);
    bool touch(const std::string& id);        // refresh updated_at

private:
    Database* db_;
};

} // namespace kb
