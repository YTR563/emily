#include "mod/MyMod.h"

#include <algorithm>
#include <string>
#include <string_view>

#include <pl/Mod.hpp>
#include <pl/ModMenu.hpp>

namespace clange_me {

namespace {
constexpr const char* MODULE_ID = "emily.settings";

std::string boolString(bool value) {
    return value ? "true" : "false";
}

bool parseBool(std::string_view value, bool fallback) {
    if (value == "true" || value == "1") return true;
    if (value == "false" || value == "0") return false;
    return fallback;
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
        self.getLogger().error(
            "Failed to create data directory: {}",
            ec.message()
        );
        return false;
    }

    std::filesystem::create_directories(self.getConfigDir(), ec);
    if (ec) {
        self.getLogger().error(
            "Failed to create config directory: {}",
            ec.message()
        );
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

bool ClangeMeMod::enable() {
    auto& self = getSelf();

    self.getLogger().info("Registering Emily Mod Menu...");

    const bool registered =
        pl::modmenu::ModuleBuilder(MODULE_ID, "Emily")
            .modId(self.getId())
            .description(
                "Emily Sodium Lite Mobile settings"
            )
            .defaultEnabled(mConfig.enabled)

            .onToggle(
                [this](std::string_view moduleId, bool enabled) {
                    if (moduleId != MODULE_ID) return;

                    mConfig.enabled = enabled;

                    if (mConfigFile) {
                        mConfigFile->value() = mConfig;

                        if (!mConfigFile->save()) {
                            getSelf().getLogger().warn(
                                "Failed to save Emily toggle"
                            );
                        }
                    }

                    getSelf().getLogger().info(
                        "Emily {}",
                        enabled ? "enabled" : "disabled"
                    );
                }
            )

            .config(
                "renderDistance",
                "Render Distance",
                pl::modmenu::ConfigType::SliderInt,
                std::to_string(mConfig.renderDistance),
                "1",
                "16"
            )

            .config(
                "blockAnimations",
                "Block Animations",
                pl::modmenu::ConfigType::Toggle,
                boolString(mConfig.blockAnimations)
            )

            .config(
                "entityCulling",
                "Entity Culling",
                pl::modmenu::ConfigType::Toggle,
                boolString(mConfig.entityCulling)
            )

            .config(
                "playerAnimations",
                "Player Animations",
                pl::modmenu::ConfigType::Toggle,
                boolString(mConfig.playerAnimations)
            )

            .onConfigChanged(
                [this](
                    std::string_view moduleId,
                    std::string_view key,
                    std::string_view value
                ) {
                    if (moduleId != MODULE_ID) return;

                    if (key == "renderDistance") {
                        try {
                            int distance = std::stoi(
                                std::string(value)
                            );

                            mConfig.renderDistance =
                                std::clamp(distance, 1, 16);
                        } catch (...) {
                            return;
                        }
                    }
                    else if (key == "blockAnimations") {
                        mConfig.blockAnimations =
                            parseBool(value, mConfig.blockAnimations);
                    }
                    else if (key == "entityCulling") {
                        mConfig.entityCulling =
                            parseBool(value, mConfig.entityCulling);
                    }
                    else if (key == "playerAnimations") {
                        mConfig.playerAnimations =
                            parseBool(value, mConfig.playerAnimations);
                    }
                    else {
                        return;
                    }

                    if (mConfigFile) {
                        mConfigFile->value() = mConfig;

                        if (!mConfigFile->save()) {
                            getSelf().getLogger().warn(
                                "Failed to save Emily settings"
                            );
                        }
                    }
                }
            )

            .registerModule();

    if (!registered) {
        self.getLogger().error(
            "Failed to register Emily Mod Menu"
        );
        return false;
    }

    self.getLogger().info(
        "Emily Mod Menu registered successfully"
    );

    return true;
}

bool ClangeMeMod::disable() {
    pl::modmenu::unregisterModule(MODULE_ID);

    getSelf().getLogger().info("Emily menu unregistered");
    return true;
}

bool ClangeMeMod::unload() {
    pl::modmenu::unregisterModule(MODULE_ID);

    mConfigFile.reset();

    getSelf().getLogger().info("Emily unloaded");
    return true;
}

} // namespace clange_me
