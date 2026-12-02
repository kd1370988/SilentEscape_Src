#pragma once

namespace Engine::Core
{
	class Time
	{
	public:

		void Init();
		void Update();

		void SetTargetFPS(int fps);
		void WaitForFrame();

		float GetTime()		 const { return static_cast<float>(m_time); }
		float GetDeltaTime() const { return static_cast<float>(m_deltaTime); }
		float GetFPS()		 const { return static_cast<float>(m_fps); }
		bool IsFPSUpdated()  const { return m_fpsUpdated; }
		int GetTargetFPS()	 const { return m_targetFPS; }

		static Time& GetInstance()
		{
			static Time instance;
			return instance;
		}

	private:

		Time() = default;

	private:

		using Clock = std::chrono::steady_clock;

		Clock::time_point m_prevTime;
		Clock::time_point m_frameStart;

		double m_time	   = 0.0;
		double m_deltaTime = 0.0;

		double m_fps		  = 0.0;
		double m_fpsElapsed   = 0.0;

		uint32_t m_frameCount = 0;
		bool	 m_fpsUpdated = false;

		int	   m_targetFPS = 0;
		double m_targetFrameTime = 0.0;
	};
}