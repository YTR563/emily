#include "mod/MyMod.h"

#include <filesystem>

#include <pl/Mod.hpp>

namespace clange_me {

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
    getSelf().getLogger().info(
        "Emily enabled. Mod Menu registration disabled for testing."
    );

    return true;
}

bool ClangeMeMod::disable() {
    getSelf().getLogger().info(
        "Emily disabled."
    );

    return true;
}

bool ClangeMeMod::unload() {
    mConfigFile.reset();

    getSelf().getLogger().info(
        "Emily unloaded."
    );

    return true;
}

} // namespace clange_me
