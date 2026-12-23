find_program(STAGEFORGE_BUN bun REQUIRED)

set(_ui "${CMAKE_CURRENT_SOURCE_DIR}/ui")
set(_ui_out "$<TARGET_FILE_DIR:stageforge>/ui")
file(GLOB_RECURSE _ui_sources CONFIGURE_DEPENDS "${_ui}/src/*")

add_custom_command(
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ui.stamp"
    COMMAND "${STAGEFORGE_BUN}" install --frozen-lockfile
    COMMAND "${STAGEFORGE_BUN}" run typecheck
    COMMAND "${STAGEFORGE_BUN}" run build
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${_ui}/dist" "${_ui_out}"
    COMMAND "${CMAKE_COMMAND}" -E touch "${CMAKE_CURRENT_BINARY_DIR}/ui.stamp"
    DEPENDS ${_ui_sources}
        "${CMAKE_CURRENT_SOURCE_DIR}/data/actor_settings.json"
        "${CMAKE_CURRENT_SOURCE_DIR}/data/items.json"
        "${CMAKE_CURRENT_SOURCE_DIR}/data/names.json"
        "${_ui}/package.json"
        "${_ui}/bun.lock"
        "${_ui}/patches/creact-text-clicks.patch"
        "${_ui}/vite.config.ts"
    WORKING_DIRECTORY "${_ui}"
    VERBATIM)
add_custom_target(stageforge_ui DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/ui.stamp")
add_dependencies(stageforge stageforge_ui)
creact_stage_shaders_for(stageforge ASSETS_ROOT "${CMAKE_CURRENT_BINARY_DIR}/ui")
