#pragma once
#include <string>
#include <vector>
#include "core/storage/database.h"
namespace kb {
struct Tag{ std::string id,kbId,name,color="#808080",groupName; std::string createdAt; };
class TagDAO{ public: explicit TagDAO(Database* d); bool insert(Tag& t); bool remove(const std::string&); std::vector<Tag> listByKB(const std::string&); bool addDocTag(const std::string& docId,const std::string& tagId); bool removeDocTag(const std::string&,const std::string&); private: Database* db_; }; }
