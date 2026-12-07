#pragma once

#include "Graphics/Model.hpp"
#include "Interfaces/IComponent.hpp"
#include <string>

#include "ScriptSystem.hpp"

namespace Engine
{
  namespace Graphics
  {
    class [[=Attr::Script{}]] ComponentAnimator : public IComponent
    {
      REGISTER_CLASS(ComponentAnimator);

    public:
      json ToJson() const override;

      void FromJson(json& js) override;
      void Update() override;
      void EarlySetup() override;
      void LoadAnimationsFromModel(const std::string& modelPath,
                                   std::shared_ptr<Model> model);

      void SetAnimation(std::string name);
      void SetIsPlaying(bool state);
      bool GetIsPlaying() const;
      std::shared_ptr<Animator> GetAnimator();
      std::string GetCurrentAnimation();
      const std::vector<glm::mat4>& GetFinalBoneMatrices() const;

      void SetSockets(const std::vector<SocketAttachment>& newSockets);
      const std::vector<SocketAttachment>& GetSockets() const { return sockets; }
      void AddSocket(const SocketAttachment& socket);
      void RemoveSocket(size_t index);

      glm::mat4 GetBoneGlobalTransform(const std::string& boneName) const;
      glm::mat4 GetBoneWorldTransform(const std::string& boneName) const;
      std::vector<std::string> GetNodeNames() const;

      std::vector<SocketAttachment> sockets;
      std::map<std::string, std::shared_ptr<Animation>> animations;

      [[=Attr::Serialize{}]][[=Attr::Editor{}]] bool isPlaying = true;
      [[=Attr::Serialize{}]] std::string current_animation = "";


      void SetOnInterrupt(std::function<void()> func) { animator->SetOnInterrupt(func); }
      void SetOnFinish(std::function<void()> func) { animator->SetOnFinish(func); }

      void SetAnimationType(AnimType t) { animator->SetAnimationType(t); }

      static std::map<std::string, ComponentAnimator> cache;

      [[=Attr::Editor{}]][[=Attr::ReadOnly{}]] float* time;

    private:
      std::shared_ptr<Animator> animator = std::make_shared<Animator>(nullptr);
      std::vector<glm::mat4> m_DefaultBoneMatrices;
    };
  } // namespace Graphics
} // namespace Engine
