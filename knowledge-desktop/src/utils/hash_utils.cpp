#include "utils/hash_utils.h"
#include <fstream>
#include <sstream>
#include <iomanip>
namespace kb {
constexpr uint64_t FNV_OFFSET = 14695981039346656037ULL;
constexpr uint64_t FNV_PRIME  = 1099511628211ULL;

uint64_t HashUtils::fnv1a64(const std::string& data) {
    uint64_t h = FNV_OFFSET;
    for (unsigned char c : data) { h ^= c; h *= FNV_PRIME; }
    return h;
}

std::string HashUtils::sha256(const std::string& data) {
    // M1: use fnv1a64 as content fingerprint placeholder
    // M2+: integrate OpenSSL EVP SHA-256
    uint64_t h = fnv1a64(data);
    std::ostringstream oss; oss << std::hex << std::setfill('0') << std::setw(16) << h;
    std::string r = oss.str(); while (r.size() < 32) r = "0" + r; return r;
}
std::string HashUtils::sha256File(const std::string& fp) {
    std::ifstream ifs(fp, std::ios::binary);
    if (!ifs.is_open()) return "";
    std::string s((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
    return sha256(s);
}
}
