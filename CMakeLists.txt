cmake_minimum_required(VERSION 3.22)

project(Emily LANGUAGES CXX)

# ==================================================
# C++ SETTINGS
# ==================================================

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# ==================================================
# EMILY IDENTITY
# ==================================================

set(MOD_ID "emily" CACHE STRING "Mod package directory")
set(MOD_NAME "Emily" CACHE STRING "Mod display name")
set(MOD_AUTHOR "EmilyDreemurr" CACHE STRING "Mod author")
set(MOD_VERSION "1.0.0" CACHE STRING "Mod version")
set(MOD_LIBRARY_NAME "emily" CACHE STRING "Native library name")
set(MOD_ICON "" CACHE STRING "Optional mod icon path")

# Support Minecraft 1.26.x
set(
    MOD_MINECRAFT_VERSIONS
    "[\"1.26.*\"]"
    CACHE STRING
    "Minecraft versions"
    FORCE
)

# ==================================================
# DEPENDENCIES
# ==================================================

include(FetchContent)

FetchContent_Declare(
    preloader_android
    GIT_REPOSITORY https://github.com/LiteLDev/preloader-android.git
    GIT_TAG cc08b40
    SOURCE_SUBDIR cmake/preloader-sdk
)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)

FetchContent_Declare(
    boost_pfr
    GIT_REPOSITORY https://github.com/boostorg/pfr.git
    GIT_TAG boost-1.88.0
)

FetchContent_Declare(
    magic_enum
    GIT_REPOSITORY https://github.com/Neargye/magic_enum.git
    GIT_TAG v0.9.7
)

FetchContent_Declare(
    fmt
    GIT_REPOSITORY https://github.com/fmtlib/fmt.git
    GIT_TAG 11.2.0
)

