#include "core/ai/llm_service.h"
namespace kb{ void LLMService::chatStream(const ChatMessages&,std::function<void(std::string)>,std::function<void()>){} bool LLMService::loadModel(const std::string&){ return true; } void LLMService::unloadModel(){} }
