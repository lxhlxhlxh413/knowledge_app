#pragma once
// ============================================================
// Mini spdlog — M1 极简替代 (MSVC C++17)
// ============================================================
#include <string>
#include <iostream>
#include <cstdio>
#include <cstdarg>
#include <cstddef>

#ifdef _WIN32
#include <windows.h>
#endif

namespace spdlog {

enum class level { trace = 0, debug = 1, info = 2, warn = 3, err = 4, critical = 5, off = 6 };

inline void set_level(level) {}
inline void set_pattern(const std::string&) {}
inline void flush_on() {}

namespace detail {
    inline void output(level lvl, const std::string& msg) {
        static level g_min = level::debug;
        if ((int)lvl < (int)g_min) return;
        const char* pfx = "";
        switch (lvl) {
            case level::trace:    pfx = "[trace] "; break;
            case level::debug:    pfx = "[debug] "; break;
            case level::info:     pfx = "[info]  "; break;
            case level::warn:     pfx = "[WARN]  "; break;
            case level::err:      pfx = "[ERROR] "; break;
            case level::critical: pfx = "[FATAL] "; break; default: break;
        }
        std::cout << pfx << msg << std::endl;
#ifdef _WIN32
        OutputDebugStringA((std::string(pfx) + msg + "\n").c_str());
#endif
    }

    // 用 snprintf 格式化（C 风格变参）
    inline std::string fmt_str(const char* format, ...) {
        va_list args;
        va_start(args, format);
        char buf[4096];
        vsnprintf(buf, sizeof(buf), format, args);
        va_end(args);
        return std::string(buf);
    }

    // C++ 参数 → 逐个转字符串再拼接
    inline std::string format_msg(const char* fmt) { return fmt; }
    template<typename A1>
    inline std::string format_msg(const char* fmt, A1&& a1) {
        auto s1 = to_str(a1);
        std::string f(fmt);
        size_t p = f.find("{}");
        if (p != std::string::npos) f.replace(p, 2, s1);
        return f;
    }
    template<typename A1, typename A2>
    inline std::string format_msg(const char* fmt, A1&& a1, A2&& a2) {
        std::string f(fmt); size_t p;
        auto s1 = to_str(a1); p = f.find("{}"); if (p != std::string::npos) f.replace(p, 2, s1);
        auto s2 = to_str(a2); p = f.find("{}"); if (p != std::string::npos) f.replace(p, 2, s2);
        return f;
    }
    template<typename A1, typename A2, typename A3>
    inline std::string format_msg(const char* fmt, A1&& a1, A2&& a2, A3&& a3) {
        std::string f(fmt); size_t p;
        auto s1 = to_str(a1); p = f.find("{}"); if (p != std::string::npos) f.replace(p, 2, s1);
        auto s2 = to_str(a2); p = f.find("{}"); if (p != std::string::npos) f.replace(p, 2, s2);
        auto s3 = to_str(a3); p = f.find("{}"); if (p != std::string::npos) f.replace(p, 2, s3);
        return f;
    }
    template<typename A1, typename A2, typename A3, typename A4>
    inline std::string format_msg(const char* fmt, A1&& a1, A2&& a2, A3&& a3, A4&& a4) {
        std::string f(fmt); size_t p;
        auto s1 = to_str(a1); p = f.find("{}"); if (p != std::string::npos) f.replace(p, 2, s1);
        auto s2 = to_str(a2); p = f.find("{}"); if (p != std::string::npos) f.replace(p, 2, s2);
        auto s3 = to_str(a3); p = f.find("{}"); if (p != std::string::npos) f.replace(p, 2, s3);
        auto s4 = to_str(a4); p = f.find("{}"); if (p != std::string::npos) f.replace(p, 2, s4);
        return f;
    }

