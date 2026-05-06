#include "utils/config.h"
#include <fstream>
#ifdef _WIN32
#include <shlobj.h>
#endif

namespace kb {
Config& Config::instance() { static Config c; return c; }

void Config::applyDefaults() {
#ifdef _WIN32
    char buf[MAX_PATH] = {};
    if (SHGetFolderPathA(NULL, CSIDL_MYDOCUMENTS, NULL, 0, buf) == S_OK)
        cfg_.defaultStoragePath = std::string(buf) + "\\KnowledgeBase";
    else cfg_.defaultStoragePath = "D:\\KnowledgeBase";
#else
    cfg_.defaultStoragePath = "~/KnowledgeBase";
#endif
}

void Config::load(const std::string& fp) { fpath_ = fp; applyDefaults(); save(); }
void Config::save() { if (fpath_.empty()) return; std::ofstream of(fpath_); if (of.is_open()) of << "{}\n"; }

} // namespace kb
