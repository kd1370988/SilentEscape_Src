#include "Time.h"

void Engine::Core::Time::Init()
{
	m_prevTime	= Clock::now();
	m_time		= 0.0;
	m_deltaTime = 0.0;

	m_fps		 = 0.0;
	m_fpsElapsed = 0.0;
	m_frameCount = 0;
	m_fpsUpdated = false;

	m_targetFPS		  = 0;
	m_targetFrameTime = 0.0;

	m_frameStart = m_prevTime;
}

void Engine::Core::Time::Update()
{
	auto now = Clock::now();

	// このフレームの開始時間
	m_frameStart = now;

	std::chrono::duration<double> diff = now - m_prevTime;

	m_deltaTime = diff.count();
	m_time += m_deltaTime;

	m_prevTime = now;

	// FPS計測
	m_fpsUpdated = false;

	m_fpsElapsed += m_deltaTime;
	m_frameCount++;

	if (m_fpsElapsed >= 0.5f)
	{
		m_fps = static_cast<double>(m_frameCount) / m_fpsElapsed;

		m_frameCount = 0;
		m_fpsElapsed = 0.0;

		m_fpsUpdated = true;
	}
}

void Engine::Core::Time::SetTargetFPS(int fps)
{
	m_targetFPS = fps;

	if (fps > 0)
	{
		m_targetFrameTime = 1.0 / static_cast<double>(fps);
	}
	else
	{
		m_targetFrameTime = 0.0;
	}
}

void Engine::Core::Time::WaitForFrame()
{
	if (m_targetFPS <= 0) return;

	const auto targetTime = m_frameStart + std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(m_targetFrameTime));

	while (Clock::now() < targetTime)
	{
		std::this_thread::yield();
	}
}
