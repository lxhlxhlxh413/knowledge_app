#pragma once
#include <string>
namespace kb{ class BackupManager{ public: bool createBackup(const std::string& kbPath,std::string& outBackupPath); bool restore(const std::string& backupPath); }; }
