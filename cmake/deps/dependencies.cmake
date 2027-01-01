include(FetchContent)

set(CMAKE_FIND_PACKAGE_TARGETS_GLOBAL ON)

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(SDL3
    URL https://github.com/libsdl-org/SDL/archive/refs/tags/release-3.4.22.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP OFF SYSTEM)

FetchContent_Declare(stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG 21866938dc8288aec83f31bb02e655a0d3847cd7
    SYSTEM)

set(CREACT_BACKEND_OPENGL OFF CACHE BOOL "" FORCE)
set(CREACT_BACKEND_SDL3GPU OFF CACHE BOOL "" FORCE)
set(CREACT_BUILD_TESTS OFF CACHE BOOL "" FORCE)
file(SHA256 "${CMAKE_CURRENT_LIST_DIR}/../creact/patch_creact.cmake" _creact_patch)
FetchContent_Declare(creact
    URL https://github.com/getcreact/Creact/archive/5b950112028293d480e873e149f19b26afb61f7f.tar.gz
    PATCH_COMMAND "${CMAKE_COMMAND}" "-D_patch=${_creact_patch}"
        -P "${CMAKE_CURRENT_LIST_DIR}/../creact/patch_creact.cmake"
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
    GIT_TAG 4526942927f25b29dde30c85754340eb2d1a61d9)

FetchContent_Declare(moviekit
    GIT_REPOSITORY https://git.gert.me/guffelman/moviekit.git
    GIT_TAG f2d22bb7d28c62983cc8a8de9ccb86ee195080f1)

FetchContent_Declare(foliage
    GIT_REPOSITORY https://git.gert.me/guffelman/foliage.git
    GIT_TAG 811eb6953cc25899ff5bd51e6e89dc3816464618
    SOURCE_SUBDIR scripts)

FetchContent_Declare(luauflow
    GIT_REPOSITORY https://git.gert.me/guffelman/luauflow.git
    GIT_TAG 4cfa4424d298f5883ca09cab708da9d13a9c1037)

FetchContent_MakeAvailable(SDL3 stratus creact creact_stratus stagekit moviekit foliage luauflow)

get_target_property(_yoga_options yogacore COMPILE_OPTIONS)
list(TRANSFORM _yoga_options REPLACE "-fno-rtti" "-frtti")
set_target_properties(yogacore PROPERTIES COMPILE_OPTIONS "${_yoga_options}")