    // 任意类型 → string
    template<typename T>
    inline std::string to_str(T&& v) {
        std::ostringstream oss; oss << v; return oss.str();
    }
    // 常见类型的显式特化（避免 ostringstream 对某些类型失败）
    inline std::string to_str(const char* s)        { return s ? std::string(s) : ""; }
    inline std::string to_str(std::string s)          { return s; }
    inline std::string to_str(bool v)                 { return v ? "true" : "false"; }
    inline std::string to_str(int v)                  { char b[32]; snprintf(b, sizeof(b), "%d", v); return b; }
    inline std::string to_str(unsigned v)             { char b[32]; snprintf(b, sizeof(b), "%u", v); return b; }
    inline std::string to_str(int64_t v)              { char b[32]; snprintf(b, sizeof(b), "%lld", (long long)v); return b; }
    inline std::string to_str(uint64_t v)             { char b[32]; snprintf(b, sizeof(b), "%llu", (unsigned long long)v); return b; }
    inline std::string to_str(double v)               { char b[32]; snprintf(b, sizeof(b), "%.4f", v); return b; }
    inline std::string to_str(float v)                { char b[32]; snprintf(b, sizeof(b), "%.4f", (double)v); return b; }
    // 指针/引用 → 显示地址或值
    template<typename T> inline std::string to_str(T* p)  { char b[32]; snprintf(b, sizeof(b), "%p", (const void*)p); return b; }
    template<typename T> inline std::string to_str(T& r)   { return to_str(std::addressof(r)); }
}

// ─── 0 参数 ───
inline void trace(const char* m) { detail::output(level::trace, m); }
inline void debug(const char* m) { detail::output(level::debug, m); }
inline void info(const char* m)  { detail::output(level::info,  m); }
inline void warn(const char* m)  { detail::output(level::warn,  m); }
inline void error(const char* m) { detail::output(level::err,   m); }

// ─── 1~4 参数重载 ───
template<typename A1> inline void trace(const char* f, A1&& a1) { detail::output(level::trace, detail::format_msg(f, a1)); }
template<typename A1> inline void debug(const char* f, A1&& a1) { detail::output(level::debug, detail::format_msg(f, a1)); }
template<typename A1> inline void info(const char* f,  A1&& a1) { detail::output(level::info,  detail::format_msg(f, a1)); }
template<typename A1> inline void warn(const char* f,  A1&& a1) { detail::output(level::warn, detail::format_msg(f, a1)); }
template<typename A1> inline void error(const char* f, A1&& a1) { detail::output(level::err,   detail::format_msg(f, a1)); }

template<typename A1, typename A2> inline void trace(const char* f, A1&& a1, A2&& a2) { detail::output(level::trace, detail::format_msg(f, a1, a2)); }
template<typename A1, typename A2> inline void debug(const char* f, A1&& a1, A2&& a2) { detail::output(level::debug, detail::format_msg(f, a1, a2)); }
template<typename A1, typename A2> inline void info(const char* f,  A1&& a1, A2&& a2) { detail::output(level::info,  detail::format_msg(f, a1, a2)); }
template<typename A1, typename A2> inline void warn(const char* f,  A1&& a1, A2&& a2) { detail::output(level::warn, detail::format_msg(f, a1, a2)); }
template<typename A1, typename A2> inline void error(const char* f, A1&& a1, A2&& a2) { detail::output(level::err,   detail::format_msg(f, a1, a2)); }

template<typename A1, typename A2, typename A3> inline void trace(const char* f, A1&& a1, A2&& a2, A3&& a3) { detail::output(level::trace, detail::format_msg(f, a1, a2, a3)); }
template<typename A1, typename A2, typename A3> inline void debug(const char* f, A1&& a1, A2&& a2, A3&& a3) { detail::output(level::debug, detail::format_msg(f, a1, a2, a3)); }
template<typename A1, typename A2, typename A3> inline void info(const char* f,  A1&& a1, A2&& a2, A3&& a3) { detail::output(level::info,  detail::format_msg(f, a1, a2, a3)); }
template<typename A1, typename A2, typename A3> inline void warn(const char* f,  A1&& a1, A2&& a2, A3&& a3) { detail::output(level::warn,  detail::format_msg(f, a1, a2, a3)); }
template<typename A1, typename A2, typename A3> inline void error(const char* f, A1&& a1, A2&& a2, A3&& a3) { detail::output(level::err,   detail::format_msg(f, a1, a2, a3)); }

template<typename A1, typename A2, typename A3, typename A4> inline void trace(const char* f, A1&& a1, A2&& a2, A3&& a3, A4&& a4) { detail::output(level::trace, detail::format_msg(f, a1, a2, a3, a4)); }
template<typename A1, typename A2, typename A3, typename A4> inline void debug(const char* f, A1&& a1, A2&& a2, A3&& a3, A4&& a4) { detail::output(level::debug, detail::format_msg(f, a1, a2, a3, a4)); }
template<typename A1, typename A2, typename A3, typename A4> inline void info(const char* f,  A1&& a1, A2&& a2, A3&& a3, A4&& a4) { detail::output(level::info,  detail::format_msg(f, a1, a2, a3, a4)); }
template<typename A1, typename A2, typename A3, typename A4> inline void warn(const char* f,  A1&& a1, A2&& a2, A3&& a3, A4&& a4) { detail::output(level::warn,  detail::format_msg(f, a1, a2, a3, a4)); }
template<typename A1, typename A2, typename A3, typename A4> inline void error(const char* f, A1&& a1, A2&& a2, A3&& a3, A4&& a4) { detail::output(level::err,   detail::format_msg(f, a1, a2, a3, a4)); }

} // namespace spdlog

#define SPDLOG_TRACE(...) spdlog::trace(__VA_ARGS__)
#define SPDLOG_DEBUG(...) spdlog::debug(__VA_ARGS__)
#define SPDLOG_INFO(...)  spdlog::info(__VA_ARGS__)
#define SPDLOG_WARN(...)  spdlog::warn(__VA_ARGS__)
#define SPDLOG_ERROR(...) spdlog::error(__VA_ARGS__)
