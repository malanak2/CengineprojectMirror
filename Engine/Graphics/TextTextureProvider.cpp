#include "TextTextureProvider.hpp"

#include "Config/Config.hpp"
#include "Util/EnumToString.hpp"
#include "Util/FileUtil.hpp"
#include "Util/LoggerUtil.hpp"
#include "glad/glad.h"

#include <spdlog/spdlog.h>


using namespace Engine::Graphics;


std::shared_ptr<Font> Font::New(std::string path, unsigned int font_size) {
  auto ret = std::make_shared<Font>();
  FT_Face face;
  auto default_font_path = FileUtil::sanitizePath(path);
  if (FT_New_Face(*TextTextureProvider::GetLibrary().get(), default_font_path.c_str(), 0, &face))
  {
    SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER,  "Could not load font {}", default_font_path);
    return nullptr;
  }
  FT_Set_Pixel_Sizes(face, 0, font_size);
  SPDLOG_LOGGER_DEBUG(ENGINE_UTIL_LOGGER, "Loaded font {} from {}", face->family_name, path);

  glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // disable byte-alignment restriction

  for (unsigned char c = 0; c < 128; c++)
  {
    // load character glyph
    if (FT_Load_Char(face, c, FT_LOAD_RENDER))
    {
      SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER, "Failed to load Glyph {} ({})", c, static_cast<char>(c));
      continue;
    }
    // generate texture
    unsigned int texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RED,
        face->glyph->bitmap.width,
        face->glyph->bitmap.rows,
        0,
        GL_RED,
        GL_UNSIGNED_BYTE,
        face->glyph->bitmap.buffer
    );
    // set texture options
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    const FT_Bitmap& bmp = face->glyph->bitmap;
    std::vector<unsigned char> pixels(bmp.width * bmp.rows);
    for (unsigned int row = 0; row < bmp.rows; ++row) {
      std::memcpy(
          pixels.data() + row * bmp.width,
          bmp.buffer + row * bmp.pitch,
          bmp.width
      );
    }
    // now store character for later use
    auto character = std::make_shared<Character>(Character{
      .TextureID = texture,
      .Pixels = std::move(pixels),
      .Size = glm::ivec2(face->glyph->bitmap.width,
                           face->glyph->bitmap.rows),
      .Bearing = glm::ivec2(face->glyph->bitmap_left,
                              face->glyph->bitmap_top),
      .Advance = static_cast<unsigned int>(face->glyph->advance.x),
    });
    ret->Characters.insert(std::pair<char, std::shared_ptr<Character>>(c, character));
  }
  ret->name = face->family_name;
  SPDLOG_LOGGER_DEBUG(ENGINE_UTIL_LOGGER, "Loaded {} chars for font {}", ret->Characters.size(), face->family_name);
  FT_Done_Face(face);
  return ret;
}

