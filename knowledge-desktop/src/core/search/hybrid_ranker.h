#pragma once
#include <string>
#include <vector>
#include <utility>
#include "core/search/search_engine.h"

namespace kb {

    struct SemanticResult {
        std::vector<std::pair<std::string, double>> results;
    };

    class HybridRanker {
    public:
        static SearchResult combine(SearchResult& bm25Result,
                                    SemanticResult& semResult,
                                    float alpha = 0.4f);
    };

}
