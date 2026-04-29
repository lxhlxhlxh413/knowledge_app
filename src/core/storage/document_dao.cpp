#include "core/storage/document_dao.h"
#include "utils/uuid_generator.h"
extern "C" {
#include <sqlite3.h>
}
namespace kb {
DocumentDAO::DocumentDAO(Database* db):db_(db){}
bool DocumentDAO::insert(Document& d){ if(d.id.empty()) d.id=UuidGenerator::generate(); return true; }
std::optional<Document> DocumentDAO::findById(const std::string&){ return std::nullopt; }
std::vector<Document> DocumentDAO::listByKB(const std::string&,const std::string&,bool,int,int,const std::string&,bool){ return {}; }
bool DocumentDAO::update(const Document&){ return true; } bool DocumentDAO::trash(const std::string&){ return true; } bool DocumentDAO::remove(const std::string&){ return true; } int DocumentDAO::countByKB(const std::string&,bool){ return 0; }
}