std::shared_ptr<Character> Font::GetCharacter(char ch) {
  return Characters[ch];
}
Font::~Font() {
  SPDLOG_LOGGER_DEBUG(ENGINE_UTIL_LOGGER, "Unloading font {}", name);
  for (auto [ch, tex] : Characters) {
    glDeleteTextures(1, static_cast<GLuint *>(&tex->TextureID));
  }
  Characters.clear();
}
void TextTexture::UpdateText(const std::string text, std::string font_path) {
  if (loaded) {
    glDeleteTextures(1, &id);
    loaded = false;
  }
  if (text.empty()) {
    width = 0;
    height = 0;
    return;
  }
  // Only reload the font if it changed
  if (font_path != this->font_path) {
    // Never returns nullptr
    this->font = TextTextureProvider::GetFont(font_path);
  }
  width = 0;
  int max_ascent = 0;
  int max_descent = 0;

  std::vector<std::shared_ptr<Character>> chars;
  chars.reserve(text.size());

  for (char c : text) {
    auto symbol = font->GetCharacter(c);
    chars.push_back(symbol);

    int ascent = symbol->Bearing.y;
    int descent = symbol->Size.y - symbol->Bearing.y;

    if (ascent > max_ascent)
      max_ascent = ascent;
    if (descent > max_descent)
      max_descent = descent;

    // FreeType advance.x is in 1/64 pixels
    width += (symbol->Advance >> 6);
  }

  height = max_ascent + max_descent;

  std::vector<unsigned char> buffer(width * height, 0);

  int pen_x = 0;

  for (const auto& symbol : chars) {
    int dest_x = pen_x + symbol->Bearing.x;
    int dest_y = max_ascent - symbol->Bearing.y;

    for (int row = 0; row < symbol->Size.y; ++row) {
      for (int col = 0; col < symbol->Size.x; ++col) {
        int target_x = dest_x + col;
        int target_y = dest_y + row;

        if (target_x < 0 || target_x >= width || target_y < 0 || target_y >= height) {
          continue;
        }
        unsigned char src_pixel = symbol->Pixels[row * symbol->Size.x + col];

        unsigned char& dst_pixel = buffer[target_y * width + target_x];
        dst_pixel = std::max(dst_pixel, src_pixel);
      }
    }
    // Advance cursor to the next character position (1/64 px -> px)
    pen_x += (symbol->Advance >> 6);
  }
  // Upload texture
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // disable byte-alignment restriction

  // generate texture
  glGenTextures(1, &id);
  glBindTexture(GL_TEXTURE_2D, id);
  glTexImage2D(
      GL_TEXTURE_2D,
      0,
      GL_RED,
      width,
      height,
      0,
      GL_RED,
      GL_UNSIGNED_BYTE,
      &buffer[0]
  );
  // set texture options
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  loaded = true;
}
unsigned int TextTexture::GetTextureID() {
  if (!loaded)
    return Engine::Graphics::Main::FallbackTexture->texture;
  return id;
}
unsigned int TextTexture::GetWidth() const { return width; }
unsigned int TextTexture::GetHeight() const { return height; }

void TextTextureProvider::Init(const std::shared_ptr<Config>& config) {
  if (instance != nullptr) {
    SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER, "Tried to reinitialize TextTextureProvider when it is already initialized.");
    return;
  }
  instance = std::make_shared<TextTextureProvider>();
  instance->ft = std::make_unique<FT_Library>();
  if (FT_Init_FreeType(instance->ft.get()))
  {
    SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER,  "Could not init FreeType Library");
    return;
  }
  auto defFont = Font::New(config->text->defaultFont, config->text->defaultFontSize);
  if (defFont == nullptr) {
    return;
  }
  instance->default_font = config->text->defaultFont;
  instance->fonts.insert(std::make_pair<>(config->text->defaultFont, defFont));
}

void TextTextureProvider::Terminate() {
  instance->fonts.clear();
  FT_Done_FreeType(*instance->GetLibrary().get());
}


std::shared_ptr<TextTexture>
TextTextureProvider::GetTextTexture(const std::string &text, std::string font_path) {

  if (font_path.empty()) {
    font_path = instance->default_font;
  }
  auto tex = std::make_shared<TextTexture>(text, font_path);
  return tex;
}
std::shared_ptr<FT_Library> TextTextureProvider::GetLibrary() {
  return instance->ft;
}
std::shared_ptr<Font> TextTextureProvider::GetFont(std::string path) {
  if (instance->fonts.contains(path))
    return instance->fonts[path];
  auto f = Font::New(path);
  // Set to an already loaded font if failed (fallback)
  if (f == nullptr) {
    f = instance->fonts.at(instance->default_font);
  }
  // Cache - idk if I should cache it, I do here but there are use cases where
  // you maybe could want to retry... TODO: Perhaps add a way to reload fonts
  // later.
  instance->fonts.insert(std::make_pair<>(path, f));
  return f;
}

std::shared_ptr<TextTextureProvider> TextTextureProvider::instance = nullptr;
