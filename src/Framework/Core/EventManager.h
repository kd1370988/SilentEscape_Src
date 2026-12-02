#pragma once

namespace Engine::Core::Event
{
	enum class EventType
	{
		SceneLoaded,
		StaticMeshUpdated,
		LightDirectionChanged,

		MedicineAcquired,
		EscapeCompleted
	};

	class EventManager
	{
	public:

		using EventCallback = std::function<void()>;

		// イベントに関数を登録する
		inline void Subscribe(EventType type, EventCallback callback)
		{
			m_listeners[type].push_back(std::move(callback));
		}

		// イベントの関数を呼ぶ
		inline void Publish(EventType type)
		{
			auto it = m_listeners.find(type);
			if (it != m_listeners.end())
			{
				for (const auto& callback : it->second)
				{
					if (callback)
					{
						callback();
					}
				}
			}
		}

	private:

		// イベントの種類ごとに、関数を保存
		std::unordered_map<EventType, std::vector<EventCallback>> m_listeners;
	};
}