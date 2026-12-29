#pragma once
#include <memory>

#include <ft2build.h>
#include FT_FREETYPE_H
#include "Config/Config.hpp"
#include "Graphics.hpp"
#include "glad/glad.h"

#include <algorithm>
#include <glm/vec2.hpp>
#include <map>
#include <vector>
namespace Engine::Graphics {
// Done with https://learnopengl.com/In-Practice/Text-Rendering

struct Character {
  unsigned int TextureID;  // ID handle of the glyph texture
  std::vector<unsigned char> Pixels;             // Bitmap
  glm::ivec2   Size;       // Size of glyph
  glm::ivec2   Bearing;    // Offset from baseline to left/top of glyph
  unsigned int Advance;    // Offset to advance to next glyph
};

struct Font {
public:
  static std::shared_ptr<Font> New(std::string path, unsigned int font_size = 48);
  std::shared_ptr<Character> GetCharacter(char ch);
  //!
  //! @brief Unloads all the textures and clears the characters
  //!
  ~Font();
  std::string name;
private:
  std::map<char, std::shared_ptr<Character>> Characters;
};

class TextTexture {
public:
  TextTexture(std::string text, std::string font_path) {
    UpdateText(text, font_path);
  };
  virtual void UpdateText(const std::string text, std::string font_path = "");
  virtual unsigned int GetTextureID();
  ~TextTexture() {
    if (loaded) {
      glDeleteTextures(1, &id);
    }
  }
  unsigned int GetWidth() const;
  unsigned int GetHeight() const;

private:
  unsigned int id = 0;
  bool loaded = false;
  unsigned int width;
  unsigned int height;
  std::string font_path = "";
  std::shared_ptr<Font> font;
};

class TextTextureProvider {
public:
  static void Init(const std::shared_ptr<Config>& config);
  static void Terminate();

  //!
  //! @brief Get a modifiable text texture. The point of this is to have one object - no need to constantly switch which texture pointer to use (ie score)
  //!
  //! @param text The initial text
  //! @param font_path The font to use. If left empty uses the default font
  //! @return TextTexture shared ptr
  static std::shared_ptr<TextTexture> GetTextTexture(const std::string& text, std::string font_path = "");
  //!
  //! @return Returns the pointer to FT_Library
  static std::shared_ptr<FT_Library> GetLibrary();
  //!
  //! @brief Returns the font if loaded, if load fails returns default font. Should not ever return nullptr
  //!
  //! @param path
  //! @return
  static std::shared_ptr<Font> GetFont(std::string path);

private:
  std::shared_ptr<FT_Library> ft;
  std::map<std::string, std::shared_ptr<Font>> fonts = {};
  std::string default_font;
  static std::shared_ptr<TextTextureProvider> instance;
};
}
