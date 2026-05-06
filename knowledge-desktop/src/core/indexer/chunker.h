#pragma once
#include <string>
#include <vector>
namespace kb{ struct Chunk{ std::string docId; int index; std::string text; }; class Chunker{ public: static std::vector<Chunk> split(const std::string& content, const std::string& docId, int chunkSize=500); }; }
