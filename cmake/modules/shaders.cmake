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
            COMMAND "${CMAKE_COMMAND}" -DSYMBOL=${_symbol} -DKIND=spv -DDIR=${_out}
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules/embed_shader.cmake"
            DEPENDS "${_source}"
                "${CMAKE_CURRENT_SOURCE_DIR}/shaders/draw.glsl"
                "${CMAKE_CURRENT_SOURCE_DIR}/shaders/light.glsl"
                "${CMAKE_CURRENT_SOURCE_DIR}/shaders/place_light.glsl"
                "${CMAKE_CURRENT_SOURCE_DIR}/shaders/surface.glsl"
                "${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules/embed_shader.cmake"
            VERBATIM)
        target_sources(${target} PRIVATE "${_out}/${_symbol}.hpp")
    endforeach()
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
endfunction()

function(stageforge_add_effect_source target)
    set(_out "${CMAKE_CURRENT_BINARY_DIR}/shaders")
    set(_folder "${CMAKE_CURRENT_SOURCE_DIR}/shaders")
    set(_embed "${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules/embed_shader.cmake")
    add_custom_command(
        OUTPUT "${_out}/mesh_effect.hpp"
        COMMAND "${STAGEFORGE_GLSLC}" -DMATERIAL_EFFECT -E mesh.frag -o "${_out}/mesh_effect.glsl"
        COMMAND "${CMAKE_COMMAND}" -DSYMBOL=mesh_effect -DKIND=glsl -DDIR=${_out} -P "${_embed}"
        WORKING_DIRECTORY "${_folder}"
        DEPENDS "${_folder}/mesh.frag" "${_folder}/draw.glsl" "${_folder}/light.glsl" "${_embed}"
        VERBATIM)
    target_sources(${target} PRIVATE "${_out}/mesh_effect.hpp")
endfunction()
