#pragma once

#include "Interfaces/IJson.hpp"
#include "glad/glad.h"
#include <memory>
using json = nlohmann::json;

namespace Engine::Graphics
{
  enum TexFiltering { nearest, linear };

  NLOHMANN_JSON_SERIALIZE_ENUM(TexFiltering, {{TexFiltering::linear, "linear"},
                               {TexFiltering::nearest, "nearest"}})

  enum TexWrap { repeat, mirrored_repeat, clamp_to_edge, clamp_to_border };

  NLOHMANN_JSON_SERIALIZE_ENUM(TexWrap,
                               {{TexWrap::repeat, "repeat"},
                               {TexWrap::mirrored_repeat, "mirrored_repeat"},
                               {TexWrap::clamp_to_edge, "clamp_to_edge"},
                               {TexWrap::clamp_to_border, "clamp_to_border"}})

  struct TextureJson
  {
  public:
    TexFiltering filterType;
    TexWrap wrapS;
    TexWrap wrapT;
    std::string path;
    bool translucent;
    bool mipmap;
  };

  NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(TextureJson, filterType, wrapS, wrapT, path,
                                     translucent, mipmap);

  //!
  //! @brief Class used for managing textures
  //!
  class Texture : public IJson
  {
  public:
    json ToJson() const override;
    void FromJson(json& js) override;

    Texture()
    {
    };
    Texture(std::string json_path);
    //!
    //! @brief Cache implemented for textures
    //!
    //! @param[in] json_path path to the texture definition
    //! @param[in] fallback Id of the texture to use if the texture fails to load
    //! for any reason
    //! @returns Texture pointer
    //!
    static std::shared_ptr<Texture> Create(std::string json_path);
    static std::shared_ptr<Texture> CreateModel(std::string json_path);
    unsigned int texture = -1;

  private:
    std::string path;
    std::string texture_path;
    TexFiltering filterType = TexFiltering::linear;
    bool translucent = false;
    bool mipmap = true;
    TexWrap wrapS = TexWrap::repeat;
    TexWrap wrapT = TexWrap::repeat;
  };
} // namespace Engine::Graphics
