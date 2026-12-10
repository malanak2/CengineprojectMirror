#include "ScriptHotReload.hpp"

#include <set>

#include "Components/ComponentUserScene.hpp"
#include "Util/LoggerUtil.hpp"

namespace fs = std::filesystem;
using namespace std::chrono_literals;

std::shared_ptr<Editor::ScriptHotReload> Editor::ScriptHotReload::instance = nullptr;

namespace
{
#ifdef _WIN32
  constexpr const char* kModuleExt = ".dll";
#else
  constexpr const char* kModuleExt = ".so";
#endif
  constexpr auto kPollInterval = 250ms;
  constexpr auto kDebounce = 300ms; // wait for the editor/IDE to finish saving
}

bool Editor::ScriptHotReload::Init(fs::path sourceDir, fs::path moduleDir, BuildFn build)
{
  if (instance != nullptr)
    return false;
  instance = std::make_shared<ScriptHotReload>();
  instance->sourceDir = std::move(sourceDir);
  instance->moduleDir = std::move(moduleDir);
  instance->builder = std::move(build);
  instance->known = instance->ScanSources();
  instance->sourcesDirty = true; // build once on start; cmake no-ops if everything is up to date
  instance->lastChange = std::chrono::steady_clock::now() - kDebounce;
  return true;
}

void Editor::ScriptHotReload::LoadExisting(ComponentUserScene& scene)
{
  if (!instance) return;
  instance->ApplyModules(scene);
}

bool Editor::ScriptHotReload::IsBuilding() { return instance && instance->building; }

Editor::ScriptHotReload::Snapshot Editor::ScriptHotReload::ScanSources() const
{
  Snapshot snap;
  std::error_code ec;
  if (!fs::exists(sourceDir, ec)) return snap;

  for (fs::recursive_directory_iterator it(sourceDir, fs::directory_options::skip_permission_denied, ec), end;
       !ec && it != end; it.increment(ec))
  {
    std::error_code fec;
    if (!it->is_regular_file(fec)) continue;
    const auto ext = it->path().extension().string();
    if (ext != ".cpp" && ext != ".hpp" && ext != ".h" && ext != ".inl") continue;
    FileStamp st;
    st.time = fs::last_write_time(it->path(), fec);
    st.size = it->file_size(fec);
    if (!fec) snap[it->path()] = st;
  }
  return snap;
}

void Editor::ScriptHotReload::StartBuild()
{
  building = true;
  SPDLOG_LOGGER_INFO(ENGINE_UTIL_LOGGER, "Script sources changed - building modules...");
  buildFuture = std::async(std::launch::async, [fn = builder]
  {
    BuildResult r;
    r.ok = fn ? fn(&r.output) : false;
    return r;
  });
}

void Editor::ScriptHotReload::Tick(ComponentUserScene& scene)
{
  if (!instance) return;
  auto& s = *instance;
  const auto now = std::chrono::steady_clock::now();

  if (s.building && s.buildFuture.wait_for(0s) == std::future_status::ready)
  {
    BuildResult r = s.buildFuture.get();
    s.building = false;
    if (r.ok)
    {
      SPDLOG_LOGGER_INFO(ENGINE_UTIL_LOGGER, "Script build finished");
      s.applyPending = true;
    }
    else
    {
      SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Script build FAILED:\n{}", r.output);
    }
  }

  // 2. Poll the sources
  if (now - s.lastPoll >= kPollInterval)
  {
    s.lastPoll = now;
    auto snap = s.ScanSources();
    if (snap != s.known)
    {
      s.known = std::move(snap);
      s.lastChange = now;
      s.sourcesDirty = true;
    }
  }

  // 3. Debounced build start (changes during a build trigger another one afterwards)
  if (!s.building && s.sourcesDirty && now - s.lastChange >= kDebounce)
  {
    s.sourcesDirty = false;
    s.StartBuild();
  }

  // 4. Swap modules on the main thread - never while the scene is playing
  if (s.applyPending && !s.building && !scene.isPlaying)
  {
    if (s.ApplyModules(scene))
      s.applyPending = false;
  }
}

bool Editor::ScriptHotReload::ApplyModules(ComponentUserScene& scene)
{
  if (scene.isPlaying) return false;

  std::error_code ec;
  std::vector<fs::path> toLoad;
  std::vector<fs::path> toUnload;
  std::set<fs::path> present;

  if (fs::exists(moduleDir, ec))
  {
    for (fs::recursive_directory_iterator it(moduleDir, ec), end; !ec && it != end; it.increment(ec))
    {
      std::error_code fec;
      if (!it->is_regular_file(fec) || it->path().extension() != kModuleExt) continue;
      present.insert(it->path());
      auto m = modules.find(it->path());
      if (m == modules.end() || m->second->stamp != fs::last_write_time(it->path(), fec))
        toLoad.push_back(it->path());
    }
  }
  for (auto& [p, m] : modules)
    if (!present.contains(p)) toUnload.push_back(p);

  if (toLoad.empty() && toUnload.empty()) return true;

  SPDLOG_LOGGER_INFO(ENGINE_UTIL_LOGGER, "Hot reload: {} module(s) to (re)load, {} to unload", toLoad.size(),
                     toUnload.size());

  // All instances whose vtables live in a module have to be gone before dlclose
  scene.HotUnload();

  for (auto& p : toUnload)
    modules.erase(p); // ~HotScript -> Unload

  for (auto& p : toLoad)
  {
    modules.erase(p); // unload the old copy first: the same type can't be registered twice
    auto m = std::make_unique<HotScript>();
    m->path = p;
    if (!m->Load())
    {
      SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Failed to load module {}", p.generic_string());
      continue;
    }
    modules.emplace(p, std::move(m));
  }

  scene.HotRestore();
  return true;
}

void Editor::ScriptHotReload::Terminate()
{
  if (!instance) return;
  if (instance->building) instance->buildFuture.wait();
  instance->modules.clear(); // unloads every module
  instance = nullptr;
}