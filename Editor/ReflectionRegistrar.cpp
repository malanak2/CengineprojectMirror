#include "ReflectionRegistrar.hpp"

bool ReflectionRegistrar::HasReflected(std::string_view n) const
{
  return reflected.contains(n);
}

ReflectionRegistrar& ReflectionRegistrar::Get()
{
  static ReflectionRegistrar inst;
  return inst;
}
