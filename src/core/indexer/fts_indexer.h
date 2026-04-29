#pragma once
#include <string>
namespace kb{ struct Document; class FTSIndexer{ public: void indexDocument(const Document& doc); void removeDocument(const std::string& docId); }; }
