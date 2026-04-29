/**
 * @file command_registry.cpp
 */
#include "bridge/command_registry.h"
#include "utils/logger.h"

namespace kb {

void CommandRegistry::registerHandler(const std::string& name, CommandHandler handler) {
    handlers_[name] = std::move(handler);
    LOG_DEBUG("Command registered: {}", name);
}

nlohmann::json CommandRegistry::dispatch(const std::string& name, const nlohmann::json& params) {
    auto it = handlers_.find(name);
    if (it == handlers_.end()) {
        return {{"error", true}, {"message", "Unknown command: " + name}};
    }
    try {
        return it->second(params);
    } catch (const std::exception& e) {
        LOG_ERROR("Command '{}' error: {}", name, e.what());
        return {{"error", true}, {"message", e.what()}};
    }
}

bool CommandRegistry::hasCommand(const std::string& name) const {
    return handlers_.find(name) != handlers_.end();
}

} // namespace kb
