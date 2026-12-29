cmake_minimum_required(VERSION 4.2)
if (WIN32)
  add_compile_options("-fmacro-prefix-map=${CMAKE_SOURCE_DIR}/=")
  set(CMAKE_TOOLCHAIN_FILE "C:\\Users\\malan\\Documents\\vcpkg\\scripts\\buildsystems\\vcpkg.cmake" CACHE STRING "")
  set(VCPKG_TARGET_TRIPLET "x64-mingw-dynamic")
  set(VCPKG_APPLOCAL_DEPS ON)

  list(APPEND CMAKE_IGNORE_PATH "C:/msys64")
endif ()
project(cengine)
include(FetchContent)
set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (NOT TARGET Tracy::TracyClient)
  set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
  set(TRACY_STATIC OFF CACHE BOOL "" FORCE)
  set(TRACY_ENABLE ON CACHE BOOL "" FORCE)
  set(TRACY_ON_DEMAND ON CACHE BOOL "" FORCE)
  set(TRACY_CALLSTACK 16)
  if (NOT WIN32)
    set(TRACY_LIBUNWIND_BACKTRACE ON)
  endif ()
  FetchContent_Declare(tracy GIT_REPOSITORY https://github.com/wolfpld/tracy.git
          GIT_TAG v0.15.0 GIT_SHALLOW TRUE GIT_SUBMODULES "")
  FetchContent_MakeAvailable(tracy)
endif ()

find_package(spdlog CONFIG REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(OpenGL REQUIRED)
find_package(PkgConfig REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(assimp REQUIRED)
find_package(Freetype REQUIRED)

find_package(FFMPEG QUIET)
if (FFMPEG_FOUND)
  add_library(ffmpeg_deps INTERFACE)
  target_include_directories(ffmpeg_deps INTERFACE ${FFMPEG_INCLUDE_DIRS})
  target_link_directories(ffmpeg_deps INTERFACE ${FFMPEG_LIBRARY_DIRS})
  target_link_libraries(ffmpeg_deps INTERFACE ${FFMPEG_LIBRARIES})
  set(FFMPEG_TARGET ffmpeg_deps)
else ()
  pkg_check_modules(FFMPEG REQUIRED IMPORTED_TARGET
          libavformat libavcodec libavutil libswscale libswresample)
  set(FFMPEG_TARGET PkgConfig::FFMPEG)
endif ()
FetchContent_Declare(
        inipp
        GIT_REPOSITORY https://github.com/Rookfighter/inifile-cpp.git
        GIT_TAG 7e49789411beba98ca2c98940c40f7ca7e4b23b5
        GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(inipp)

include(${CMAKE_CURRENT_LIST_DIR}/../cmake/ScriptHeaders.cmake)
generate_script_header(${CMAKE_CURRENT_BINARY_DIR}/Generated/EngineScripts.hpp
        DIRS ${CMAKE_CURRENT_SOURCE_DIR})

add_library(cengine SHARED Engine.hpp Engine.cpp
        Object.cpp
        Object.hpp
        Interfaces/IJson.hpp
        Interfaces/IComponent.cpp
        Interfaces/IComponent.hpp
        Graphics/Components/CameraComponent.cpp
        Graphics/Components/CameraComponent.hpp
        Graphics/Graphics.cpp
        Graphics/Graphics.hpp
        Graphics/Program.cpp
        Graphics/Program.hpp
        Graphics/Shader.cpp
        Graphics/Shader.hpp
        Graphics/Material.cpp
        Graphics/Material.hpp
        Graphics/Texture.cpp
        Graphics/Texture.hpp
        Graphics/Components/ComponentRenderable.hpp
        Graphics/Components/ComponentRenderable.cpp
        Graphics/Components/ComponentAnimator.cpp
        Graphics/Components/ComponentAnimator.hpp
        Graphics/Components/ComponentSocket.cpp
        Graphics/Components/ComponentSocket.hpp
        Components/InvalidComponent.cpp
        Components/InvalidComponent.cpp
        Config/Config.cpp
        Config/Config.hpp
        External/glad/src/glad.c
        External/glad/include/KHR/khrplatform.h
        External/glad/include/glad/glad.h
        Components/TestComponent.cpp
        Components/TestComponent.hpp
        Scene.cpp
        Scene.hpp
        Graphics/Interfaces/IUniform.hpp
        Graphics/Interfaces/IUniform.cpp
        Graphics/Uniforms/UniformFloatVector.cpp
        Graphics/Uniforms/UniformFloatVector.hpp
        ScriptSystem.hpp
        ScriptSystem.cpp
        Interfaces/IIdentifiable.hpp
        Graphics/Model.hpp
        Graphics/Model.cpp
        InputSystem.hpp
        InputSystem.cpp
        Physics/PhysicsSystem.cpp
        Physics/Components/ComponentPhysics.cpp
        Physics/Components/ComponentBoundingBox.cpp
        Physics/Ray.cpp
        Physics/Plane.cpp
        Physics/Components/ComponentPhysics.hpp
        JsonFileBase.hpp
        Physics/Components/ComponentBoundingBox.hpp
        Components/InvalidComponent.hpp
        Physics/Line.hpp
        Physics/PhysicsSystem.hpp
        Physics/Plane.hpp
        Physics/Ray.hpp
        ScriptRegistry.cpp
        Sound/SoundSystem.hpp
        Sound/SoundSystem.cpp
        External/miniaudio/miniaudio.c
        Graphics/VideoPlayer.cpp
        Graphics/VideoPlayer.hpp
        Graphics/Components/ComponentVideoPlayer.cpp
        Graphics/Components/ComponentVideoPlayer.hpp
        Networking/NetworkSystem.cpp
        Graphics/TextTextureProvider.cpp
        Graphics/TextTextureProvider.hpp
        Graphics/Components/ComponentTextRenderer.hpp
        Graphics/Components/ComponentTextRenderer.cpp
)

target_include_directories(cengine PUBLIC External/glad/include)
target_include_directories(cengine PUBLIC External/ffmpeg)
target_include_directories(cengine PUBLIC .)
target_include_directories(cengine PUBLIC ${CMAKE_CURRENT_BINARY_DIR}/Generated)
if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  target_compile_options(cengine PUBLIC -freflection)
  target_compile_options(cengine PUBLIC -fpermissive)
  target_link_libraries(cengine PUBLIC stdc++exp)
endif ()
add_subdirectory(Util)

if (DEBUG)
  target_compile_definitions(cengine PUBLIC SPDLOG_ACTIVE_LEVEL=SPDLOG_LEVEL_DEBUG)
endif ()

set_target_properties(cengine PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
target_link_libraries(cengine PUBLIC cengineutil spdlog::spdlog)
target_link_libraries(cengine PUBLIC glfw inicpp::inicpp cengineutil OpenGL::GL nlohmann_json::nlohmann_json glm::glm assimp::assimp Freetype::Freetype)
target_link_libraries(cengine PRIVATE ${FFMPEG_TARGET})
if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  target_link_libraries(cengine PUBLIC stdc++exp)
endif ()
target_link_libraries(cengine PUBLIC Tracy::TracyClient)
