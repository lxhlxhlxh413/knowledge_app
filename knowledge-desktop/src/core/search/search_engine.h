#pragma once
#include <string>
#include <vector>
namespace kb {
    struct SearchOptions { int limit = 50; int offset = 0; std::string filterKB; };
    struct SearchHit { std::string docId; double score;  std::string snippet; };
    struct SearchResult { int total = 0; std::vector<SearchHit> hits; };

    class SearchEngine {
    public:
        SearchResult keywordSearch(const std::string& query, SearchOptions& opts);
    };
}
