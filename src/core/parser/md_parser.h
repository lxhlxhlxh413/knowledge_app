#pragma once
#include "core/parser/base_parser.h"
namespace kb { class MdParser : public BaseParser{ public: bool canParse(const std::string& ext) const override; ParseResult parse(const std::string& fp) override; }; }
