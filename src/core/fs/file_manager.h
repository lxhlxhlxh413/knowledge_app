#pragma once
#include <string>
namespace kb{ class FileManager{ public: bool importFile(const std::string& srcPath,const std::string& destDir,std::string& outDestPath); }; }
