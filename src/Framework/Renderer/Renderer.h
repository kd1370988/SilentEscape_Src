#pragma once

// ==========================
// Includes
// ==========================
#include "Command/CommandList/CommandList.h"
#include "Command/CommandQueue/CommandQueue.h"
#include "RootSignature/RootSigManager.h"
#include "Material/MaterialManager.h"
#include "../Core/RenderItem.h"

// =================================
// Forward Declarations
// =================================
class BaseScene;
class Graphics;
class PipelineManager;
class Camera;
class FrameResource;
class RenderTargetManager;
class RenderPassManager;
class RaytracingManager;
class DisplayManager;
class GameObject;
class Sound;

namespace Render
{
	enum class QueueType
	{
		Opaque,
		Unlit,
		Transparent,
		StaticShadow,
		DynamicCSM,
		CloseRaytracing,
		AudioRaytracing,
		Lighting,
		UI,
		Reflection,
		Outline,
		Count
	};

	struct SceneData
	{
		std::array<std::vector<Item>, static_cast<size_t>(QueueType::Count)> Queues;

		void Clear()
		{
			for (auto& q : Queues)q.clear();
		}
	};
}

// ==========================
// Renderer Class
// ==========================
class Renderer
{
public:

	Renderer();
	~Renderer();

	bool InitRenderer(Graphics* pGraphics,HWND hWnd,uint32_t width,uint32_t height);
	void Term();

	void RenderScene(BaseScene* scene);

	void Present(uint32_t interval);

	ID3D12GraphicsCommandList* GetCommandList();
	ID3D12CommandAllocator*	   GetCommandAllocator();

	IDXGISwapChain4* GetSwapChain() const;

	uint64_t GetCompletedFenceValue();

	void WaitGPU();

	const CommandQueue& GetCommandQueue()
	{
		return m_commandQueue;
	}

	MaterialManager* GetMaterialManager()
	{
		return m_materialManager.get();
	}

	Engine::RootSignature::RootSigManager* GetRootSigManager()
	{
		return m_rootSigManager.get();
	}

	PipelineManager* GetPipelineManager() 
	{
		return m_pipelineManager.get();
	}

	RenderTargetManager* GetRenderTargetManager()
	{
		return m_upRenderTargetManager.get();
	}

	RenderPassManager* GetRenderPassManager()
	{
		return m_upRenderPassManager.get();
	}

	RaytracingManager* GetRaytracingManager()
	{
		return m_upRaytracingManger.get();
	}

	void SubmitObject(std::vector<Render::Item>& items, Render::QueueType baseQueue);

	void AddLine(const DirectX::SimpleMath::Vector3& start, const DirectX::SimpleMath::Vector3& end, const DirectX::SimpleMath::Color& color);

	void AddTexture(float x, float y, float width, float height, const DirectX::SimpleMath::Color& color,uint32_t textureIdx);

	void AddText(float x, float y, const std::string& text, float fontSize, const DirectX::SimpleMath::Color& color);

	void AddSoundListener(GameObject* pObj, float hearingRadius);

	void SubmitAudioObject(const DirectX::SimpleMath::Vector3& pos, float vol, const DirectX::SimpleMath::Vector3& dir, float ConeAng, const DirectX::SimpleMath::Color& color, const std::shared_ptr<Sound>& sound);

	void SetActiveCamera(std::shared_ptr<Camera> camera)
	{
		m_spCamera = camera;
	}

	std::shared_ptr<Camera> GetActiveCamera() const
	{
		return m_spCamera;
	}

	bool OnResize(uint32_t width, uint32_t height);

private:

	void BeginFrame();
	void EndFrame();

	void CreateRootSignatures();

	Graphics*	m_graphics = nullptr;

	// パスマネージャー
	std::unique_ptr<RenderPassManager>	m_upRenderPassManager;

	// コマンド・同期
	CommandList					m_commandList;					// コマンドリスト
	CommandQueue				m_commandQueue;					// コマンドキュー
	uint32_t					m_frameIndex = 0;

	std::vector<std::unique_ptr<FrameResource>> m_frameResources;				// フレームリソースリスト
	FrameResource*								m_currFrameResource = nullptr;	// フレームリソース

	// レンダーターゲット
	std::unique_ptr<RenderTargetManager> m_upRenderTargetManager;

	// ディスプレイ関連
	std::unique_ptr<DisplayManager> m_upDisplayManager = nullptr;

	// 描画関連
	DXGI_FORMAT					m_backBufferFormat;				// バックバッファのフォーマット

	// カメラクラス
	std::shared_ptr<Camera>		m_spCamera;

	// パイプライン・ルートシグネチャマネージャー
	std::unique_ptr<PipelineManager>						m_pipelineManager;
	std::unique_ptr<Engine::RootSignature::RootSigManager>  m_rootSigManager;

	// マテリアルマネージャー
	std::unique_ptr<MaterialManager> m_materialManager;

	// ImGui用ハンドル
	DescriptorHandle  m_imGuiSrvHandle;

	// レイトレのマネージャー
	std::unique_ptr<RaytracingManager> m_upRaytracingManger;

	// 描画するアイテムのリストをまとめた物
	Render::SceneData m_sceneData;
};