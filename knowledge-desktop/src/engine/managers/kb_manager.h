/**
 * @file kb_manager.h
 * @brief IKBManager 接口 + KBManager 实现类
 *
 * 封装 KnowledgeDAO，提供知识库 CRUD 业务逻辑。
 * UI 层通过 AppCore::get().getKBManager() 调用。
 */
#pragma once
#include <string>
#include <vector>
#include <functional>
#include <memory>

namespace kb {

// ─── 数据结构 ──────────────────────────────
struct KbInfo {
    std::string id;
    std::string name;
    std::string description;
    std::string icon;           // emoji: 📚💼🎓🔬💡
    std::string storagePath;
    bool       isEncrypted = false;
    int64_t    docCount   = 0;
    std::string createdAt;
    std::string updatedAt;
};

// ─── 通用 Result 类型 ───────────────────────
template<typename T>
struct Result {
    bool        ok_     = false;
    T           data_{};
    std::string error_;

    bool ok() const { return ok_; }
    T& data() { return data_; }
    const T& data() const { return data_; }
    const std::string& error() const { return error_; }

    static Result success(T val) {
        Result r; r.ok_ = true; r.data_ = std::move(val); return r;
    }
    static Result fail(const std::string& err) {
        Result r; r.ok_ = false; r.error_ = err; return r;
    }
};

// 特化 void 版本
template<>
struct Result<void> {
    bool        ok_  = false;
    std::string error_;

    bool ok() const { return ok_; }
    const std::string& error() const { return error_; }

    static Result success() { Result r; r.ok_ = true; return r; }
    static Result fail(const std::string& err) { Result r; r.error_ = err; return r; }
};

// ─── 接口 ──────────────────────────────────
class IKBManager {
public:
    virtual ~IKBManager() = default;

    // 创建知识库（自动生成目录和数据库）
    virtual Result<KbInfo> create(
        const std::string& name,
        const std::string& storagePath,
        const std::string& description = "",
        const std::string& icon = "\xF0\x9F\x93\x9A") = 0;  // 📚

    // 列出所有知识库（含文档计数）
    virtual std::vector<KbInfo> listAll() = 0;

    // 打开/切换到指定知识库
    virtual Result<KbInfo> open(const std::string& kbId) = 0;

    // 删除知识库
    virtual Result<void> remove(const std::string& kbId, bool hardDelete = false) = 0;

    // 更新元信息
    virtual Result<void> update(
        const std::string& kbId,
        const std::string* name = nullptr,
        const std::string* description = nullptr,
        const std::string* icon = nullptr) = 0;

    // 获取当前激活的知识库（nullptr=未选中）
    virtual KbInfo* currentKB() = 0;

    // 注册数据变更回调（UI 刷新用）
    using ChangeCallback = std::function<void()>;
    virtual void onKBChanged(ChangeCallback cb) = 0;
};

// ─── 实现 ──────────────────────────────────
class KnowledgeDAO;  // 前置声明（定义在 core/storage/knowledge_dao.h）

class KBManager : public IKBManager {
public:
    explicit KBManager(class Database* db);
    ~KBManager() override = default;

    // IKBManager 接口实现
    Result<KbInfo> create(const std::string& name, const std::string& storagePath,
                          const std::string& description, const std::string& icon) override;
    std::vector<KbInfo> listAll() override;
    Result<KbInfo> open(const std::string& kbId) override;
    Result<void> remove(const std::string& kbId, bool hardDelete) override;
    Result<void> update(const std::string& kbId, const std::string* name,
                        const std::string* description, const std::string* icon) override;
    KbInfo* currentKB() override;
    void onKBChanged(ChangeCallback cb) override;

private:
    class Database*      db_;
    std::unique_ptr<KnowledgeDAO> dao_;
    std::unique_ptr<KbInfo> currentKb_;
    ChangeCallback changeCb_;

    // DAO → KbInfo 转换
    static KbInfo toKbInfo(const class KnowledgeBase& raw);
};

} // namespace kb
