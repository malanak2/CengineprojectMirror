#pragma once

namespace Engine::Networking
{
  class NetworkSystem
  {
    void Init();

    void Terminate();

#ifdef NETWORKING
#define NETWORK_FUNC(f)
#else
#define NETWORK_FUNC(f)
#endif
  };
}
