#pragma once
#include "Graphics/Texture.hpp"
#include "Interfaces/IUniform.hpp"
#include "Shader.hpp"
#include "glm/glm.hpp" // IWYU pragma: keep
#include <memory>
#include <vector>

namespace Engine::Graphics
{
  struct UniformJson;
  using json = nlohmann::json;

  //!
  //! @brief Class for handling opengl Programs
  //!
  class Program
  {
  public:
    unsigned int id = 0;
    bool isValid = false;
    Program(std::vector<UniformJson> uniforms,
            std::vector<std::shared_ptr<Shader>> shaders, std::string texpath,
            bool uses_camera = false);
    ~Program();
    void SetUniform(const std::string& uniform, float value, bool camera);
    void SetUniform(const std::string& uniform, int value, bool camera);
    void SetUniform(const std::string& uniform, float v1, float v2, float v3,
                    float v4, bool camera);
    void SetUniform(const std::string& uniform, std::vector<float> values,
                    bool camera);
    void SetUniform(const std::string& uniform, glm::mat4 mat, bool camera);

    void BindTexture2D(const Texture& tex);

    //!
    //! @uniforms Maps the name of uniform to the uniform itself
    //!
    std::map<std::string, std::shared_ptr<IUniform>> uniforms = {};
    std::map<int, std::string> uniforms_info = {};
    bool _uses_camera = false;

    unsigned int GetUniformOffset(const std::string& uniform, bool camera);
    void Setup();
    std::shared_ptr<Texture> tex = nullptr;
    unsigned int GetUBO() const { return ubo; }
    unsigned int GetUBOSize() const { return uboSize; }

  private:
    unsigned int ubo = 0;
    unsigned int uboSize = 0;
  };
} // namespace Engine::Graphics
