#pragma once
#include <string>
#include <vector>
#include <optional>
#include "core/storage/database.h"
namespace kb {
struct Document { std::string id,kbId,folderId,title,fileType,filePath; int64_t fileSize=0; std::string rawContent,contentHash,metadata,author,keywords,summary,customFields; bool isFavorite=false,isTrashed=false; std::string createdAt,updatedAt; };
class DocumentDAO { public: explicit DocumentDAO(Database* db); bool insert(Document& d); std::optional<Document> findById(const std::string& id); std::vector<Document> listByKB(const std::string& kbId,const std::string& folderId="",bool trashed=false,int page=1,int size=50,const std::string& sortBy="updated_at",bool desc=true); bool update(const Document& d); bool trash(const std::string& id); bool remove(const std::string& id); int countByKB(const std::string&,bool=false); private: Database* db_; }; }
