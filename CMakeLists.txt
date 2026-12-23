cmake_minimum_required(VERSION 3.25)
project(Stageforge VERSION 0.1.0 LANGUAGES C CXX)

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
    src/assets/*.cpp src/editor/*.cpp src/frameworks/*.cpp src/play/*.cpp src/scene/*.cpp
    src/utility/*.cpp)
add_library(stageforge_core STATIC ${_core_sources})
target_include_directories(stageforge_core PUBLIC src)
target_link_libraries(stageforge_core PUBLIC stagekit::stagekit PRIVATE nlohmann_json::nlohmann_json)

file(GLOB_RECURSE _app_sources CONFIGURE_DEPENDS src/app/*.cpp src/render/*.cpp src/ui/*.cpp)
add_executable(stageforge src/main.cpp ${_app_sources})
stageforge_add_shaders(stageforge mesh.vert mesh.frag)
target_link_libraries(stageforge PRIVATE
    stageforge_core creact::creact creact::module_browser_layout
    creact::module_svg_raster SDL3::SDL3 nlohmann_json::nlohmann_json)
configure_file(data/ground.glb "${CMAKE_CURRENT_BINARY_DIR}/data/ground.glb" COPYONLY)
configure_file(data/actor_models.json "${CMAKE_CURRENT_BINARY_DIR}/data/actor_models.json" COPYONLY)
include(cmake/creact/interface.cmake)

foreach(_target stageforge_core stageforge)
    target_compile_options(${_target} PRIVATE
        $<$<CXX_COMPILER_ID:MSVC>:/W4>
        $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wconversion>)
endforeach()
