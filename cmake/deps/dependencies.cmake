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
    GIT_TAG e25717783b3c4d8e61a1877dd6ef42ae577650e1
    PATCH_COMMAND git checkout -- . && git apply --ignore-whitespace
        "${CMAKE_CURRENT_LIST_DIR}/../patches/stratus_bc4_bc5.patch"
    SYSTEM)

set(CREACT_STRATUS_BUILD_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(creact_stratus
    GIT_REPOSITORY https://github.com/Linifadomra/creact-stratus.git
    GIT_TAG 22058c9fb2ac851558794e32decc2b288206b515
    SYSTEM)

FetchContent_Declare(stagekit
    GIT_REPOSITORY https://git.gert.me/guffelman/stagekit.git
    GIT_TAG 21d5d151b404c070900ef51528403b5b1e46f59d)

FetchContent_Declare(moviekit
    GIT_REPOSITORY https://git.gert.me/guffelman/moviekit.git
    GIT_TAG 069504e5913677d68f658a0e9fb35623901066ac)

FetchContent_Declare(foliage
    GIT_REPOSITORY https://git.gert.me/guffelman/foliage.git
    GIT_TAG b20ac9a3c2d52f2aeb71430c1d9314ba22d25e94
    SOURCE_SUBDIR scripts)

FetchContent_Declare(luauflow
    GIT_REPOSITORY https://git.gert.me/guffelman/luauflow.git
    GIT_TAG f253464efd40ec583db68cb8fcd5956423a9cf85)

FetchContent_MakeAvailable(SDL3 stratus creact creact_stratus stagekit moviekit foliage luauflow)

get_target_property(_yoga_options yogacore COMPILE_OPTIONS)
list(TRANSFORM _yoga_options REPLACE "-fno-rtti" "-frtti")
set_target_properties(yogacore PROPERTIES COMPILE_OPTIONS "${_yoga_options}")
