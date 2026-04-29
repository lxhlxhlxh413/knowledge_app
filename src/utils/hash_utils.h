/**
 * @file hash_utils.h
 */
#pragma once
#include <string>
#include <cstdint>
namespace kb {
class HashUtils {
public:
    static std::string sha256(const std::string& data);
    static std::string sha256File(const std::string& filePath);
    static uint64_t fnv1a64(const std::string& data);
};
}
