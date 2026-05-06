/**
 * @file base_parser.h
 * @brief Parser interface + ParseResult struct
 */
#pragma once
#include <string>
#include <map>
namespace kb {
struct ParseResult { std::string content; std::map<std::string,std::string> metadata; };
class BaseParser {
public:
    virtual ~BaseParser() = default;
    virtual bool canParse(const std::string& ext) const = 0;
    virtual ParseResult parse(const std::string& filePath) = 0;
};
}
