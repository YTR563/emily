#include "mod/MyMod.h"

#include <filesystem>

#include <pl/Mod.hpp>
#include <pl/ModMenu.hpp>

namespace clange_me {

namespace {
constexpr const char* MODULE_ID = "emily.settings";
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

    self.getLogger().info("Testing minimal Emily registration...");

    const bool registered =
        pl::modmenu::ModuleBuilder(MODULE_ID, "Emily")
            .modId(self.getId())
            .description("Emily Sodium Lite Mobile")
            .defaultEnabled(false)
            .registerModule();

    if (!registered) {
        self.getLogger().error("Emily registration rejected");
        return false;
    }

    self.getLogger().info("Emily registered successfully");
    return true;
}

bool ClangeMeMod::disable() {
    pl::modmenu::unregisterModule(MODULE_ID);

    getSelf().getLogger().info("Emily disabled.");
    return true;
}

bool ClangeMeMod::unload() {
    pl::modmenu::unregisterModule(MODULE_ID);

    mConfigFile.reset();

    getSelf().getLogger().info("Emily unloaded.");
    return true;
}

} // namespace clange_me
