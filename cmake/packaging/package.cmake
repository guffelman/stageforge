set(STAGEFORGE_SIGN_IDENTITY "-" CACHE STRING "Certificate that signs the Mac app, - for none")

if(APPLE)
    set(_programs Stageforge.app/Contents/MacOS)
    set(_files Stageforge.app/Contents/Resources)
    set(_beside @loader_path)
    set(_system macos)
    set(CPACK_GENERATOR ZIP)
    set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY OFF)
elseif(WIN32)
    set(_programs .)
    set(_files .)
    set(_beside "")
    set(_system windows)
    set(CPACK_GENERATOR ZIP)
else()
    set(_programs .)
    set(_files .)
    set(_beside $ORIGIN)
    set(_system linux)
    set(CPACK_GENERATOR TGZ)
endif()

set(_libraries stagekit stagekit_courage luauflow)
set_target_properties(stageforge ${_libraries} PROPERTIES INSTALL_RPATH "${_beside}")
install(TARGETS stageforge ${_libraries}
    RUNTIME DESTINATION ${_programs} COMPONENT stageforge
    LIBRARY DESTINATION ${_programs} COMPONENT stageforge
    ARCHIVE DESTINATION lib COMPONENT development)

get_target_property(_slang_library stratus_slang IMPORTED_LOCATION)
get_filename_component(_slang_folder "${_slang_library}" DIRECTORY)
file(GLOB _slang_libraries
    "${_slang_folder}/*slang-compiler*${CMAKE_SHARED_LIBRARY_SUFFIX}*"
    "${_slang_folder}/*slang-glslang*${CMAKE_SHARED_LIBRARY_SUFFIX}*"
    "${_slang_folder}/*slang-glsl-module*${CMAKE_SHARED_LIBRARY_SUFFIX}*")
foreach(_library IN LISTS _slang_libraries)
    if(NOT IS_SYMLINK "${_library}")
        install(PROGRAMS "${_library}" DESTINATION ${_programs} COMPONENT stageforge)
    endif()
endforeach()

set(_built "$<TARGET_FILE_DIR:stageforge>")
install(DIRECTORY "${_built}/ui" "${_built}/data" "${_built}/features" "${_built}/bundled"
    DESTINATION ${_files} COMPONENT stageforge
    PATTERN __pycache__ EXCLUDE
    PATTERN .DS_Store EXCLUDE
    REGEX "/data/saves$" EXCLUDE)
install(DIRECTORY "${_built}/plugins/moviekit" "${_built}/plugins/foliage"
    DESTINATION ${_files}/plugins COMPONENT stageforge)

include("${CMAKE_CURRENT_LIST_DIR}/licenses.cmake")

if(APPLE)
    configure_file("${CMAKE_CURRENT_LIST_DIR}/Info.plist.in"
        "${CMAKE_CURRENT_BINARY_DIR}/Info.plist" @ONLY)
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/Info.plist" DESTINATION Stageforge.app/Contents
        COMPONENT stageforge)
    set(_entitlements "${CMAKE_CURRENT_LIST_DIR}/stageforge.entitlements")
    configure_file("${CMAKE_CURRENT_LIST_DIR}/finish_app.cmake.in"
        "${CMAKE_CURRENT_BINARY_DIR}/finish_app.cmake" @ONLY)
    install(SCRIPT "${CMAKE_CURRENT_BINARY_DIR}/finish_app.cmake" COMPONENT stageforge)
elseif(WIN32)
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION .)
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_COMPONENT stageforge)
    include(InstallRequiredSystemLibraries)
    target_compile_definitions(SDL3-static PRIVATE "SDL_FILE=\"SDL\"")
endif()

set(_processor "${CMAKE_SYSTEM_PROCESSOR}")
if(APPLE AND CMAKE_OSX_ARCHITECTURES)
    set(_processor "${CMAKE_OSX_ARCHITECTURES}")
endif()
string(TOLOWER "${_processor}" _processor)
string(REGEX REPLACE "^(amd64|x86_64)$" x64 _processor "${_processor}")
string(REGEX REPLACE "^aarch64$" arm64 _processor "${_processor}")

set(CPACK_PACKAGE_NAME Stageforge)
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_FILE_NAME "Stageforge-${PROJECT_VERSION}-${_system}-${_processor}")
set(CPACK_PACKAGE_CHECKSUM SHA256)
set(CPACK_STRIP_FILES ON)
set(CPACK_VERBATIM_VARIABLES ON)
set(CPACK_INSTALL_CMAKE_PROJECTS "${CMAKE_BINARY_DIR};Stageforge;stageforge;/")
include(CPack)
