/**
 * @file logger.h
 * @brief 统一日志接口
 */
#pragma once
#include <string>
#include <spdlog/spdlog.h>

// 兼容宏（支持 {} 占位符，最多4个参数）
#define LOG_INFO(fmt, ...)    spdlog::info((fmt), ##__VA_ARGS__)
#define LOG_WARN(fmt, ...)    spdlog::warn((fmt), ##__VA_ARGS__)
#define LOG_ERROR(fmt, ...)   spdlog::error((fmt), ##__VA_ARGS__)
#define LOG_DEBUG(fmt, ...)   spdlog::debug((fmt), ##__VA_ARGS__)

namespace kb {
inline void initLogger(const std::string& logDir = "", const std::string& level = "info") {
    spdlog::set_level(spdlog::level::info);
}
}
