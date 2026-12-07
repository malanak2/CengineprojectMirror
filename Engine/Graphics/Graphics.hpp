//
// Created by malan on 20.04.2026.
//
#pragma once
#include "../Config/Config.hpp"
#include "Material.hpp"
#include "Object.hpp"
#include "Shader.hpp"
#include "Util/LoggerUtil.hpp"
#include "glad/glad.h"
#include <GLFW/glfw3.h>
#include <chrono>
#include <memory>
#include <string>
#include <unordered_map>

namespace Engine::Graphics
{
  class Texture;
#ifdef DEBUG
#define CHECK_GL_ERROR()                                                       \
  {                                                                            \
    GLenum err;                                                                \
    while ((err = glGetError()) != GL_NO_ERROR) {                              \
      SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "OpenGL Error: {}", err);        \
    }                                                                          \
  }
#else
#define CHECK_GL_ERROR()
#endif
  //!
  //! @brief Main Graphics
  //!
  class Main
  {
  public:
    static std::shared_ptr<Main> instance;
    static int Init(const std::shared_ptr<Config>& config);
    static int
    Tick(std::chrono::duration<float, std::chrono::seconds::period> dur_other,
         std::chrono::duration<float, std::chrono::seconds::period> dur_graphics);
    void Terminate();
    // Caches
    static std::unordered_map<std::string, std::shared_ptr<Shader>> vertexShaders;
    static std::unordered_map<std::string, std::shared_ptr<Shader>>
    fragmentShaders;
    static std::unordered_map<std::string, std::shared_ptr<Material>> materials;
    static std::unordered_map<std::string, std::shared_ptr<Texture>> textures;

    // Inputs
    static void SetKeyCallback(const int key,
                               std::function<void(int action, int mods)> action);
    static void keyCallback(GLFWwindow* window, int key, int scancode, int action,
                            int mods);

    static std::shared_ptr<Texture> FallbackTexture;

    std::map<int, std::vector<std::function<void(int, int)>>> keyMap = {};
    std::shared_ptr<std::vector<std::function<void()>>> init =
      std::make_shared<std::vector<std::function<void()>>>();
    std::shared_ptr<std::vector<std::function<void()>>> terminate =
      std::make_shared<std::vector<std::function<void()>>>();
    std::shared_ptr<std::vector<std::function<void()>>> preRender =
      std::make_shared<std::vector<std::function<void()>>>();
    std::shared_ptr<std::vector<std::function<void()>>> postRender =
      std::make_shared<std::vector<std::function<void()>>>();

    GLFWwindow* window = nullptr;

    std::unique_ptr<Engine::Object> camera = nullptr;
    static std::shared_ptr<Material> debugMaterial;
    static unsigned int debugUBO;
    static unsigned int debugVBO;
    static unsigned int debugEBO;
    static void ReleaseDebugResources();

  private:
    std::shared_ptr<Config> config = nullptr;
    static void RenderBBOS();
  };
}; // namespace Engine::Graphics
