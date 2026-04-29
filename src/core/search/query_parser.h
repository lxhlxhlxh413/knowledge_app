#pragma once
#include <string>
namespace kb{ struct QueryAST{ std::string toFTS5Syntax()const; }; class QueryParser{ public: static QueryAST parse(const std::string& rawQuery); }; }
