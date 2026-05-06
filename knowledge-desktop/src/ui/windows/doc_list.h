/**
 * @file doc_list.h
 * @brief DocList 辅助函数声明
 */
#pragma once
#include <windows.h>
#include <string>
// DocList 功能集成在 MainWindow 中
namespace kb { namespace doclist { void refresh(HWND lv, const std::string& kbId); } }
