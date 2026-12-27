include(FetchContent)

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(SDL3
    URL https://github.com/libsdl-org/SDL/archive/refs/tags/release-3.4.22.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP OFF SYSTEM)

set(CREACT_BACKEND_OPENGL OFF CACHE BOOL "" FORCE)
set(CREACT_BACKEND_SDL3GPU OFF CACHE BOOL "" FORCE)
set(CREACT_BUILD_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(creact
    URL https://github.com/getcreact/Creact/archive/5b950112028293d480e873e149f19b26afb61f7f.tar.gz
    PATCH_COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_LIST_DIR}/../creact/patch_creact.cmake"
    DOWNLOAD_EXTRACT_TIMESTAMP OFF SYSTEM)

set(STRATUS_SLANG ON CACHE BOOL "" FORCE)
set(STRATUS_OPENGL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(stratus
    GIT_REPOSITORY https://github.com/Pucas01/Stratus.git
    GIT_TAG a9fc78c441331b2f4fa6d57c90a9a296b7e3ccb1
    SYSTEM)

set(CREACT_STRATUS_BUILD_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(creact_stratus
    GIT_REPOSITORY https://github.com/Linifadomra/creact-stratus.git
    GIT_TAG 22058c9fb2ac851558794e32decc2b288206b515
    SYSTEM)

FetchContent_Declare(stagekit
    GIT_REPOSITORY https://git.gert.me/guffelman/stagekit.git
    GIT_TAG b3747ed286de0d54dc73600d76c63185e81c4492)

FetchContent_Declare(moviekit
    GIT_REPOSITORY https://git.gert.me/guffelman/moviekit.git
    GIT_TAG 069504e5913677d68f658a0e9fb35623901066ac)

FetchContent_Declare(luauflow
    GIT_REPOSITORY https://git.gert.me/guffelman/luauflow.git
    GIT_TAG f253464efd40ec583db68cb8fcd5956423a9cf85)

FetchContent_MakeAvailable(SDL3 stratus creact creact_stratus stagekit moviekit luauflow)

get_target_property(_yoga_options yogacore COMPILE_OPTIONS)
list(TRANSFORM _yoga_options REPLACE "-fno-rtti" "-frtti")
set_target_properties(yogacore PROPERTIES COMPILE_OPTIONS "${_yoga_options}")
