/**
 * @file js_bridge.h
 * @brief JsBridge - unified frontend↔backend communication interface.
 *
 * Architecture:
 *   WebView (JS)  ──postMessage──►  PlatformBridge (WebView2/WK/WebKit)
 *                                       │
 *                                    JsBridge (JSON parse → CommandRegistry.dispatch)
 *                                       │
 *                                   DAO / Engine modules
 *                                       │
 *                                    result JSON ◄──postMessage──►  WebView
 */

#pragma once
#include <string>
#include <memory>
#include <nlohmann/json.hpp>
#include "command_registry.h"
#include "core/storage/database.h"
#include "core/storage/knowledge_dao.h"
#include "core/storage/document_dao.h"
#include "core/storage/folder_dao.h"
#include "core/storage/tag_dao.h"
#include "core/storage/link_dao.h"

// Forward declarations
namespace kb {
class Database;
class KnowledgeDAO;
class DocumentDAO;
class FolderDAO;
class TagDAO;
class LinkDAO;
class CommandRegistry;
} // namespace kb

namespace kb {

struct BridgeMessage {
    std::string id;        // request ID (for async response correlation)
    std::string command;   // "kb:create", "doc:list", etc.
    nlohmann::json params;
};

class JsBridge {
public:
    JsBridge();

    /// Initialize with database path (creates/opens app DB)
    bool initialize(const std::string& appDataDir);

    /// Handle incoming message from frontend (JSON string)
    /// Returns JSON string to send back to WebView
    std::string handleMessage(const std::string& messageJson);

    /// Handle incoming pre-parsed message
    nlohmann::json handleMessage(const BridgeMessage& msg);

    /// Register all built-in command handlers
    void registerAllHandlers();

    // Accessors
    CommandRegistry& registry() { return *registry_; }
    Database* db() { return db_.get(); }
    KnowledgeDAO* knowledgeDAO() { return kbDao_.get(); }

private:
    // Core services
    std::unique_ptr<Database> db_;
    std::unique_ptr<KnowledgeDAO> kbDao_;
    std::unique_ptr<DocumentDAO> docDao_;
    std::unique_ptr<FolderDAO> folderDao_;
    std::unique_ptr<TagDAO> tagDao_;
    std::unique_ptr<LinkDAO> linkDao_;
    std::unique_ptr<CommandRegistry> registry_;

    // Handler registration methods (grouped by module)
    void registerKBCommands();
    void registerDocCommands();
    void registerSearchCommands();
    void registerSystemCommands();

    // Ensure data directory exists
    static bool ensureDir(const std::string& path);
};

} // namespace kb
