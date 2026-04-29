#pragma once
#include <string>
#include <functional>
namespace kb{ class RAGPipeline{ public: void query(const std::string& userQuestion,std::function<void(std::string)> onToken,std::function<void()> onComplete); }; }
