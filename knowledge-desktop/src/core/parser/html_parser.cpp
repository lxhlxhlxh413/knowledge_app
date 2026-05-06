#include "core/parser/html_parser.h"
namespace kb{ bool HtmlParser::canParse(const std::string& e)const{ return e==".html"||e==".htm"; } ParseResult HtmlParser::parse(const std::string&){return{};} }
