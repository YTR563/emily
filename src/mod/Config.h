#pragma once

#include <pl/Config.hpp>
#include <nlohmann/json.hpp>

namespace clange_me {

struct ModConfig {
    int version = 1;
    bool enabled = true;

    int renderDistance = 4;

    bool blockAnimations = false;
    bool entityCulling = true;
    bool playerAnimations = true;
};

nlohmann::json makeDefaultConfigJson();
nlohmann::json makeConfigSchemaJson();

} // namespace clange_me
