#pragma once

#include <imgui.h>
#include <string>

#include <filesystem>
#include <vector>

#include "Editor.hpp"
#include "RecentProjects.hpp"
#include "ImGui/Window.hpp"

namespace Editor
{
  class WindowLauncher : public Window
  {
  public:
    std::string GetName() override { return "Launcher"; }

  protected:
    void draw() override
    {
      if (seenRevision != RecentProjects::revision)
      {
        recents = RecentProjects::Load();
        seenRevision = RecentProjects::revision;
      }

      std::string toOpen, toRemove;
      bool create = false;

      ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
      ImGui::SetNextWindowSize(ImVec2(620, 0), ImGuiCond_Appearing);
      ImGui::Begin("cengine - Select project", nullptr, ImGuiWindowFlags_NoCollapse);

      ImGui::SeparatorText("Recent projects");
      if (recents.empty())
        ImGui::TextDisabled("No recent projects yet");
      for (size_t i = 0; i < recents.size(); ++i)
      {
        const auto& r = recents[i];
        std::error_code ec;
        const bool exists = std::filesystem::exists(r.path, ec);
        ImGui::PushID(static_cast<int>(i));
        ImGui::BeginDisabled(!exists);
        if (ImGui::Button("Open")) toOpen = r.path;
        ImGui::EndDisabled();
        ImGui::SameLine();
        if (ImGui::Button("X")) toRemove = r.path;
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Remove from list (does not delete files)");
        ImGui::SameLine();
        ImGui::BeginGroup();
        ImGui::TextUnformatted(r.name.empty() ? "(unnamed)" : r.name.c_str());
        ImGui::TextDisabled("%s%s", r.path.c_str(), exists ? "" : "  (missing)");
        ImGui::EndGroup();
        ImGui::PopID();
      }

      ImGui::SeparatorText("Open project");
      ImGui::InputText("project.json or folder", openPath, sizeof openPath);
      if (ImGui::Button("Open")) toOpen = openPath;

      ImGui::SeparatorText("New project");
      ImGui::InputText("Name", name, sizeof name);
      ImGui::InputText("Parent folder", parent, sizeof parent);
      if (ImGui::Button("Create")) create = true;

      if (!status.empty())
        ImGui::TextColored(ImVec4(1, 0.4f, 0.4f, 1), "%s", status.c_str());
      ImGui::End();

      if (!toRemove.empty()) RecentProjects::Remove(toRemove);
      if (!toOpen.empty())
      {
        std::error_code ec;
        std::filesystem::path p(toOpen);
        if (std::filesystem::is_directory(p, ec)) p /= Project::kProjectFile;
        status = Editor::Load(p.string()) ? "" : "Failed to open " + p.string() + " - see log for details";
      }
      if (create)
      {
        auto b = Editor::NewProject(name, parent);
        if (!b)
        {
          SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER, "Failed to create scene");
        }
        else
        {
          SPDLOG_LOGGER_INFO(ENGINE_UTIL_LOGGER, "Created scene {}", name);
        }
        status = b ? "" : "Failed to create project - see log for details";
      }
    }

  private:
    char name[128] = "my_project";
    char parent[512] = "";
    char openPath[512] = "";
    std::string status;
    std::vector<RecentProjects::Entry> recents;
    int seenRevision = -1;
  };

  class WindowProject : public Window
  {
  public:
    std::string GetName() override { return "Project"; }

  protected:
    void draw() override
    {
      auto ed = Editor::instance;
      if (!ed || !ed->project) return;
      auto& p = *ed->project;
      const bool building = Editor::IsBuilding();

      ImGui::Begin("Project");
      ImGui::Text("%s  (%s)", p.project_info.name.c_str(), p.project_info.version.c_str());
      ImGui::TextDisabled("%s", p.Root().string().c_str());

      ImGui::BeginDisabled(building);
      bool build = ImGui::Button("Build");
      ImGui::SameLine();
      bool close = ImGui::Button("Close project");
      ImGui::EndDisabled();

      if (building)
        ImGui::Text("Building...");
      else if (p.last_build.build_time != 0)
        ImGui::TextColored(p.last_build.success ? ImVec4(0.4f, 1, 0.4f, 1) : ImVec4(1, 0.4f, 0.4f, 1),
                           p.last_build.success ? "Last build succeeded" : "Last build FAILED");

      if (!building && !ed->build_output.empty())
      {
        ImGui::BeginChild("buildlog", ImVec2(0, 0), ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar);
        ImGui::TextUnformatted(ed->build_output.c_str());
        ImGui::EndChild();
      }
      ImGui::End();

      if (build) Editor::BuildProject();
      if (close) Editor::Unload();
    }
  };
} // namespace Editor
