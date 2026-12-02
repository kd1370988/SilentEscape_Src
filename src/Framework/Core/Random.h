#pragma once

namespace Engine::Core
{
	class Random
	{
	public:

		static float RangeFloat(float min, float max)
		{
			static std::mt19937 generator{ std::random_device{}() };

			std::uniform_real_distribution<float> distribution(min, max);

			return distribution(generator);
		}

		static int RangeInt(int min, int max)
		{
			static std::mt19937 generator{ std::random_device{}() };

			std::uniform_int_distribution<int> distribution(min, max);

			return distribution(generator);
		}
	};
}