function(stageforge_add_license name file)
    if(NOT EXISTS "${file}")
        install(CODE "message(FATAL_ERROR \"${name} has no license here. Use the release preset to make a package.\")"
            COMPONENT stageforge)
        return()
    endif()
    install(FILES "${file}" DESTINATION ${_files}/licenses RENAME "${name}.txt"
        COMPONENT stageforge)
endfunction()

set(_licenses
    confluence LICENSE
    creact LICENSE
    creact THIRD-PARTY-NOTICES.md
    foliage LICENSE
    luau LICENSE.txt
    luau lua_LICENSE.txt
    luauflow LICENSE
    miniaudio LICENSE
    moviekit LICENSE
    nlohmann_json LICENSE.MIT
    quickjs_ng LICENSE
    sdl3 LICENSE.txt
    siphon LICENSE
    stagekit LICENSE
    stb LICENSE
    stratus LICENSE
    thorvg LICENSE
    tomlplusplus LICENSE
    yoga LICENSE
    zlib LICENSE
    zstd LICENSE)
if(APPLE)
    list(APPEND _licenses metal-cpp LICENSE.txt)
else()
    list(APPEND _licenses
        vk-bootstrap LICENSE.txt
        volk LICENSE.md
        vulkan-headers LICENSE.md
        vulkanmemoryallocator LICENSE.txt)
endif()
if(APPLE OR WIN32)
    list(APPEND _licenses spirv-cross LICENSE)
endif()
while(_licenses)
    list(POP_FRONT _licenses _name _license)
    FetchContent_GetProperties(${_name})
    cmake_path(GET _license STEM _stem)
    string(REPLACE LICENSE "${_name}" _title "${_stem}")
    stageforge_add_license("${_title}" "${${_name}_SOURCE_DIR}/${_license}")
endwhile()

stageforge_add_license(stageforge "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
stageforge_add_license(wasynth
    "${stagekit_SOURCE_DIR}/games/courage_reborn/features/movement/stagekit_movement/body/wasm-license.txt")

get_filename_component(_slang_root "${_slang_folder}" DIRECTORY)
stageforge_add_license(slang "${_slang_root}/LICENSE")
install(DIRECTORY "${_slang_root}/LICENSES/" "${_slang_root}/third-party-notices/"
    DESTINATION ${_files}/licenses/slang COMPONENT stageforge)

foreach(_package react react-reconciler scheduler)
    install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/ui/node_modules/${_package}/LICENSE"
        DESTINATION ${_files}/licenses RENAME "${_package}.txt" COMPONENT stageforge)
endforeach()
