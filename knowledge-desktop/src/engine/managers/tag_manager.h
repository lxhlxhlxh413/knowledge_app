/**
 * @file tag_manager.h
 * @brief ITagManager 接口 + TagManager（M2 骨架）
 */
#pragma once
#include <string>
#include <vector>
#include "engine/managers/kb_manager.h"

namespace kb {

struct TagInfo {
    std::string id;
    std::string kbId;
    std::string name;
    std::string color      = "#808080";
    std::string groupName  = "";
};

class ITagManager {
public:
    virtual ~ITagManager() = default;
    virtual std::vector<TagInfo> list(const std::string& kbId) = 0;
    virtual Result<TagInfo> create(const std::string& kbId, const std::string& name,
                                   const std::string* color = nullptr) = 0;
    virtual Result<void> setDocTags(const std::string& docId,
                                    const std::vector<std::string>& tagIds) = 0;
};

class TagManager : public ITagManager {
public:
    explicit TagManager(class Database* db);
    ~TagManager() override = default;

    std::vector<TagInfo> list(const std::string&) override { return {}; }
    Result<TagInfo> create(const std::string&, const std::string&, const std::string*) override {
        return Result<TagInfo>::fail("TODO(M5)");
    }
    Result<void> setDocTags(const std::string&, const std::vector<std::string>&) override {
        return Result<void>::fail("TODO(M5)");
    }

private:
    class Database* db_;
};

} // namespace kb
