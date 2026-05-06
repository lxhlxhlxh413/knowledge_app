#pragma once
#include "core/parser/base_parser.h"
#include <memory>
namespace kb { class ParserFactory{ public: static std::unique_ptr<BaseParser> create(const std::string& ext); }; }
