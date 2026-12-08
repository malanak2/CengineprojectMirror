#pragma once
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace Editor
{
  class RecentProjects
  {
  public:
    struct Entry
    {
      std::string name;
      std::string path;
    };

    static constexpr size_t kMax = 15;

    static inline int revision = 0;

    static std::filesystem::path File()
    {
      return ConfigDir() / "recent_projects.json";
    }

    static std::vector<Entry> Load()
    {
      std::vector<Entry> out;
      try
      {
        std::ifstream f(File());
        if (!f) return out;
        auto js = nlohmann::json::parse(f);
        for (auto& e : js.value("projects", nlohmann::json::array()))
          out.push_back({e.value("name", ""), e.value("path", "")});
      }
      catch (...)
      {
        out.clear();
      }
      return out;
    }

    static void Add(const std::string& name, const std::string& projectFile)
    {
      auto path = Normalize(projectFile);
      auto list = Load();
      std::erase_if(list, [&](const Entry& e) { return e.path == path; });
      list.insert(list.begin(), {name, path});
      if (list.size() > kMax) list.resize(kMax);
      Save(list);
    }

    static void Remove(const std::string& projectFile)
    {
      auto path = Normalize(projectFile);
      auto list = Load();
      std::erase_if(list, [&](const Entry& e) { return e.path == path; });
      Save(list);
    }

  private:
    static std::string Normalize(const std::string& p)
    {
      std::error_code ec;
      auto c = std::filesystem::weakly_canonical(p, ec);
      return (ec ? std::filesystem::absolute(p) : c).generic_string();
    }

    static std::filesystem::path ConfigDir()
    {
      const char* base = nullptr;
#ifdef _WIN32
      base = std::getenv("APPDATA");
#else
      base = std::getenv("XDG_CONFIG_HOME");
#endif
      std::filesystem::path dir;
      if (base && *base)
        dir = base;
      else if (const char* home = std::getenv("HOME"); home && *home)
        dir = std::filesystem::path(home) / ".config";
      else
        dir = std::filesystem::current_path();
      return dir / "cengine";
    }

    static void Save(const std::vector<Entry>& list)
    {
      nlohmann::json arr = nlohmann::json::array();
      for (auto& e : list) arr.push_back({{"name", e.name}, {"path", e.path}});
      std::error_code ec;
      std::filesystem::create_directories(File().parent_path(), ec);
      std::ofstream f(File(), std::ios::trunc);
      if (f) f << nlohmann::json{{"projects", arr}}.dump(2);
      ++revision;
    }
  };
} // namespace Editor
