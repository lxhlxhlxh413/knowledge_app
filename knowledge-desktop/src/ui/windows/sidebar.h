/**
 * @file sidebar.h
 * @brief Sidebar 辅助函数声明（功能已集成到 MainWindow）
 */
#pragma once
#include <windows.h>
// Sidebar 功能直接在 MainWindow::createChildren() 中实现
// 此文件保留用于 M3 扩展（快捷入口按钮面板等）
namespace kb { namespace sidebar { void init(HWND parent); } }
