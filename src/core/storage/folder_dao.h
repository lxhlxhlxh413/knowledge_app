#pragma once
#include <string>
#include <vector>
#include <optional>
#include "core/storage/database.h"
namespace kb {
struct Folder{ std::string id,kbId,parentId,name; int sortOrder=0; std::string createdAt; };
class FolderDAO{ public: explicit FolderDAO(Database* db); bool insert(Folder& f); std::optional<Folder> findById(const std::string&); std::vector<Folder> getTree(const std::string& kbId); bool update(const Folder& f); bool remove(const std::string& id); private: Database* db_; }; }
