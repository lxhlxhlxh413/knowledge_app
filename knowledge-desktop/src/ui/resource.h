/**
 * @file resource.h
 * @brief Knowledge Desktop — 控件 ID / 菜单 / 对话框资源定义
 */
#pragma once

// ─── 应用信息 ──────────────────────────────
#define APP_NAME            L"Knowledge Desktop"
#define APP_CLASS           L"KnowledgeDesktopMain"
#define WINDOW_TITLE        L"Knowledge Desktop v0.2"

// ─── 窗口尺寸 ──────────────────────────────
#define WINDOW_WIDTH        1280
#define WINDOW_HEIGHT       800
#define SIDEBAR_WIDTH       240
#define TOOLBAR_HEIGHT      36
#define STATUSBAR_HEIGHT    24

// ─── 控件 ID ──────────────────────────────
// 主布局区域（用于 WM_SIZE 布局计算）
#define IDC_SIDEBAR         1001
#define IDC_DOCLIST         1002
#define IDC_DETAIL_PANE     1003
#define IDC_TOOLBAR         1004
#define IDC_STATUSBAR       1005
#define IDC_SEARCH_BOX      1006

// 侧边栏子控件
#define IDC_KB_TREEVIEW     2001
#define IDC_TAG_PANEL       2002
#define IDC_QUICK_ENTRY     2003

// 工具栏按钮
#define ID_TOOL_NEWKB       3001
#define ID_TOOL_IMPORT      3002
#define ID_TOOL_SETTINGS    3003

// 快捷入口按钮
#define ID_QE_RECENT        4001
#define ID_QE_FAVORITE      4002
#define ID_QE_TRASH         4003
#define ID_QE_SETTINGS      4004

// 菜单命令 (WM_COMMAND)
#define IDM_FILE_NEWKB      5001
#define IDM_FILE_IMPORT     5002
#define IDM_FILE_EXIT        5003
#define IDM_EDIT_SETTINGS    5101
#define IDM_HELP_ABOUT       6001

// ─── 对话框 IDD ───────────────────────────
#define IDD_CREATE_KB       101
#define IDD_SETTINGS        102
#define IDD_ABOUT           103
#define IDD_SEARCH_PALETTE   104

// CreateKbDlg 控件 ID
#define IDC_KB_NAME         1201
#define IDC_KB_PATH         1202
#define IDC_KB_BROWSE       1203
#define IDC_KB_DESC         1204
#define IDC_KB_ICON         1205
#define IDC_KB_OK           1206
#define IDC_KB_CANCEL       1207

// SearchPalette 控件 ID
#define IDC_SP_INPUT        1301
#define IDC_SP_RESULTS      1302

// ─── 图标 ID ──────────────────────────────
#define IDI_APP_ICON        100
#define IDI_APP_ICON_SMALL  101
