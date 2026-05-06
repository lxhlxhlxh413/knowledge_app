#pragma once
// ============================================================
// Windows WebView2 Bridge — M1 Stub（完整集成在 M2）
// 创建 Win32 窗口 + ShellExecute 打开前端
// ============================================================
#include <windows.h>
#include <string>
#include <functional>

namespace knowledge_desktop {

class WinWebView2Bridge {
public:
    using WebMessageReceivedCallback = std::function<void(const std::string&)>;

    WinWebView2Bridge() = default;
    ~WinWebView2Bridge();

    // 禁止拷贝
    WinWebView2Bridge(const WinWebView2Bridge&) = delete;
    WinWebView2Bridge& operator=(const WinWebView2Bridge&) = delete;

    /// 初始化窗口
    bool initialize(HWND parent_hwnd, const std::string& html_path);

    /// 发送消息到前端
    void postWebMessage(const std::string& json_str);

    /// 设置前端消息回调
    void setOnWebMessageReceived(WebMessageReceivedCallback cb);

    /// 获取窗口句柄
    HWND getWebViewHandle() const { return webview_hwnd_; }

    bool isInitialized() const { return initialized_; }

private:
    HWND webview_hwnd_ = nullptr;
    std::string html_path_;
    bool initialized_ = false;
    WebMessageReceivedCallback on_message_;
};

} // namespace knowledge_desktop
