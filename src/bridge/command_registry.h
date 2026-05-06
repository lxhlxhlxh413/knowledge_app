/**
 * @file command_registry.h
 * @brief Command registry: maps "module:action" strings to handler functions.
 *        This is how frontend messages reach C++ backend logic.
 */

#pragma once
#include <string>
#include <functional>
#include <unordered_map>
#include <nlohmann/json.hpp>

namespace kb {

// Handler function signature: receives JSON params → returns JSON result
using CommandHandler = std::function<nlohmann::json(const nlohmann::json& params)>;

class CommandRegistry {
public:
    /// Register a handler for a command name (e.g. "kb:create")
    void registerHandler(const std::string& name, CommandHandler handler);

    /// Dispatch a command by name with params; returns result JSON
    nlohmann::json dispatch(const std::string& name, const nlohmann::json& params);

    /// Check if a command is registered
    bool hasCommand(const std::string& name) const;

private:
    std::unordered_map<std::string, CommandHandler> handlers_;
};

} // namespace kb
