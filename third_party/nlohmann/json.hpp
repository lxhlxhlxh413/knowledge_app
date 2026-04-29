#pragma once
// ============================================================
// mini_json — M1 极简 JSON 库 (MSVC C++17 兼容)
// 替代 nlohmann/json，覆盖 M1 所有使用场景
// ============================================================
#include <string>
#include <vector>
#include <map>
#include <variant>
#include <sstream>
#include <stdexcept>
#include <cstdint>
#include <cmath>

namespace nlohmann {

class json {
public:
    // 类型枚举
    enum value_t { null, boolean, number_integer, number_float, string, array, object };

private:
    using JsonMap   = std::map<std::string, json>;
    using JsonArray = std::vector<json>;
    using Value     = std::variant<std::monostate, bool, int64_t, double, std::string, JsonArray, JsonMap>;

    Value value_;

public:
    // ─── 构造函数 ───
    json() : value_(std::monostate{}) {}
    json(std::nullptr_t) : value_(std::monostate{}) {}
    json(bool v) : value_(v) {}
    json(int v) : value_(static_cast<int64_t>(v)) {}
    json(unsigned int v) : value_(static_cast<int64_t>(v)) {}
    json(int64_t v) : value_(v) {}
    json(double v) : value_(v) {}
    json(const char* v) : value_(std::string(v)) {}
    json(std::string v) : value_(std::move(v)) {}

    // 初始化列表构造：{ {"key1", val1}, {"key2", val2} } → object
    json(std::initializer_list<std::pair<const char*, json>> init) {
        value_ = JsonMap{};
        for (const auto& [k, v] : init) {
            std::get<JsonMap>(value_)[std::string(k)] = v;
        }
    }

    // ─── 类型检查 ───
    bool is_null()          const { return std::holds_alternative<std::monostate>(value_); }
    bool is_boolean()       const { return std::holds_alternative<bool>(value_); }
    bool is_number()        const { return is_number_integer() || is_number_float(); }
    bool is_number_integer() const { return std::holds_alternative<int64_t>(value_); }
    bool is_number_float()  const { return std::holds_alternative<double>(value_); }
    bool is_string()        const { return std::holds_alternative<std::string>(value_); }
    bool is_array()         const { return std::holds_alternative<JsonArray>(value_); }
    bool is_object()        const { return std::holds_alternative<JsonMap>(value_); }

    // ─── 获取值 ───
    template<typename T> T get() const;

    // ─── Object 访问 ───
    json& operator[](const char* key);
    json& operator[](const std::string& key);
    const json& operator[](const char* key) const;
    const json& operator[](const std::string& key) const { return (*this)[key.c_str()]; }
    bool contains(const std::string& key) const;
    template<typename T> T value(const std::string& key, const T& default_val) const;
    std::string value(const std::string& key, const char* dv) const;  // 字符串字面量重载

    // ─── Array 访问 ───
    json& operator[](size_t idx);
    const json& operator[](size_t idx) const;
    void push_back(const json& v);
    size_t size() const;

    // ─── 序列化/反序列化 ───
    std::string dump(int indent = -1) const;
    static json parse(const std::string& raw);
    static json make_array();
    static json make_object();

    // ─── 隐式转换 ───
    explicit operator bool()       const { return !is_null(); }

    // ─── 异常类 ───
    class parse_error : public std::exception {
        size_t pos_; std::string msg_;
        mutable std::string what_;
    public:
        parse_error(size_t p, const std::string& m) : pos_(p), msg_(m) {}
        const char* what() const noexcept override {
            what_ = "[json.parse_error." + std::to_string(pos_) + "] " + msg_;
            return what_.c_str();
        }
    };

private:
    void ensure_object();
    void ensure_array();
    std::string serialize(int indent, int depth) const;
    static std::string escape_str(const std::string& s);

