/**
 * @file js_bridge.cpp
 * @brief JsBridge full implementation: message routing, command dispatch,
 *        all kb:* / doc:* / search:* / system:* handlers for M1.
 */

#include "bridge/js_bridge.h"
#include "core/storage/database.h"
#include "core/storage/knowledge_dao.h"
#include "core/storage/document_dao.h"
#include "core/storage/folder_dao.h"
#include "core/storage/tag_dao.h"
#include "core/storage/link_dao.h"
#include "bridge/command_registry.h"
#include "utils/uuid_generator.h"
#include "utils/logger.h"

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

namespace kb {

// ════════════════════════════════════════════════════════════
//  Constructor & Init
// ════════════════════════════════════════════════════════════

JsBridge::JsBridge()
    : registry_(std::make_unique<CommandRegistry>())
{}

bool JsBridge::ensureDir(const std::string& path) {
#ifdef _WIN32
    int rc = _mkdir(path.c_str());
#else
    int rc = mkdir(path.c_str(), 0755);
#endif
    return (rc == 0 || errno == EEXIST);
}

bool JsBridge::initialize(const std::string& appDataDir) {
    if (!ensureDir(appDataDir)) {
        LOG_ERROR("Cannot create app data dir: {}", appDataDir);
        return false;
    }

    // ─── Open main application database ──────────────────
    std::string dbPath = appDataDir + "\\app.kdb";
    db_ = std::make_unique<Database>();
    if (!db_->open(dbPath)) {
        LOG_ERROR("Failed to open app DB: {}", dbPath);
        return false;
    }
    db_->initSchema();

    // ─── Create DAO instances ─────────────────────────────
    kbDao_   = std::make_unique<KnowledgeDAO>(db_.get());
    docDao_  = std::make_unique<DocumentDAO>(db_.get());
    folderDao_ = std::make_unique<FolderDAO>(db_.get());
    tagDao_  = std::make_unique<TagDAO>(db_.get());
    linkDao_ = std::make_unique<LinkDAO>(db_.get());

    // ─── Register all built-in commands ────────────────────
    registerAllHandlers();

    LOG_INFO("JsBridge initialized. App dir: {}", appDataDir);
    return true;
}

void JsBridge::registerAllHandlers() {
    registerKBCommands();
    registerDocCommands();
    registerSearchCommands();
    registerSystemCommands();
}

// ════════════════════════════════════════════════════════════
//  Message Handling
// ════════════════════════════════════════════════════════════

std::string JsBridge::handleMessage(const std::string& messageJson) {
    try {
        auto msg = nlohmann::json::parse(messageJson);
        BridgeMessage bridgeMsg;
        bridgeMsg.id       = msg.value("id", "");
        bridgeMsg.command  = msg.value("command", "");
        bridgeMsg.params   = msg.value("params", nlohmann::json{});

        auto result = handleMessage(bridgeMsg);
        result["id"] = bridgeMsg.id;
        return result.dump();
    } catch (const nlohmann::json::parse_error& e) {
        return R"({"error":true,"message":")" + std::string(e.what()) + "\"}";
    } catch (const std::exception& e) {
        return R"({"error":true,"message":")" + std::string(e.what()) + "\"}";
    }
}

nlohmann::json JsBridge::handleMessage(const BridgeMessage& msg) {
    LOG_DEBUG("Bridge recv: {} | {}", msg.command, msg.params.dump().substr(0, 200));

    auto result = registry_->dispatch(msg.command, msg.params);

    // Always include request ID in response for correlation
    result["request_id"] = msg.id;

    return result;
}

// ════════════════════════════════════════════════════════════
//  kb:* Commands — Knowledge Base CRUD (M1 complete)
// ════════════════════════════════════════════════════════════

