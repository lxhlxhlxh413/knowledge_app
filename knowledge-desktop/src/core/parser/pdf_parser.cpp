#include "core/parser/pdf_parser.h"
namespace kb{ bool PdfParser::canParse(const std::string& e)const{return e==".pdf";} ParseResult PdfParser::parse(const std::string&){return{};} }
