/**
 * @file database.h
 * @brief SQLite wrapper: connection management + schema initialization
 */
#pragma once
#include <string>
#include <functional>

struct sqlite3;
namespace kb {

class Database {
public:
    Database() = default;
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    bool open(const std::string& dbPath);
    void close();
    bool isOpen() const { return db_ != nullptr; }
    const std::string& path() const { return path_; }
    bool exec(const std::string& sql);
    void initSchema();
    bool transaction(std::function<bool()> fn);
    sqlite3* rawHandle() { return db_; }

private:
    sqlite3* db_ = nullptr;
    std::string path_;
};

} // namespace kb
