/**
 * @file folder_manager.h
 * @brief IFolderManager 接口 + FolderManager（M2 骨架）
 */
#pragma once
#include <string>
#include <vector>
#include "engine/managers/kb_manager.h"

namespace kb {

struct FolderInfo {
    std::string id;
    std::string kbId;
    std::string parentId;
    std::string name;
    int         sortOrder = 0;
};

struct FolderNode : FolderInfo {
    int64_t docCount = 0;
    std::vector<FolderNode> children;
};

class IFolderManager {
public:
    virtual ~IFolderManager() = default;
    virtual std::vector<FolderNode> tree(const std::string& kbId) = 0;
    virtual Result<FolderInfo> create(const std::string& kbId, const std::string& name,
                                      const std::string& parentId = "") = 0;
    virtual Result<void> rename(const std::string& folderId, const std::string& name) = 0;
    virtual Result<void> remove(const std::string& folderId) = 0;
};

class FolderManager : public IFolderManager {
public:
    explicit FolderManager(class Database* db);
    ~FolderManager() override = default;

    std::vector<FolderNode> tree(const std::string&) override {
        return {};  // M2 skeleton
    }
    Result<FolderInfo> create(const std::string&, const std::string&, const std::string&) override {
        return Result<FolderInfo>::fail("TODO(M3)");
    }
    Result<void> rename(const std::string&, const std::string&) override {
        return Result<void>::fail("TODO(M3)");
    }
    Result<void> remove(const std::string&) override {
        return Result<void>::fail("TODO(M3)");
    }

private:
    class Database* db_;
};

} // namespace kb
