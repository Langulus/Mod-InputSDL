cmake_minimum_required(VERSION 3.30)
project(LangulusModInputSDL
    VERSION         1.0.0
    DESCRIPTION     "Langulus plug-in module for handling raw input using the SDL library"
    HOMEPAGE_URL    https://langulus.com
)

# Configure SDL library, it will be statically built inside this module			
# All we need is the input part! Chop chop chop.
set(SDL_DIRECTX OFF CACHE BOOL "" FORCE)
set(SDL_DISKAUDIO OFF CACHE BOOL "" FORCE)
set(SDL_DUMMYAUDIO OFF CACHE BOOL "" FORCE)
set(SDL_DUMMYCAMERA OFF CACHE BOOL "" FORCE)
set(SDL_DUMMYVIDEO OFF CACHE BOOL "" FORCE)
set(SDL_OFFSCREEN OFF CACHE BOOL "" FORCE)
set(SDL_OPENGL OFF CACHE BOOL "" FORCE)
set(SDL_OPENGLES OFF CACHE BOOL "" FORCE)
set(SDL_RENDER_D3D OFF CACHE BOOL "" FORCE)
set(SDL_RENDER_VULKAN OFF CACHE BOOL "" FORCE)
set(SDL_VULKAN OFF CACHE BOOL "" FORCE)
set(SDL_WASAPI OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_X11_XSCRNSAVER OFF CACHE BOOL "" FORCE)

fetch_external_module(
    SDL
    GIT_REPOSITORY  https://github.com/libsdl-org/SDL.git
    GIT_TAG         release-3.4.18
)

file(GLOB_RECURSE
    LANGULUS_MOD_INPUTSDL_SOURCES 
    LIST_DIRECTORIES FALSE CONFIGURE_DEPENDS
    source/*.cpp
)

# Build the module                                                              
add_langulus_mod(LangulusModInputSDL ${LANGULUS_MOD_INPUTSDL_SOURCES})
add_library(LangulusWindowCommands INTERFACE)
target_include_directories(LangulusWindowCommands INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")

target_link_libraries(LangulusModInputSDL PRIVATE SDL3-static LangulusWindowCommands)

if(LANGULUS_OPTION_TESTING)
	enable_testing()
    add_subdirectory(test)
endif()

add_subdirectory(demo)
