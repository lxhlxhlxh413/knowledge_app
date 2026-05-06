#include "core/storage/tag_dao.h"
#include "utils/uuid_generator.h"
namespace kb {
TagDAO::TagDAO(Database* d):db_(d){}
bool TagDAO::insert(Tag& t){ if(t.id.empty()) t.id=UuidGenerator::generate(); return true; }
bool TagDAO::remove(const std::string&){ return true; }
std::vector<Tag> TagDAO::listByKB(const std::string&){ return {}; }
bool TagDAO::addDocTag(const std::string&,const std::string&){ return true; }
bool TagDAO::removeDocTag(const std::string&,const std::string&){ return true; }
}
