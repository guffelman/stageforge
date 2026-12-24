find_program(STAGEFORGE_GLSLC glslc REQUIRED)

function(stageforge_add_shaders target)
    set(_out "${CMAKE_CURRENT_BINARY_DIR}/shaders")
    file(MAKE_DIRECTORY "${_out}")
    foreach(_name IN LISTS ARGN)
        string(REPLACE "." "_" _symbol "${_name}")
        set(_source "${CMAKE_CURRENT_SOURCE_DIR}/shaders/${_name}")
        add_custom_command(
            OUTPUT "${_out}/${_symbol}.hpp"
            COMMAND "${STAGEFORGE_GLSLC}" "${_source}" -O -o "${_out}/${_symbol}.spv"
            COMMAND "${CMAKE_COMMAND}" -DSYMBOL=${_symbol} -DDIR=${_out}
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules/embed_shader.cmake"
            DEPENDS "${_source}"
                "${CMAKE_CURRENT_SOURCE_DIR}/shaders/draw.glsl"
                "${CMAKE_CURRENT_SOURCE_DIR}/shaders/light.glsl"
                "${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules/embed_shader.cmake"
            VERBATIM)
        target_sources(${target} PRIVATE "${_out}/${_symbol}.hpp")
    endforeach()
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
endfunction()
