
#include "mod/MyMod.h"

#include <filesystem>

#include <pl/Mod.hpp>

namespace clange_me {

ClangeMeMod &ClangeMeMod::instance() {
    static ClangeMeMod instance;
    return instance;
}

ClangeMeMod::ClangeMeMod()
    : mSelf(*ll::mod::NativeMod::current()) {}

bool ClangeMeMod::load() {
    auto &self = getSelf();
    self.getLogger().debug("Loading Emily...");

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
        self.getLogger().warn("Failed to load Emily config");
        return false;
    }

    mConfig = mConfigFile->value();

    self.getLogger().info(
        "Emily loaded successfully: {}",
        self.getModDir().string()
    );

    return true;
}

bool ClangeMeMod::enable() {
    auto &self = getSelf();
    self.getLogger().debug("Enabling Emily...");

    if (!mConfig.enabled) {
        self.getLogger().info("Emily is disabled in config");
        return true;
    }

    self.getLogger().info("Emily enabled successfully");
    return true;
}

bool ClangeMeMod::disable() {
    getSelf().getLogger().debug("Disabling Emily...");
    return true;
}

bool ClangeMeMod::unload() {
    getSelf().getLogger().debug("Unloading Emily...");

    mConfigFile.reset();

    return true;
}

} // namespace clange_me
