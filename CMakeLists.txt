cmake_minimum_required(VERSION 3.25)
project(Stageforge VERSION 0.1.0 LANGUAGES C CXX)
if(APPLE)
    enable_language(OBJCXX)
elseif(MINGW)
    enable_language(RC)
endif()

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(cmake/deps/dependencies.cmake)
include(cmake/modules/shaders.cmake)

file(GLOB_RECURSE _core_sources CONFIGURE_DEPENDS
    src/assets/*.cpp src/editor/*.cpp src/play/*.cpp src/project/*.cpp src/scene/*.cpp
    src/utility/*.cpp src/world/*.cpp)
if(WIN32)
    list(APPEND _core_sources src/platform/windows/thread_priority.cpp)
elseif(APPLE)
    list(APPEND _core_sources src/platform/macos/thread_priority.cpp)
else()
    list(APPEND _core_sources src/platform/linux/thread_priority.cpp)
endif()
add_library(stageforge_core STATIC ${_core_sources})
target_include_directories(stageforge_core PUBLIC src)
target_link_libraries(stageforge_core PUBLIC stagekit::courage
    PRIVATE luauflow nlohmann_json::nlohmann_json)

file(GLOB_RECURSE _app_sources CONFIGURE_DEPENDS src/app/*.cpp src/render/*.cpp src/ui/*.cpp)
list(APPEND _app_sources
    src/platform/menu.cpp
    src/platform/shader_compiler.cpp
    src/platform/sound_player.cpp)
if(WIN32)
    list(APPEND _app_sources
        src/platform/windows/cpu_times.cpp
        src/platform/windows/full_speed.cpp
        src/platform/windows/menu_bar.cpp
        src/platform/windows/native_window.cpp
        src/platform/slang_shader_check.cpp)
elseif(APPLE)
    list(APPEND _app_sources
        src/platform/macos/cpu_times.cpp
        src/platform/macos/full_speed.mm
        src/platform/macos/menu_bar.mm
        src/platform/macos/native_window.cpp
        src/platform/macos/shader_check.mm)
    set_source_files_properties(src/platform/macos/full_speed.mm src/platform/macos/menu_bar.mm
        src/platform/macos/shader_check.mm
        PROPERTIES COMPILE_OPTIONS -fobjc-arc)
else()
    list(APPEND _app_sources
        src/platform/linux/cpu_times.cpp
        src/platform/linux/full_speed.cpp
        src/platform/linux/menu_bar.cpp
        src/platform/linux/native_window.cpp
        src/platform/slang_shader_check.cpp)
endif()
add_executable(stageforge WIN32 src/main.cpp ${_app_sources})
stageforge_add_shaders(stageforge mesh.vert mesh.frag particle.vert particle.frag place.vert place.frag
    layered.vert layered.frag plant.vert shadow.vert shadow.frag sky.vert sky.frag rain.frag screen.vert bloom_down.frag bloom_up.frag
    meter.frag finish.frag compose.frag water.vert water_deep.frag water.frag)
stageforge_add_effect_source(stageforge)
set_target_properties(stageforge PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "$<1:${CMAKE_CURRENT_BINARY_DIR}>"
    BUILD_RPATH $<IF:$<PLATFORM_ID:Darwin>,@loader_path,$ORIGIN>)
target_link_libraries(stageforge PRIVATE
    stageforge_core luauflow creact::creact creact::stratus creact::module_browser_layout
    creact::module_svg_raster SDL3::SDL3 stratus::stratus stratus_slang nlohmann_json::nlohmann_json
    $<$<PLATFORM_ID:Windows>:comctl32> "$<$<PLATFORM_ID:Darwin>:-framework Cocoa;-framework Metal>")
stagekit_use_utf8(stageforge)
if(WIN32)
    get_directory_property(_slang_files DIRECTORY "${stratus_SOURCE_DIR}" DEFINITION STRATUS_SLANG_RUNTIME)
    get_target_property(_slang_library stratus_slang IMPORTED_LOCATION)
    get_filename_component(_slang_folder "${_slang_library}" DIRECTORY)
    file(GLOB _slang_glsl "${_slang_folder}/slang-glsl-module*.dll")
    add_custom_command(TARGET stageforge POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different ${_slang_files} ${_slang_glsl}
            "$<TARGET_FILE:luauflow>" "$<TARGET_FILE_DIR:stageforge>"
        VERBATIM)
endif()
foreach(_shape block doorway paints stone_room water)
    configure_file(data/shapes/${_shape}.glb "${CMAKE_CURRENT_BINARY_DIR}/data/shapes/${_shape}.glb" COPYONLY)
endforeach()
configure_file("${stagekit_SOURCE_DIR}/games/courage_reborn/data/actor_models.json" "${CMAKE_CURRENT_BINARY_DIR}/data/actor_models.json" COPYONLY)
configure_file(data/skies.json "${CMAKE_CURRENT_BINARY_DIR}/data/skies.json" COPYONLY)
configure_file("${stagekit_SOURCE_DIR}/games/courage_reborn/data/pieces.json" "${CMAKE_CURRENT_BINARY_DIR}/data/pieces.json" COPYONLY)
file(REMOVE_RECURSE
    "${CMAKE_CURRENT_BINARY_DIR}/plugins/moviekit"
    "${CMAKE_CURRENT_BINARY_DIR}/plugins/foliage"
    "${CMAKE_CURRENT_BINARY_DIR}/features"
    "${CMAKE_CURRENT_BINARY_DIR}/data/saves/courage-reborn")
file(COPY "${moviekit_SOURCE_DIR}/" DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/plugins/moviekit"
     PATTERN ".git" EXCLUDE)
file(COPY "${foliage_SOURCE_DIR}/plugin.json" "${foliage_SOURCE_DIR}/scripts"
     DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/plugins/foliage")
file(COPY "${stagekit_SOURCE_DIR}/games/courage_reborn/features" DESTINATION "${CMAKE_CURRENT_BINARY_DIR}")
set(STAGEFORGE_SAVE_DATABASE "${CMAKE_CURRENT_SOURCE_DIR}/.cache/save-database" CACHE PATH
    "Clone of Linifadomra/Save-Database whose saves Play offers")
if(EXISTS "${STAGEFORGE_SAVE_DATABASE}/CourageReborn")
    file(COPY "${STAGEFORGE_SAVE_DATABASE}/CourageReborn/"
         DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/data/saves/courage-reborn"
         FILES_MATCHING PATTERN "*.gci")
endif()
include(cmake/creact/interface.cmake)
include(cmake/packaging/package.cmake)

target_compile_options(stageforge_core PUBLIC $<$<COMPILE_LANG_AND_ID:CXX,MSVC>:/utf-8>)
foreach(_target stageforge_core stageforge)
    target_compile_options(${_target} PRIVATE
        $<$<CXX_COMPILER_ID:MSVC>:/W4>
        $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wconversion>)
endforeach()
