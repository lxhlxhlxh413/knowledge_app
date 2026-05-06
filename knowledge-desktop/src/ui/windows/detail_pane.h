/**
 * @file detail_pane.h
 * @brief DetailPane 辅助函数声明
 */
#pragma once
#include <windows.h>
#include <string>
// DetailPane 功能集成在 MainWindow 中
namespace kb { namespace detailpane { void showPreview(HWND edit, const std::string& title, const std::string& content); } }
