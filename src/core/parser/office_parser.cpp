#include "core/parser/office_parser.h"
namespace kb{ bool OfficeParser::canParse(const std::string& e)const{ return e==".docx"||e==".xlsx"||e==".pptx"; } ParseResult OfficeParser::parse(const std::string&){return{};} }
