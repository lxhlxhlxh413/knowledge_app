#include "core/storage/folder_dao.h"
#include "utils/uuid_generator.h"
namespace kb {
FolderDAO::FolderDAO(Database* db):db_(db){}
bool FolderDAO::insert(Folder& f){ if(f.id.empty()) f.id=UuidGenerator::generate(); return true; }
std::optional<Folder> FolderDAO::findById(const std::string&){ return std::nullopt; }
std::vector<Folder> FolderDAO::getTree(const std::string&){ return {}; }
bool FolderDAO::update(const Folder&){ return true; } bool FolderDAO::remove(const std::string&){ return true; }
}
