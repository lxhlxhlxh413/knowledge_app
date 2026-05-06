/**
 * @file uuid_generator.cpp
 */
#include "utils/uuid_generator.h"
#include <random>
#include <sstream>
#include <iomanip>

namespace kb {

std::string UuidGenerator::generate() {
    static std::random_device rd;
    static std::mt19937_64 gen(rd());
    static std::uniform_int_distribution<uint64_t> dis;

    auto hex16 = [&]() -> std::string {
        std::ostringstream oss;
        oss << std::hex << std::setfill('0') << std::setw(16) << dis(gen);
        return oss.str();
    };
    std::string a = hex16(), b = hex16();
    char ychars[] = "89ab";
    return a.substr(0, 8) + "-" + a.substr(8, 4) + "-4" + a.substr(13, 3) + "-"
         + ychars[gen() % 4] + b.substr(0, 3) + "-" + b.substr(3, 12);
}

std::string UuidGenerator::shortId() { return generate().substr(0, 8); }

} // namespace kb
