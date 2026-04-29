#pragma once
#include <string>
#include <functional>
namespace kb{ class FileWatcher{ public: void watch(const std::string& dir,std::function<void(std::string)> onNewFile); }; }
