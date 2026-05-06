/**
 * @file create_kb_dlg.h
 * @brief 新建知识库模态对话框
 */
#pragma once
#include <windows.h>
#include <string>

namespace kb {

class CreateKbDlg {
public:
    // 显示对话框
    // @return true = 用户点确定（结果通过 name/path 获取）
    bool showModal(HINSTANCE hInst, HWND hwndParent);

    const std::string& kbName()      const { return name_; }
    const std::string& storagePath()  const { return path_; }
    const std::string& description()  const { return desc_; }
    const std::string& icon()         const { return icon_; }

private:
    static INT_PTR CALLBACK DlgProc(HWND, UINT, WPARAM, LPARAM);
    INT_PTR handleMsg(HWND, UINT, WPARAM, LPARAM);
    void onBrowse(HWND hDlg);

    std::string name_, path_, desc_, icon_ = "\xF0\x9F\x93\x9A";  // 📚
    HWND hDlg_ = nullptr;
};

} // namespace kb