    void do_parse_value(const std::string& s, size_t& pos);
    void do_parse_object(const std::string& s, size_t& pos);
    void do_parse_array(const std::string& s, size_t& pos);
    static std::string do_parse_str(const std::string& s, size_t& pos);
    void do_parse_num(const std::string& s, size_t& pos);
    void do_parse_lit(const std::string& s, size_t& pos);
    static void skip_ws(const std::string& s, size_t& pos);
    static void expect(const std::string& s, size_t& pos, char ch);
};

// ===================== 实现部分 =====================

// ─── 静态工厂 ───
inline json json::make_array()  { json j; j.value_ = JsonArray{}; return j; }
inline json json::make_object() { json j; j.value_ = JsonMap{};   return j; }

// ─── get 特化 ───
template<> inline bool        json::get<bool>()        const { return std::get<bool>(value_); }
template<> inline int64_t     json::get<int64_t>()     const { return std::get<int64_t>(value_); }
template<> inline double      json::get<double>()      const { return std::get<double>(value_); }
template<> inline std::string json::get<std::string>() const { return std::get<std::string>(value_); }
template<> inline int         json::get<int>()         const { return static_cast<int>(std::get<int64_t>(value_)); }
template<> inline unsigned    json::get<unsigned>()    const { return static_cast<unsigned>(std::get<int64_t>(value_)); }

// ─── Object 访问实现 ───
inline json& json::operator[](const char* key) {
    ensure_object(); return std::get<JsonMap>(value_)[key];
}
inline json& json::operator[](const std::string& key) {
    ensure_object(); return std::get<JsonMap>(value_)[key];
}
inline const json& json::operator[](const char* key) const {
    static const json null_j;
    auto* m = std::get_if<JsonMap>(&value_);
    if (!m) return null_j;
    auto it = m->find(key);
    return (it != m->end()) ? it->second : null_j;
}
inline bool json::contains(const std::string& key) const {
    auto* m = std::get_if<JsonMap>(&value_);
    return m && (m->find(key) != m->end());
}

template<typename T>
inline T json::value(const std::string& key, const T& dv) const {
    if (!is_object()) return dv;
    auto* m = std::get_if<JsonMap>(&value_);
    if (!m) return dv;
    auto it = m->find(key);
    if (it == m->end()) return dv;
    if constexpr (std::is_same_v<T, std::string>)
        return it->second.is_string() ? it->second.get<std::string>() : dv;
    else if constexpr (std::is_same_v<T, bool>)
        return it->second.is_boolean() ? it->second.get<bool>() : dv;
    else if constexpr (std::is_integral_v<T>)
        return it->second.is_number_integer() ? static_cast<T>(it->second.get<int64_t>()) : dv;
    else if constexpr (std::is_floating_point_v<T>)
        return it->second.is_number_float() ? static_cast<T>(it->second.get<double>()) : dv;
    else return dv;
}

// const char* 版本的 value（处理 "default" 字符串字面量）
inline std::string json::value(const std::string& key, const char* dv) const {
    return value(key, std::string(dv ? dv : ""));
}

// ─── Array 访问实现 ───
inline json& json::operator[](size_t idx) {
    ensure_array();
    auto& arr = std::get<JsonArray>(value_);
    if (idx >= arr.size()) arr.resize(idx + 1);
    return arr[idx];
}
inline const json& json::operator[](size_t idx) const {
    static const json null_j;
    auto* a = std::get_if<JsonArray>(&value_);
    return (a && idx < a->size()) ? (*a)[idx] : null_j;
}
inline void json::push_back(const json& v) { ensure_array(); std::get<JsonArray>(value_).push_back(v); }
inline size_t json::size() const {
    if (auto* a = std::get_if<JsonArray>(&value_)) return a->size();
    if (auto* o = std::get_if<JsonMap>(&value_))   return o->size();
    return is_null() ? 0 : 1;
}

// ─── ensure helpers ───
inline void json::ensure_object() { if (!is_object()) value_ = JsonMap{}; }
inline void json::ensure_array()  { if (!is_array())  value_ = JsonArray{}; }

// ─── 序列化 ───
inline std::string json::escape_str(const std::string& s) {
    std::ostringstream oss;
    oss << '"';
    for (const unsigned char c : s) {
        switch (c) {
            case '"':  oss << "\\\""; break;
            case '\\': oss << "\\\\"; break;
            case '\b': oss << "\\b"; break;
            case '\f': oss << "\\f"; break;
            case '\n': oss << "\\n"; break;
            case '\r': oss << "\\r"; break;
            case '\t': oss << "\\t"; break;
            default:
                if (c < 0x20 || c >= 0x7f) {
                    char buf[16]; std::snprintf(buf, sizeof(buf), "\\u%04x", (int)c);
                    oss << buf;
                } else { oss << (char)c; }
                break;
        }
    }
    oss << '"';
    return oss.str();
}

inline std::string json::serialize(int indent, int depth) const {
    std::ostringstream oss;
    const std::string pad = (indent > 0) ? std::string((depth + 1) * indent, ' ') : "";
    const std::string nl  = (indent > 0) ? "\n" : "";

    std::visit([&](const auto& arg) {
        using T = std::decay_t<decltype(arg)>;
        if constexpr (std::is_same_v<T, std::monostate>) { oss << "null"; }
        else if constexpr (std::is_same_v<T, bool>)  { oss << (arg ? "true" : "false"); }
        else if constexpr (std::is_same_v<T, int64_t>){ oss << arg; }
        else if constexpr (std::is_same_v<T, double>) { char b[32]; snprintf(b, sizeof(b), "%.17g", arg); oss << b; }
        else if constexpr (std::is_same_v<T, std::string>) { oss << escape_str(arg); }
        else if constexpr (std::is_same_v<T, JsonArray>) {
            oss << "[" << nl;
            for (size_t i = 0; i < arg.size(); ++i) {
                if (i > 0) oss << "," << nl;
                oss << pad << arg[i].serialize(indent, depth + 1);
            }
            oss << nl << std::string(depth * indent, ' ') << "]";
        }
        else if constexpr (std::is_same_v<T, JsonMap>) {
            oss << "{" << nl;
            size_t i = 0;
            for (const auto& kv : arg) {
                if (i++ > 0) oss << "," << nl;
                oss << pad << escape_str(kv.first) << ": " << kv.second.serialize(indent, depth + 1);
            }
            oss << nl << std::string(depth * indent, ' ') << "}";
        }
    }, value_);
    return oss.str();
}

inline std::string json::dump(int indent) const { return serialize(indent, 0); }

// ─── 反序列化（解析器）───
inline void json::skip_ws(const std::string& s, size_t& p) {
    while (p < s.size() && (s[p] == ' ' || s[p] == '\t' || s[p] == '\n' || s[p] == '\r')) ++p;
}
inline void json::expect(const std::string& s, size_t& p, char ch) {
    if (p >= s.size() || s[p] != ch) throw parse_error(p, std::string("expected '") + ch + "'");
    ++p;
}

inline std::string json::do_parse_str(const std::string& s, size_t& p) {
    expect(s, p, '"');
    std::ostringstream oss;
    while (p < s.size()) {
        unsigned char c = s[p++];
        if (c == '"') return oss.str();
        if (c == '\\' && p < s.size()) {
            unsigned char e = s[p++];
            switch (e) {
                case '"': oss << '"'; break; case '\\': oss << '\\'; break;
                case '/': oss << '/'; break;  case 'b': oss << '\b'; break;
                case 'f': oss << '\f'; break;  case 'n': oss << '\n'; break;
                case 'r': oss << '\r'; break;  case 't': oss << '\t'; break;
                case 'u': {
                    if (p + 4 <= s.size()) {
                        std::string hx = s.substr(p, 4); p += 4;
                        int cp = (int)strtol(hx.c_str(), nullptr, 16);
                        if (cp < 0x80) oss << (char)cp;
                        else if (cp < 0x800) oss << (char)(0xC0 | cp >> 6) << (char)(0x80 | (cp & 0x3F));
                        else oss << (char)(0xE0 | cp >> 12) << (char)(0x80 | ((cp >> 6) & 0x3F)) << (char)(0x80 | (cp & 0x3F));
                    }
                    break;
                }
                default: oss << e; break;
            }
        } else { oss << (char)c; }
    }
    throw parse_error(p, "unterminated string");
}

inline void json::do_parse_num(const std::string& s, size_t& p) {
    size_t start = p;
    if (p < s.size() && s[p] == '-') ++p;
    while (p < s.size() && s[p] >= '0' && s[p] <= '9') ++p;
    bool fl = false;
    if (p < s.size() && s[p] == '.') { fl = true; ++p; while (p < s.size() && s[p] >= '0' && s[p] <= '9') ++p; }
    if (p < s.size() && (s[p] == 'e' || s[p] == 'E')) { fl = true; ++p;
        if (p < s.size() && (s[p] == '+' || s[p] == '-')) ++p;
        while (p < s.size() && s[p] >= '0' && s[p] <= '9') ++p;
    }
    std::string num = s.substr(start, p - start);
    value_ = fl ? std::stod(num) : static_cast<int64_t>(std::stoll(num));
}

inline void json::do_parse_lit(const std::string& s, size_t& p) {
    char c = s[p];
    if (c == 't') { value_ = true;           p += 4; return; }
    if (c == 'f') { value_ = false;          p += 5; return; }
    if (c == 'n') { value_ = std::monostate{}; p += 4; return; }
}

inline void json::do_parse_value(const std::string& s, size_t& p) {
    skip_ws(s, p);
    if (p >= s.size()) throw parse_error(p, "unexpected end");
    switch (s[p]) {
        case '{': do_parse_object(s, p); return;
        case '[': do_parse_array(s, p);  return;
        case '"': value_ = do_parse_str(s, p); return;
        case 't': case 'f': case 'n': do_parse_lit(s, p); return;
        case '-': case '0': case '1': case '2': case '3': case '4':
        case '5': case '6': case '7': case '8': case '9':
            do_parse_num(s, p); return;
        default:
            throw parse_error(p, std::string("unexpected '") + s[p] + "'");
    }
}

inline void json::do_parse_object(const std::string& s, size_t& p) {
    ++p; skip_ws(s, p);
    value_ = JsonMap{};
    if (p < s.size() && s[p] == '}') { ++p; return; }
    for (;;) {
        skip_ws(s, p);
        std::string key = do_parse_str(s, p);
        skip_ws(s, p); expect(s, p, ':');
        json val; val.do_parse_value(s, p);
        std::get<JsonMap>(value_)[std::move(key)] = std::move(val);
        skip_ws(s, p);
        if (p < s.size() && s[p] == '}') { ++p; return; }
        expect(s, p, ',');
    }
}

inline void json::do_parse_array(const std::string& s, size_t& p) {
    ++p; skip_ws(s, p);
    value_ = JsonArray{};
    if (p < s.size() && s[p] == ']') { ++p; return; }
    for (;;) {
        json val; val.do_parse_value(s, p);
        std::get<JsonArray>(value_).push_back(std::move(val));
        skip_ws(s, p);
        if (p < s.size() && s[p] == ']') { ++p; return; }
        expect(s, p, ',');
    }
}

inline json json::parse(const std::string& raw) {
    json j; size_t p = 0; j.do_parse_value(raw, p); return j;
}

} // namespace nlohmann
