#include "core/storage/link_dao.h"
#include "utils/uuid_generator.h"
namespace kb {
LinkDAO::LinkDAO(Database* d):db_(d){}
bool LinkDAO::insert(Link& l){ if(l.id.empty()) l.id=UuidGenerator::generate(); return true; }
bool LinkDAO::remove(const std::string&,const std::string&){ return true; }
}
