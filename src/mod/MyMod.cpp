#include "mod/MyMod.h"

#include <algorithm>
#include <filesystem>
#include <string>
#include <string_view>

#include <pl/Mod.hpp>
#include <pl/ModMenu.hpp>

namespace clange_me {

namespace {

constexpr const char* MODULE_ID = "emily.settings";

bool parseBool(std::string_view value) {
    return value == "true" || value == "1";
}

int parseInt(std::string_view value, int fallback) {
    try {
        return std::clamp(std::stoi(std::string(value)), 1, 16);
    } catch (...) {
        return fallback;
    }
}

}

ClangeMeMod& ClangeMeMod::instance() {
    static ClangeMeMod instance;
    return instance;
}

ClangeMeMod::ClangeMeMod()
    : mSelf(*ll::mod::NativeMod::current()) {}

bool ClangeMeMod::load() {
    auto& self = getSelf();

    self.getLogger().info("Loading Emily...");

    std::error_code ec;

    std::filesystem::create_directories(self.getDataDir(), ec);
    if (ec) {
        self.getLogger().error("Data directory error: {}", ec.message());
        return false;
    }

    std::filesystem::create_directories(self.getConfigDir(), ec);
    if (ec) {
        self.getLogger().error("Config directory error: {}", ec.message());
        return false;
    }

    mConfigFile.emplace();

    if (!mConfigFile->load()) {
        self.getLogger().error("Failed to load Emily config");
        mConfigFile.reset();
        return false;
    }

    mConfig = mConfigFile->value();

    self.getLogger().info("Emily config loaded");
    return true;
}

bool ClangeMeMod::saveConfig() {
    if (!mConfigFile) {
        return false;
    }

    mConfigFile->value() = mConfig;

    if (!mConfigFile->save()) {
        getSelf().getLogger().error("Failed to save Emily config");
        return false;
    }

    return true;
}

bool ClangeMeMod::enable() {
    auto& self = getSelf();

    using pl::modmenu::ConfigType;

    self.getLogger().info("Registering Emily settings...");

    auto builder =
        pl::modmenu::ModuleBuilder(MODULE_ID, "Emily")
            .modId(self.getId())
            .description("Emily Sodium Lite Mobile")
            .defaultEnabled(mConfig.enabled)

            .onToggle([this](std::string_view, bool enabled) {
                mConfig.enabled = enabled;
                saveConfig();

                getSelf().getLogger().info(
                    "Emily module: {}",
                    enabled ? "ON" : "OFF"
                );
            })

            .onConfigChanged(
                [this](
                    std::string_view,
                    std::string_view key,
                    std::string_view value
                ) {
                    if (key == "renderDistance") {
                        mConfig.renderDistance =
                            parseInt(value, mConfig.renderDistance);
                    }
                    else if (key == "blockAnimations") {
                        mConfig.blockAnimations = parseBool(value);
                    }
                    else if (key == "entityCulling") {
                        mConfig.entityCulling = parseBool(value);
                    }
                    else if (key == "playerAnimations") {
                        mConfig.playerAnimations = parseBool(value);
                    }
                    else {
                        return;
                    }

                    saveConfig();

                    getSelf().getLogger().info(
                        "Emily setting updated: {}",
                        key
                    );
                }
            );

    builder
        .config(
            "renderDistance",
            "Render Distance",
            ConfigType::SliderInt,
            std::to_string(mConfig.renderDistance),
            "1",
            "16"
        )
        .config(
            "blockAnimations",
            "Block Animations",
            ConfigType::Toggle,
            mConfig.blockAnimations ? "true" : "false"
        )
        .config(
            "entityCulling",
            "Entity Culling",
            ConfigType::Toggle,
            mConfig.entityCulling ? "true" : "false"
        )
        .config(
            "playerAnimations",
            "Player Animations",
            ConfigType::Toggle,
            mConfig.playerAnimations ? "true" : "false"
        );

    if (!builder.registerModule()) {
        self.getLogger().error("Emily registration failed");
        return false;
    }

    self.getLogger().info("Emily registered successfully");
    return true;
}

bool ClangeMeMod::disable() {
    mConfig.enabled = false;
    saveConfig();

    getSelf().getLogger().info("Emily disabled.");
    return true;
}

bool ClangeMeMod::unload() {
    pl::modmenu::unregisterModule(MODULE_ID);

    saveConfig();
    mConfigFile.reset();

    getSelf().getLogger().info("Emily unloaded.");
    return true;
}

} // namespace clange_me