set(FMT_DOC OFF CACHE BOOL "" FORCE)
set(FMT_TEST OFF CACHE BOOL "" FORCE)
set(FMT_INSTALL OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(
    preloader_android
    nlohmann_json
    boost_pfr
    magic_enum
    fmt
)

FetchContent_GetProperties(preloader_android)

set(
    LEVI_PRELOADER_INCLUDE_DIR
    "${preloader_android_SOURCE_DIR}/include"
)

# ==================================================
# HOST CONFIG GENERATOR
# ==================================================

if(NOT ANDROID)

    set(
        LEVI_GENERATED_CONFIG_DIR
        "${CMAKE_CURRENT_BINARY_DIR}/generated-config"
    )

    add_executable(levi_config_generator
        src/config_generator.cpp
        src/mod/Config.cpp
    )

    target_include_directories(levi_config_generator
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/src"
            "${LEVI_PRELOADER_INCLUDE_DIR}"
    )

    target_compile_definitions(levi_config_generator
        PRIVATE
            PL_CONFIG_NO_RUNTIME
    )

    target_link_libraries(levi_config_generator
        PRIVATE
            nlohmann_json::nlohmann_json
            Boost::pfr
            magic_enum::magic_enum
    )

    add_custom_target(levi_generate_config
        COMMAND levi_config_generator
            "${LEVI_GENERATED_CONFIG_DIR}"
        DEPENDS levi_config_generator
        COMMENT "Generating Emily configuration"
        VERBATIM
    )

    return()
endif()

# ==================================================
# PACKAGE CONFIGURATION
# ==================================================

if(NOT DEFINED LEVI_PACKAGE_CONFIG_DIR)
    set(
        LEVI_PACKAGE_CONFIG_DIR
        "${CMAKE_CURRENT_SOURCE_DIR}/config"
        CACHE PATH
        "Directory containing config files"
    )
endif()

get_filename_component(
    LEVI_PACKAGE_CONFIG_DIR
    "${LEVI_PACKAGE_CONFIG_DIR}"
    ABSOLUTE
)

set(
    LEVI_PACKAGE_CONFIG_JSON
    "${LEVI_PACKAGE_CONFIG_DIR}/config.json"
)

set(
    LEVI_PACKAGE_CONFIG_SCHEMA
    "${LEVI_PACKAGE_CONFIG_DIR}/config.schema.json"
)

if(NOT IS_DIRECTORY "${LEVI_PACKAGE_CONFIG_DIR}")
    message(FATAL_ERROR
        "Emily config directory not found: ${LEVI_PACKAGE_CONFIG_DIR}"
    )
endif()

if(NOT EXISTS "${LEVI_PACKAGE_CONFIG_JSON}")
    message(FATAL_ERROR
        "Emily config.json not found: ${LEVI_PACKAGE_CONFIG_JSON}"
    )
endif()

if(NOT EXISTS "${LEVI_PACKAGE_CONFIG_SCHEMA}")
    message(FATAL_ERROR
        "Emily config.schema.json not found: ${LEVI_PACKAGE_CONFIG_SCHEMA}"
    )
endif()

# ==================================================
# ANDROID ABI VALIDATION
# ==================================================

if(
    NOT CMAKE_ANDROID_ARCH_ABI STREQUAL "arm64-v8a"
    AND NOT CMAKE_ANDROID_ARCH_ABI STREQUAL "armeabi-v7a"
)
    message(FATAL_ERROR
        "Unsupported Android ABI: ${CMAKE_ANDROID_ARCH_ABI}"
    )
endif()

# ==================================================
# PRELOADER
# ==================================================

option(
    LEVI_LINK_PRELOADER
    "Link LeviLauncher preloader"
    ON
)

if(LEVI_LINK_PRELOADER AND NOT TARGET preloader)
    add_subdirectory(
        "${preloader_android_SOURCE_DIR}"
        "${CMAKE_BINARY_DIR}/_preloader_android"
    )
endif()

# ==================================================
# EMILY NATIVE LIBRARY
# ==================================================

add_library(${MOD_LIBRARY_NAME} SHARED
    src/main.cpp
    src/mod/Config.cpp
    src/mod/MyMod.cpp
    src/mod/hooks/HookManager.cpp
)

set_target_properties(${MOD_LIBRARY_NAME} PROPERTIES
    OUTPUT_NAME "${MOD_LIBRARY_NAME}"
)

target_include_directories(${MOD_LIBRARY_NAME}
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
        "${LEVI_PRELOADER_INCLUDE_DIR}"
)

target_compile_options(${MOD_LIBRARY_NAME}
    PRIVATE
        $<$<COMPILE_LANG_AND_ID:CXX,Clang,GNU>:-fvisibility=hidden>
        $<$<COMPILE_LANG_AND_ID:CXX,Clang,GNU>:-fvisibility-inlines-hidden>
)

target_link_options(${MOD_LIBRARY_NAME}
    PRIVATE
        "-Wl,-z,max-page-size=16384"
)

find_library(
    ANDROID_LOG_LIBRARY
    log
    REQUIRED
)

target_link_libraries(${MOD_LIBRARY_NAME}
    PRIVATE
        ${ANDROID_LOG_LIBRARY}
        nlohmann_json::nlohmann_json
        Boost::pfr
        magic_enum::magic_enum
        fmt::fmt
)

if(TARGET preloader)
    target_link_libraries(${MOD_LIBRARY_NAME}
        PRIVATE
            preloader
    )
else()
    target_link_options(${MOD_LIBRARY_NAME}
        PRIVATE
            "-Wl,--unresolved-symbols=ignore-all"
    )
endif()

# ==================================================
# STRIP NATIVE LIBRARY
# ==================================================

if(NOT CMAKE_STRIP)
    message(FATAL_ERROR
        "CMAKE_STRIP is required for Android packaging"
    )
endif()

add_custom_command(TARGET ${MOD_LIBRARY_NAME} POST_BUILD
    COMMAND "${CMAKE_STRIP}"
        --strip-unneeded
        "$<TARGET_FILE:${MOD_LIBRARY_NAME}>"
    COMMENT "Stripping Emily native library"
    VERBATIM
)

# ==================================================
# GENERATE MANIFEST
# ==================================================

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/manifest.json.in"
    "${CMAKE_CURRENT_BINARY_DIR}/manifest.json"
    @ONLY
)

