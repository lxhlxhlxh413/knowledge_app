#pragma once
#include "core/parser/base_parser.h"
namespace kb{ class OfficeParser:public BaseParser{public: bool canParse(const std::string& e)const override; ParseResult parse(const std::string&)override;};}
