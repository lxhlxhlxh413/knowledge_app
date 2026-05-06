#pragma once
#include <string>
#include <functional>
#include <vector>
namespace kb{ struct ChatMessage{ std::string role,content; }; using ChatMessages=std::vector<ChatMessage>; class LLMService{ public: void chatStream(const ChatMessages& msgs,std::function<void(std::string)> onToken,std::function<void()> onComplete); bool loadModel(const std::string& modelPath); void unloadModel(); }; }
