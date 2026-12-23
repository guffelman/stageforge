include(FetchContent)

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(SDL3
    URL https://github.com/libsdl-org/SDL/archive/refs/tags/release-3.4.22.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP OFF SYSTEM)

set(CREACT_BACKEND_OPENGL OFF CACHE BOOL "" FORCE)
set(CREACT_BUILD_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(creact
    URL https://github.com/getcreact/Creact/archive/5b950112028293d480e873e149f19b26afb61f7f.tar.gz
    PATCH_COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_LIST_DIR}/../creact/patch_creact.cmake"
    DOWNLOAD_EXTRACT_TIMESTAMP OFF SYSTEM)

FetchContent_Declare(stagekit
    GIT_REPOSITORY https://git.gert.me/guffelman/stagekit.git
    GIT_TAG 6e96878c9db2eaf9147c743731edb61cff041b39)

FetchContent_MakeAvailable(SDL3 creact stagekit)

get_target_property(_yoga_options yogacore COMPILE_OPTIONS)
list(TRANSFORM _yoga_options REPLACE "-fno-rtti" "-frtti")
set_target_properties(yogacore PROPERTIES COMPILE_OPTIONS "${_yoga_options}")
