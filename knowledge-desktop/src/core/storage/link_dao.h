#pragma once
#include <string>
#include "core/storage/database.h"
namespace kb {
struct Link{ std::string id,sourceDocId,targetDocId,linkText=""; std::string linkType="wiki",createdAt; };
class LinkDAO{ public: explicit LinkDAO(Database* d); bool insert(Link& l); bool remove(const std::string& sourceDocId,const std::string& targetDocId); private: Database* db_; }; }
