#pragma once
#include <string>
namespace kb{ struct Document; class VectorIndexer{ public: void embedAndIndex(const Document& doc); void removeDocument(const std::string& docId); }; }
