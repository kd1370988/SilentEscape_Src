#pragma once

namespace Engine::Core
{
	class ObjectFactory
	{
	public:

		using CreateFunc = std::function<std::unique_ptr<GameObject>()>;

		template<class T>
		static void Register(const std::string& type)
		{
			GetFactory()[type] = []()
			{
					return std::make_unique<T>();
			};
		}

		static std::unique_ptr<GameObject> Create(const std::string& type);

		static std::vector<std::string> GetRegisteredClassNames()
		{
			std::vector<std::string> names;

			auto& factoryMap = GetFactory();

			for (const auto& [className, creator] : factoryMap)
			{
				names.push_back(className);
			}

			std::sort(names.begin(), names.end());

			return names;
		}

	private:

		static std::unordered_map<std::string, CreateFunc>& GetFactory();
	};


	template<class T>
	struct AutoRegister
	{
		AutoRegister(const std::string& type)
		{
			ObjectFactory::Register<T>(type);
		}
	};
}

#define REGISTER_GAMEOBJECT(ClassName) static Engine::Core::AutoRegister<ClassName> g_autoRegister_##ClassName(#ClassName);