void JsBridge::registerKBCommands() {
    auto& reg = *registry_;

    // ─── kb:create ──────────────────────────────────────
    reg.registerHandler("kb:create", [this](const nlohmann::json& p) -> nlohmann::json {
        std::string name = p.value("name", "");
        std::string desc = p.value("description", "");
        std::string icon = p.value("icon", "\xF0\x9F\x93\x9A");
        std::string path = p.value("path", "");

        if (name.empty())     return {{"error", true}, {"message", "Name is required"}};
        if (path.empty())     return {{"error", true}, {"message", "Storage path is required"}};
        if (name.size() > 50) return {{"error", true}, {"message", "Name too long (max 50)"}};

        // Validate name chars (no illegal filename chars)
        const char* illegal = "/\\:*?\"<>|";
        for (char c : name) {
            if (std::strchr(illegal, c)) {
                return {{"error", true}, {"message", "Name contains invalid characters"}};
            }
        }

        // Check if KB with same path exists
        if (kbDao_->findByPath(path)) {
            return {{"error", true}, {"message", "A knowledge base already exists at this path"}};
        }

        // Create directory structure
        if (!ensureDir(path))
            return {{"error", true}, {"message", "Cannot create directory at path"}};
        ensureDir(path + "\\files");
        ensureDir(path + "\\vectors");
        ensureDir(path + "\\models");
        ensureDir(path + "\\backups");

        // Insert into database
        KnowledgeBase kb;
        kb.name        = name;
        kb.description = desc;
        kb.icon        = icon;
        kb.storagePath = path;

        if (!kbDao_->create(kb)) {
            return {{"error", true}, {"message", "Failed to create knowledge base record"}};
        }

        return {
            {"success", true},
            {"kb_id", kb.id},
            {"name", kb.name},
            {"storage_path", kb.storagePath}
        };
    });

    // ─── kb:list ──────────────────────────────────────
    reg.registerHandler("kb:list", [this](const nlohmann::json&) -> nlohmann::json {
        auto list = kbDao_->listAll();
        nlohmann::json arr = nlohmann::json::make_array();
        for (auto& kb : list) {
            arr.push_back({
                {"id",           kb.id},
                {"name",         kb.name},
                {"description",  kb.description},
                {"icon",         kb.icon},
                {"storage_path", kb.storagePath},
                {"doc_count",    kb.docCount},
                {"is_encrypted", kb.isEncrypted},
                {"created_at",   kb.createdAt},
                {"updated_at",   kb.updatedAt}
            });
        }
        return {{"success", true}, {"items", arr}};
    });

    // ─── kb:open ──────────────────────────────────────
    reg.registerHandler("kb:open", [this](const nlohmann::json& p) -> nlohmann::json {
        std::string id = p.value("kb_id", "");
        if (id.empty()) return {{"error", true}, {"message", "kb_id is required"}};

        auto optKb = kbDao_->findById(id);
        if (!optKb) return {{"error", true}, {"message", "Knowledge base not found"}};

        auto& kb = *optKb;
        return {
            {"success", true},
            {"kb_id",      kb.id},
            {"name",        kb.name},
            {"description", kb.description},
            {"icon",        kb.icon},
            {"storage_path",kb.storagePath},
            {"doc_count",   kb.docCount}
        };
    });

    // ─── kb:delete ────────────────────────────────────
    reg.registerHandler("kb:delete", [this](const nlohmann::json& p) -> nlohmann::json {
        std::string id = p.value("kb_id", "");
        bool hardDelete = p.value("hard_delete", false);

        if (id.empty()) return {{"error", true}, {"message", "kb_id is required"}};

        if (!kbDao_->remove(id, hardDelete)) {
            return {{"error", true}, {"message", "Failed to delete knowledge base"}};
        }

        return {{"success", true}};
    });
}

// ════════════════════════════════════════════════════════════
//  doc:* Commands (M1: skeleton stubs)
// ════════════════════════════════════════════════════════════

void JsBridge::registerDocCommands() {
    auto& reg = *registry_;

    reg.registerHandler("doc:import", [](const nlohmann::json&) -> nlohmann::json {
        return {{"success", false}, {"message", "doc:import not yet implemented (M2)"}};
    });
    reg.registerHandler("doc:list", [](const nlohmann::json&) -> nlohmann::json {
        return {{"success", true}, {"total", 0}, {"items", nlohmann::json::make_array()}};
    });
    reg.registerHandler("doc:get", [](const nlohmann::json&) -> nlohmann::json {
        return {{"success", false}, {"message", "doc:get not yet implemented (M2)"}};
    });
    reg.registerHandler("doc:save", [](const nlohmann::json&) -> nlohmann::json {
        return {{"success", false}, {"message", "doc:save not yet implemented (M2)"}};
    });
    reg.registerHandler("doc:delete", [](const nlohmann::json&) -> nlohmann::json {
        return {{"success", false}, {"message", "doc:delete not yet implemented (M2)"}};
    });
}

// ════════════════════════════════════════════════════════════
//  search:* Commands (M1: skeleton)
// ════════════════════════════════════════════════════════════

void JsBridge::registerSearchCommands() {
    auto& reg = *registry_;

    reg.registerHandler("search:keyword", [](const nlohmann::json&) -> nlohmann::json {
        return {{"success", false}, {"message", "search:keyword not yet implemented (M2)"}};
    });
    reg.registerHandler("search:semantic", [](const nlohmann::json&) -> nlohmann::json {
        return {{"success", false}, {"message", "search:semantic not yet implemented (M4)"}};
    });
    reg.registerHandler("search:hybrid", [](const nlohmann::json&) -> nlohmann::json {
        return {{"success", false}, {"message", "search:hybrid not yet implemented (M4)"}};
    });
}

// ════════════════════════════════════════════════════════════
//  system:* Commands
// ════════════════════════════════════════════════════════════

void JsBridge::registerSystemCommands() {
    auto& reg = *registry_;

    reg.registerHandler("system:info", [this](const nlohmann::json&) -> nlohmann::json {
        return {
            {"success", true},
            {"version", "0.1.0-M1"},
            {"platform",
#ifdef _WIN32
             "windows"
#elif __APPLE__
             "macos"
#else
             "linux"
#endif
            },
            {"db_open", db_->isOpen()}
        };
    });

    reg.registerHandler("system:ping", [](const nlohmann::json&) -> nlohmann::json {
        return {{"success", true}, {"pong", true}};
    });
}

} // namespace kb