# ==================================================
# PACKAGE PATHS
# ==================================================

set(
    LEVI_PACKAGE_ROOT
    "${CMAKE_CURRENT_BINARY_DIR}/package"
)

set(
    LEVI_PACKAGE_MOD_DIR
    "${LEVI_PACKAGE_ROOT}/${MOD_ID}"
)

set(
    LEVI_PACKAGE_FILE
    "${CMAKE_CURRENT_BINARY_DIR}/${MOD_ID}-${MOD_VERSION}-${CMAKE_ANDROID_ARCH_ABI}.levipack"
)

# ==================================================
# CONFIG COPY COMMAND
# ==================================================

set(LEVI_PACKAGE_CONFIG_COMMAND
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${LEVI_PACKAGE_CONFIG_DIR}"
        "${LEVI_PACKAGE_MOD_DIR}/config"
)

# ==================================================
# OPTIONAL ICON
# ==================================================

set(LEVI_PACKAGE_ICON_COMMAND)

if(NOT "${MOD_ICON}" STREQUAL "")

    if(IS_ABSOLUTE "${MOD_ICON}")
        message(FATAL_ERROR
            "MOD_ICON must be a relative path"
        )
    endif()

    if(MOD_ICON MATCHES "(^|/)\\.\\.(/|$)")
        message(FATAL_ERROR
            "MOD_ICON cannot contain parent directory traversal"
        )
    endif()

    set(
        MOD_ICON_SOURCE
        "${CMAKE_CURRENT_SOURCE_DIR}/${MOD_ICON}"
    )

    if(NOT EXISTS "${MOD_ICON_SOURCE}")
        message(FATAL_ERROR
            "Mod icon not found: ${MOD_ICON_SOURCE}"
        )
    endif()

    get_filename_component(
        MOD_ICON_DIR
        "${MOD_ICON}"
        DIRECTORY
    )

    if(NOT "${MOD_ICON_DIR}" STREQUAL "")
        list(APPEND LEVI_PACKAGE_ICON_COMMAND
            COMMAND "${CMAKE_COMMAND}" -E make_directory
                "${LEVI_PACKAGE_MOD_DIR}/${MOD_ICON_DIR}"
        )
    endif()

    list(APPEND LEVI_PACKAGE_ICON_COMMAND
        COMMAND "${CMAKE_COMMAND}" -E copy
            "${MOD_ICON_SOURCE}"
            "${LEVI_PACKAGE_MOD_DIR}/${MOD_ICON}"
    )
endif()

# ==================================================
# BUILD LEVIPACK
# ==================================================

add_custom_target(levi_package

    COMMAND "${CMAKE_COMMAND}" -E rm -rf
        "${LEVI_PACKAGE_ROOT}"

    COMMAND "${CMAKE_COMMAND}" -E make_directory
        "${LEVI_PACKAGE_MOD_DIR}"

    COMMAND "${CMAKE_COMMAND}" -E copy
        "$<TARGET_FILE:${MOD_LIBRARY_NAME}>"
        "${LEVI_PACKAGE_MOD_DIR}/lib${MOD_LIBRARY_NAME}.so"

    COMMAND "${CMAKE_COMMAND}" -E copy
        "${CMAKE_CURRENT_BINARY_DIR}/manifest.json"
        "${LEVI_PACKAGE_MOD_DIR}/manifest.json"

    ${LEVI_PACKAGE_ICON_COMMAND}
    ${LEVI_PACKAGE_CONFIG_COMMAND}

    COMMAND "${CMAKE_COMMAND}" -E chdir
        "${LEVI_PACKAGE_ROOT}"
        "${CMAKE_COMMAND}" -E tar
        "cf"
        "${LEVI_PACKAGE_FILE}"
        --format=zip
        "${MOD_ID}"

    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"

    DEPENDS ${MOD_LIBRARY_NAME}

    COMMENT "Packaging Emily for LeviLauncher"

    VERBATIM
)
