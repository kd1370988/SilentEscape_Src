#include "ObjectFactory.h"

std::unordered_map<std::string, Engine::Core::ObjectFactory::CreateFunc>& Engine::Core::ObjectFactory::GetFactory()
{
	static std::unordered_map<std::string, CreateFunc> instance;
	return instance;
}

std::unique_ptr<GameObject> Engine::Core::ObjectFactory::Create(const std::string& type)
{
	auto& factoryMap = GetFactory();
	auto it = factoryMap.find(type);

	if (it == factoryMap.end())
	{
		return nullptr;
	}

	auto obj = it->second();
	return obj;
}
