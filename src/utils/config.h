/**
 * @file config.h
 */
#pragma once
#include <string>
namespace kb {
struct AppConfig {
    std::string defaultStoragePath;
    std::string language = "zh-CN";
    std::string theme = "system";
    bool startMinimized = false;
    bool autoStart = false;
    int editorFontSize = 14;
    int autoSaveIntervalMs = 2000;
    int searchResultLimit = 50;
    float searchAlpha = 0.4f;
    bool encryptionEnabled = false;
};
class Config {
public:
    static Config& instance();
    void load(const std::string& filePath);
    void save();
    const AppConfig& get() const { return cfg_; }
    AppConfig& mutableConfig() { return cfg_; }
private:
    Config() = default;
    AppConfig cfg_;
    std::string fpath_;
    void applyDefaults();
};
}
