/**
 * @file uuid_generator.h
 * @brief UUID v4 generator using std::random_device / mt19937_64
 */
#pragma once
#include <string>
namespace kb {
class UuidGenerator {
public:
    static std::string generate();   // e.g. "550e8400-e29b-41d4-a716-446655440000"
    static std::string shortId();    // 8 hex chars for display
};
}
