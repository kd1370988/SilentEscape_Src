#pragma once
#include "../../Renderer/RenderConstants/RenderConstants.h"
#include "../../Renderer/Buffer/ConstantBuffer/ConstantBuffer.h"
#include <Framework/Core/json.hpp>

class FrameResource;

namespace Engine::Light
{
	// ==========================
	// LightManager Class
	// ==========================
	class LightManager
	{
	public:

		LightManager();
		~LightManager();

		void Term();

		void SetFogParameters(const DirectX::SimpleMath::Vector3& color);
		void SetAmbientColor(const DirectX::SimpleMath::Vector3& color);
		void SetIBLIntensity(float Intensity);

		void SetDirLightParameters(const DirectX::SimpleMath::Vector3& dir, float intensity = 1.0f, const DirectX::SimpleMath::Vector3& color = DirectX::SimpleMath::Vector3::One);

		uint32_t AddPointLight(const Engine::RenderConstants::PointLight& light);
		void	 RemovePointLight(uint32_t id);
		void	 SetPointLight(uint32_t id, const Engine::RenderConstants::PointLight& light);

		uint32_t AddSpotLight(const Engine::RenderConstants::SpotLight& light);
		void	 RemoveSpotLight(uint32_t id);
		void	 SetSpotLight(uint32_t id, const Engine::RenderConstants::SpotLight& light);

		uint32_t AddCapsuleLight(const Engine::RenderConstants::CapsuleLight& light);
		void	 RemoveCapsuleLight(uint32_t id);
		void	 SetCapsuleLight(uint32_t id, const Engine::RenderConstants::CapsuleLight& light);

		const Engine::RenderConstants::CbAmbient& GetAmbientData() const
		{
			return m_ambientData;
		}

		const Engine::RenderConstants::CbDirLight& GetDirLightData() const
		{
			return m_dirLightData;
		}

		void UpdateBuffer(FrameResource* pCurrFrameResource);

		void DrawImGui();

		void Serialize(nlohmann::json& outJson) const;
		void Deserialize(const nlohmann::json& jsonData);

		// ライトデータからCB計算
		Engine::RenderConstants::CbCascadeShadow CalcCascadeShadowCB(const DirectX::SimpleMath::Vector3& camPos);
		Engine::RenderConstants::CbStaticShadow  CalcStaticShadowCB();

	private:

		template<class T>
		struct LightContainer
		{
			struct Entry
			{
				uint32_t ID;
				T		 Data;
			};

			uint32_t								NextID = 0;
			std::vector<Entry>						Lights;
			std::unordered_map<uint32_t, uint32_t>	IDToIndex;
			bool									Dirty[Engine::Config::FrameCount]{};
		};

		template<class T>
		uint32_t AddLight(LightContainer<T>& container, const T& light)
		{
			uint32_t id = container.NextID++;

			uint32_t index = static_cast<uint32_t>(container.Lights.size());

			container.Lights.push_back({ id,light });

			container.IDToIndex[id] = index;

			for (bool& dirty : container.Dirty)
				dirty = true;

			return id;
		}

		template<class T>
		void RemoveLight(LightContainer<T>& container, uint32_t id)
		{
			auto it = container.IDToIndex.find(id);

			if (it == container.IDToIndex.end()) return;

			uint32_t removeIndex = it->second;
			uint32_t lastIndex   = static_cast<uint32_t>(container.Lights.size() - 1);

			// 削除対象を最後に移動
			if (removeIndex != lastIndex)
			{
				container.Lights[removeIndex] = container.Lights[lastIndex];

				// 移動したライトのIDからIndexを更新
				uint32_t moveID             = container.Lights[removeIndex].ID;
				container.IDToIndex[moveID] = removeIndex;
			}

			container.Lights.pop_back();
			container.IDToIndex.erase(it);

			for (bool& dirty : container.Dirty)
				dirty = true;
		}

		template<class T>
		void SetLight(LightContainer<T>& container, uint32_t id, const T& light)
		{
			auto it = container.IDToIndex.find(id);

			if (it == container.IDToIndex.end()) return;

			container.Lights[it->second].Data = light;

			for (bool& dirty : container.Dirty)
				dirty = true;
		}

		template<class TEntry, class TCB>
		void UpdateLightBuffer(LightContainer<TEntry>& container, ConstantBuffer<TCB>& cbuffer, uint32_t frameIndex)
		{
			if (!container.Dirty[frameIndex])return;
			// ライトバッファ
			TCB cb{};
			cb.Count = std::min(static_cast<uint32_t>(container.Lights.size()), static_cast<uint32_t>(std::size(cb.Lights)));

			for (uint32_t i = 0; i < cb.Count; i++)
			{
				cb.Lights[i] = container.Lights[i].Data;
			}

			cbuffer.UpdateBuffer(0, cb);
			container.Dirty[frameIndex] = false;
		}

		template<class T>
		void ClearLight(LightContainer<T>& container)
		{
			container.NextID = 0;
			container.Lights.clear();
			container.IDToIndex.clear();

			for (bool& dirty : container.Dirty)
				dirty = true;
		}

		Engine::RenderConstants::CbAmbient  m_ambientData;
		Engine::RenderConstants::CbDirLight m_dirLightData;
		bool								m_isAmbientDirty[Engine::Config::FrameCount];
		bool								m_isDirLightDirty[Engine::Config::FrameCount];

		// エディタ操作用ディレクショナルライト方向
		float m_dirLightYaw = 0.0f;
		float m_dirLightPitch = 0.0f;

		// 複数あるライト
		LightContainer<Engine::RenderConstants::PointLight>   m_pointLights;
		LightContainer<Engine::RenderConstants::SpotLight>	  m_spotLights;
		LightContainer<Engine::RenderConstants::CapsuleLight> m_capsuleLights;
	};
}