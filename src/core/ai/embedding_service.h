#pragma once
#include <string>
#include <vector>
namespace kb{ class EmbeddingService{ public: std::vector<float> encode(const std::string& text); bool loadModel(const std::string& modelPath); }; }
