find_program(STAGEFORGE_BUN bun REQUIRED)

set(_ui "${CMAKE_CURRENT_SOURCE_DIR}/ui")
set(_ui_out "$<TARGET_FILE_DIR:stageforge>/ui")
file(GLOB _game_tables CONFIGURE_DEPENDS "${stagekit_SOURCE_DIR}/games/courage_reborn/data/*.json")
foreach(_table ${_game_tables})
    cmake_path(GET _table FILENAME _name)
    configure_file("${_table}" "${_ui}/game/${_name}" COPYONLY)
endforeach()
luauflow_use_interface("${_ui}")
file(GLOB_RECURSE _ui_sources CONFIGURE_DEPENDS "${_ui}/src/*" "${luauflow_SOURCE_DIR}/ui/src/*"
    "${luauflow_SOURCE_DIR}/plugins/*" "${_ui}/game/*.json" "${CMAKE_CURRENT_SOURCE_DIR}/data/*.json")

add_custom_command(
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ui.stamp"
    COMMAND "${STAGEFORGE_BUN}" install --frozen-lockfile
    COMMAND "${STAGEFORGE_BUN}" run typecheck
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "${_ui}/dist"
    COMMAND "${STAGEFORGE_BUN}" run build
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "${_ui_out}"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${_ui}/dist" "${_ui_out}"
    COMMAND "${CMAKE_COMMAND}" -E touch "${CMAKE_CURRENT_BINARY_DIR}/ui.stamp"
    DEPENDS ${_ui_sources}
        "${_ui}/package.json"
        "${_ui}/bun.lock"
        "${_ui}/patches/creact-text-clicks.patch"
        "${_ui}/vite.config.ts"
    WORKING_DIRECTORY "${_ui}"
    VERBATIM)
add_custom_target(stageforge_ui DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/ui.stamp")
add_dependencies(stageforge stageforge_ui)
