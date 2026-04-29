#include "core/parser/md_parser.h"
namespace kb{ bool MdParser::canParse(const std::string& e)const{return e==".md"||e==".markdown";} ParseResult MdParser::parse(const std::string&){return{};} }
