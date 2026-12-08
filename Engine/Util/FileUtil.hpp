#pragma once

#include <memory>
#include <string>
#include <vector>

class FileUtil
{
public:
  class ImageFile
  {
  public:
    int width, height, nrChannels;
    unsigned char* data;
    ~ImageFile();
  };

  static int ReadFileAbsolute(std::string path, std::string* result);
  static int ReadFile(std::string path, std::string* result);
  static int SaveFile(std::string path, std::string* content);
  static int LoadBinary(std::string path, std::vector<unsigned char>* res);
  static bool FolderExists(std::string path);
  static std::shared_ptr<ImageFile> LoadImage(std::string path);

  static std::string sanitizePath(std::string path);

  static std::string project_path;
};
