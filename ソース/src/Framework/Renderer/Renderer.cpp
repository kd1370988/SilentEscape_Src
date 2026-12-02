// ==========================
// Includes
// ==========================
#include "Renderer.h"
#include "../Graphics/Graphics.h"
#include "Buffer/BufferPool/BufferPool.h"
#include "../Scene/BaseScene/BaseScene.h"

// コンピュートシェーダーパス
#include "RenderPass/ComputeSkinningPass/ComputeSkinningPass.h"
#include "RenderPass/HearingCSPass/HearingCSPass.h"

// レンダーパス
#include "RenderPass/AudioRaytracingPass/AudioRaytracingPass.h"
#include "RenderPass/TransparentPass/TransparentPass.h"
#include "RenderPass/GeometryPass/GeometryPass.h"
#include "RenderPass/ShadowPass/DynamicCSM/DynamicCSMPass.h"
#include "RenderPass/ShadowPass/StaticShadow/StaticShadowPass.h"
#include "RenderPass/LightingPass/CloseRayLightingPass/CloseRayLightingPass.h"
#include "RenderPass/RaytracedReflectionPass/RaytracedReflectionPass.h"
#include "RenderPass/Sprite3DPass/Sprite3DPass.h"
#include "RenderPass/LightingPass/LightingPass.h"
#include "RenderPass/UnlitPass/UnlitPass.h"
#include "RenderPass/OutlinePass/OutlinePass.h"

// ポストプロセスパス
#include "RenderPass/PostProcessPass/Bloom/BloomPass.h"
#include "RenderPass/PostProcessPass/Vignette/VignettePass.h"
#include "RenderPass/PostProcessPass/ChromaticAberration/ChromaticAberrationPass.h"
#include "RenderPass/PostProcessPass/FilmGrain/FilmGrainPass.h"
#include "RenderPass/PostProcessPass/Sharpen/SharpenPass.h"
#include "RenderPass/PostProcessPass/ColorGrading/ColorGradingPass.h"
#include "RenderPass/PostProcessPass/ToneMap/TonemapPass.h"

#include "RenderPass/LinePass/LinePass.h"
#include "RenderPass/UIPass/UIPass.h"

#include "Pipeline/PipelineManager.h"
#include "Camera/EditorCamera/EditorCamera.h"
#include "RootSignature/RootSigManager.h"
#include "Material/MaterialManager.h"
#include "../Core/RenderItem.h"
#include "../imgui/backends/imgui_impl_dx12.h"
#include "../imgui/backends/imgui_impl_win32.h"
#include "FrameResource/FrameResource.h"
#include "RenderTargetManager/RenderTargetManager.h"
#include "Raytracing/RaytracingManager.h"
#include "RenderPass/RenderPassManager/RenderPassManager.h"
#include "DisplayManager/DisplayManager.h"

Renderer::Renderer()
{
	m_backBufferFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
}

Renderer::~Renderer()
{
}

bool Renderer::InitRenderer(Graphics* pGraphics, HWND hWnd, uint32_t width, uint32_t height)
{
	m_graphics = pGraphics;
	auto pDevice = m_graphics->GetDevice();

	m_pipelineManager = std::make_unique<PipelineManager>(pDevice);
	m_rootSigManager  = std::make_unique<Engine::RootSignature::RootSigManager>();
	m_rootSigManager->Init(pDevice);

	// マテリアルマネージャー生成
	{
		m_materialManager = std::make_unique<MaterialManager>();
		if (!m_materialManager->Init(pDevice, m_graphics->GetDescriptorPool(Graphics::POOL_TYPE::POOL_TYPE_RES)))
		{
			return false;
		}
	}

	// ルートシグネチャ生成
	CreateRootSignatures();

	// コマンドキューの生成
	{
		if (!m_commandQueue.Init(pDevice, D3D12_COMMAND_LIST_TYPE_DIRECT))
		{
			return false;
		}
	}

	// スワップチェインの生成
	{
		auto pFactory = m_graphics->GetFactory();
		auto pRtvPool = m_graphics->GetDescriptorPool(Graphics::POOL_TYPE_RTV);

		m_upDisplayManager = std::make_unique<DisplayManager>();
		if (!m_upDisplayManager->Init(m_commandQueue.GetQueue(), pFactory, pDevice, pRtvPool, hWnd, width, height, m_backBufferFormat))
		{
			return false;
		}
	}

	// コマンドリストの生成
	{
		if (!m_commandList.Init(
			pDevice,
			D3D12_COMMAND_LIST_TYPE_DIRECT))
		{
			return false;
		}
	}

	// フレームリソースの生成
	{
		for (int i = 0; i < Engine::Config::FrameCount; ++i)
		{
			m_frameResources.push_back(std::make_unique<FrameResource>(pDevice,i));
		}
	}

	// レンダーターゲットの初期化
	{
		m_upRenderTargetManager = std::make_unique<RenderTargetManager>();
		m_upRenderTargetManager->Init(pDevice);
	}

	// レイトレーシングマネージャーの初期化
	{
		m_upRaytracingManger = std::make_unique<RaytracingManager>(pDevice);
	}

	// ImGui
	{
		IMGUI_CHECKVERSION();
		ImGui::CreateContext();
		ImGui::StyleColorsClassic();

		m_imGuiSrvHandle = m_graphics->GetDescriptorPool(Graphics::POOL_TYPE_IMGUI)->AllocHandle();

		ImGui_ImplWin32_Init(hWnd);

		ImGui_ImplDX12_Init(
			pDevice,
			Engine::Config::FrameCount,
			m_backBufferFormat,
			m_graphics->GetDescriptorPool(Graphics::POOL_TYPE_IMGUI)->GetHeap(),
			m_imGuiSrvHandle.m_handleCPU,
			m_imGuiSrvHandle.m_handleGPU);
		
		ImGuiIO& io = ImGui::GetIO();
		ImFontConfig config;
		config.MergeMode = true;
		io.Fonts->AddFontDefault();
		// 日本語対応
		io.Fonts->AddFontFromFileTTF("c:\\Windows\\Fonts\\msgothic.ttc", 13.0f, &config, io.Fonts->GetGlyphRangesJapanese());

		io.Fonts->Build();

		// ウィンドウのフロート対応
		io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
		// ドッキング有効
		io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	}

	// パスの生成
	{
		// マネージャー生成
		m_upRenderPassManager = std::make_unique<RenderPassManager>();

		// スキニング用コンピュートシェーダーパス
		auto skinningCSPass = std::make_shared<ComputeSkinningPass>();
		skinningCSPass->Init(m_pipelineManager.get(), m_rootSigManager.get());
		m_upRenderPassManager->SetComputeSkinningPass(skinningCSPass);

		// サウンドパス計算用コンピュートシェーダーパス
		auto hearingCSPass = std::make_shared<HearingCSPass>();
		hearingCSPass->Init(m_pipelineManager.get(), m_rootSigManager.get());
		m_upRenderPassManager->SetHearingCSPass(hearingCSPass);

		// ３D描画パス生成＆登録
		// CSMパス
		auto csmPass = std::make_unique<DynamicCSMPass>();
		csmPass->Init(m_pipelineManager.get(), m_rootSigManager.get());
		m_upRenderPassManager->AddPass(std::move(csmPass));

		// 静的オブジェクトの影
		auto staticShadowPass = std::make_unique<StaticShadowPass>();
		staticShadowPass->Init(m_pipelineManager.get(), m_rootSigManager.get());
		m_upRenderPassManager->AddPass(std::move(staticShadowPass));

		// ジオメトリパス
		auto geoPass = std::make_unique<GeometryPass>();
		geoPass->Init(m_pipelineManager.get(), m_rootSigManager.get());
		m_upRenderPassManager->AddPass(std::move(geoPass));

		// リフレクションパス
		auto rayReflectPass = std::make_unique<RaytracedReflectionPass>(m_upRaytracingManger.get(), pDevice);
		rayReflectPass->Init(m_pipelineManager.get(), m_rootSigManager.get());
		m_upRenderPassManager->AddPass(std::move(rayReflectPass));

		// レイトレ近距離ライティングパス
		auto rayShadowPass = std::make_unique<CloseRayLightingPass>(m_upRaytracingManger.get(),pDevice);
		rayShadowPass->Init(m_pipelineManager.get(), m_rootSigManager.get());
		m_upRenderPassManager->AddPass(std::move(rayShadowPass));

		// ライティングパス
		auto lightingPass = std::make_unique<LightingPass>();
		lightingPass->Init(m_pipelineManager.get(), m_rootSigManager.get());
		m_upRenderPassManager->AddPass(std::move(lightingPass));

		// Unlitパス
		auto unlitPass = std::make_unique<UnlitPass>();
		unlitPass->Init(m_pipelineManager.get(), m_rootSigManager.get());
		m_upRenderPassManager->AddPass(std::move(unlitPass));

		// アウトラインパス
		auto outlinePass = std::make_unique<OutlinePass>();
		outlinePass->Init(m_pipelineManager.get(), m_rootSigManager.get());
		m_upRenderPassManager->AddPass(std::move(outlinePass));

		// ポストプロセス
		{
			auto* pPostProcessMng = m_upRenderPassManager->GetPostProcessManager();

			// Bloom
			auto bloomPass = std::make_unique<BloomPass>();
			bloomPass->Init(m_pipelineManager.get(), m_rootSigManager.get());
			pPostProcessMng->AddPass(std::move(bloomPass));

			// Vignette
			auto vignettePass = std::make_unique<VignettePass>();
			vignettePass->Init(m_pipelineManager.get(), m_rootSigManager.get());
			pPostProcessMng->AddPass(std::move(vignettePass));

			// Chromatic Aberration
			auto chromaticAberrationPass = std::make_unique<ChromaticAberrationPass>();
			chromaticAberrationPass->Init(m_pipelineManager.get(), m_rootSigManager.get());
			pPostProcessMng->AddPass(std::move(chromaticAberrationPass));

			// Film Grain
			auto filmGrainPass = std::make_unique<FilmGrainPass>();
			filmGrainPass->Init(m_pipelineManager.get(), m_rootSigManager.get());
			pPostProcessMng->AddPass(std::move(filmGrainPass));

			// Sharpen
			auto sharpenPass = std::make_unique<SharpenPass>();
			sharpenPass->Init(m_pipelineManager.get(), m_rootSigManager.get());
			pPostProcessMng->AddPass(std::move(sharpenPass));

			// Color Grading
			auto colorGradingPass = std::make_unique<ColorGradingPass>();
			colorGradingPass->Init(m_pipelineManager.get(), m_rootSigManager.get());
			pPostProcessMng->AddPass(std::move(colorGradingPass));

			// Tonemap
			auto tonemapPass = std::make_unique<TonemapPass>();
			tonemapPass->Init(m_pipelineManager.get(), m_rootSigManager.get());
			pPostProcessMng->SetTonemapPass(std::move(tonemapPass));
		}

		// 3Dスプライトパス生成＆登録
		m_upRenderPassManager->SetSprite3DPass(std::make_shared<Sprite3DPass>(pDevice, m_rootSigManager->Find("Sprite3D"), m_pipelineManager.get()));

		// ２D・デバッグラインパス生成＆登録
		m_upRenderPassManager->SetUIPass(std::make_shared<UIPass>(pDevice, m_rootSigManager->Find("UI"), m_pipelineManager.get()));
		m_upRenderPassManager->SetLinePass(std::make_shared<LinePass>(pDevice, m_rootSigManager->Find("Line"), m_pipelineManager.get()));

		// レイトレーシングパス生成＆登録
		m_upRenderPassManager->SetAudioRaytracingPass(std::make_shared<AudioRaytracingPass>(pDevice, m_rootSigManager->Find("AudioRaytracing")->Get()));

	}

	return true;
}

void Renderer::RenderScene(BaseScene* scene)
{
	BeginFrame();

	// コマンドリストの取得
	auto* pCmdList = m_commandList.GetList();

	// カメラデータ
	auto* pCamera = m_spCamera.get();
	if (pCamera)
	{
		m_currFrameResource->GetCameraCB().UpdateBuffer(0, pCamera->GetCameraCBData());
	}

	// ライトデータの更新
	auto& lightMng = scene->GetLightManager();

	// バッファ更新
	lightMng.UpdateBuffer(m_currFrameResource);

	// カスケードシャードマップ用のライト行列の計算
	if (pCamera)
	{
		auto camPos = pCamera->GetViewMatrix().Invert().Translation();
		m_currFrameResource->GetCSCB().UpdateBuffer(0, lightMng.CalcCascadeShadowCB(camPos));
	}

	// バッファを更新
	m_currFrameResource->GetStaticShadowCB().UpdateBuffer(0, lightMng.CalcStaticShadowCB());

	// ラスタライザのみカリング後のデータを渡す
	if (pCamera)
	{
		// カリング対象にするキューのリスト
		std::vector<Render::QueueType> targetQueues = {
			Render::QueueType::Opaque,
			Render::QueueType::Transparent
		};

		for (auto qType : targetQueues)
		{
			auto& queue = m_sceneData.Queues[(int)qType];
			if (queue.empty()) continue;

			std::vector<Render::Item> culledQueue;
			culledQueue.reserve(queue.size());

			for (const auto& item : queue)
			{
				if (!item.Mesh)
				{
					culledQueue.push_back(item);
					continue;
				}

				// AABB取得
				DirectX::BoundingBox localAABB = item.Mesh->GetLocalAABB();

				// ワールド空間に変換
				DirectX::BoundingOrientedBox worldOBB;
				DirectX::BoundingOrientedBox::CreateFromBoundingBox(worldOBB, localAABB);
				worldOBB.Transform(worldOBB, item.WorldMat);

				// カメラと交差判定
				if (pCamera->GetFrustum().Contains(worldOBB) != DirectX::DISJOINT)
				{
					culledQueue.push_back(item);
				}
			}

			// カリング後のリストに差し替える
			queue = std::move(culledQueue);
		}
	}

	m_upRenderPassManager->ExecuteAll(pCmdList, m_pipelineManager.get(), m_currFrameResource, m_upRenderTargetManager.get(), m_sceneData);

	// 描画したアイテムをリストから削除
	m_sceneData.Clear();

	EndFrame();
}

void Renderer::Present(uint32_t interval)
{
	// 画面に表示
	m_upDisplayManager->Present(interval);

	// フレーム番号を更新
	m_frameIndex = m_upDisplayManager->GetCurrentBackBufferIndex();
}

ID3D12GraphicsCommandList* Renderer::GetCommandList()
{
	return m_commandList.GetList();
}

ID3D12CommandAllocator* Renderer::GetCommandAllocator()
{
	return m_frameResources[m_frameIndex]->GetAlloc();
}

IDXGISwapChain4* Renderer::GetSwapChain() const
{
	return m_upDisplayManager->GetSwapChain();
}

uint64_t Renderer::GetCompletedFenceValue()
{
	return m_commandQueue.GetCompletedFenceValue();
}

void Renderer::WaitGPU()
{
	auto fenceValue = m_commandQueue.Signal();
	m_commandQueue.WaitCPU(fenceValue);
}

void Renderer::SubmitObject(std::vector<Render::Item>& items, Render::QueueType baseQueue)
{
	for (auto& item : items)
	{
		if (baseQueue == Render::QueueType::Opaque)
		{
			m_sceneData.Queues[(int)Render::QueueType::Opaque].push_back(item);
		}
		else if(baseQueue == Render::QueueType::Unlit)
		{
			m_sceneData.Queues[(int)Render::QueueType::Unlit].push_back(item);
		}
		else if (baseQueue == Render::QueueType::Transparent)
		{
			m_sceneData.Queues[(int)Render::QueueType::Transparent].push_back(item);
		}

		if (item.Type == Render::ItemType::Mesh && baseQueue != Render::QueueType::Unlit)
		{
			// レイトレ用オブジェクトデータ登録
			m_sceneData.Queues[(int)Render::QueueType::AudioRaytracing].push_back(item);
			m_sceneData.Queues[(int)Render::QueueType::CloseRaytracing].push_back(item);

			// 影出力用データ登録
			if (item.Mobility == Render::Mobility::Static)
			{
				// 静的オブジェクトの影(キャッシュ できるなら VSM)
				m_sceneData.Queues[(int)Render::QueueType::StaticShadow].push_back(item);
			}
			else if (item.Mobility == Render::Mobility::Dynamic)
			{
				// 動的なオブジェクトの影(CSM)
				m_sceneData.Queues[(int)Render::QueueType::DynamicCSM].push_back(item);
			}
		}
	}
}

void Renderer::AddLine(const DirectX::SimpleMath::Vector3& start, const DirectX::SimpleMath::Vector3& end, const DirectX::SimpleMath::Color& color)
{
	auto linePass = m_upRenderPassManager->GetLinePass();
	linePass->AddLine(start, end,color);
}

void Renderer::AddTexture(float x, float y, float width, float height, const DirectX::SimpleMath::Color& color,uint32_t textureIdx)
{
	auto uiPass = m_upRenderPassManager->GetUIPass();
	uiPass->AddSprite(x, y, width, height, color, textureIdx);
}

void Renderer::AddText(float x, float y, const std::string& text, float fontSize, const DirectX::SimpleMath::Color& color)
{
	auto uiPass = m_upRenderPassManager->GetUIPass();
	uiPass->AddText(x, y, text, fontSize, color);
}

void Renderer::AddSoundListener(GameObject* pObj, float hearingRadius)
{
	auto hearingCSPass = m_upRenderPassManager->GetHearingCSPass();
	hearingCSPass->AddHearingTarget(pObj, hearingRadius);
}

void Renderer::SubmitAudioObject(const DirectX::SimpleMath::Vector3& pos, float vol, const DirectX::SimpleMath::Vector3& dir, float ConeAng, const DirectX::SimpleMath::Color& color, const std::shared_ptr<Sound>& sound)
{
	auto raytracingPass = m_upRenderPassManager->GetRaytracingPass();
	raytracingPass->SetAudioSourceData(pos, vol, dir, ConeAng, color,sound);
}

void Renderer::CreateRootSignatures()
{
	// スキニングシェーダー用
	{
		Engine::RootSignature::RootSignatureDesc desc;
		desc
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				0, Engine::RootSignature::ShaderStage::ALL))
			.AddParameter(Engine::RootSignature::RootParameter::Constants(
				1, 3, Engine::RootSignature::ShaderStage::ALL))
			.AddFlags(D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED);

		m_rootSigManager->Create("ComputeSkinning", desc);
	}

	// Hearingシェーダー用
	{
		Engine::RootSignature::RootSignatureDesc desc;
		desc
			.AddParameter(Engine::RootSignature::RootParameter::Constants(
				0, 4, Engine::RootSignature::ShaderStage::ALL))
			.AddParameter(Engine::RootSignature::RootParameter::Constants(
				1, 4, Engine::RootSignature::ShaderStage::ALL))
			.AddFlags(D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED);

		m_rootSigManager->Create("Hearing", desc);
	}

	// "DefultShade"
	{
		Engine::RootSignature::RootSignatureDesc desc;
		desc
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				0, Engine::RootSignature::ShaderStage::ALL))
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				1, Engine::RootSignature::ShaderStage::ALL))
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				2, Engine::RootSignature::ShaderStage::ALL))
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				3, Engine::RootSignature::ShaderStage::PS))
			.AddParameter(Engine::RootSignature::RootParameter::Constants(
				4, 1, Engine::RootSignature::ShaderStage::PS))
			.AddParameter(Engine::RootSignature::RootParameter::Constants(
				5, 1, Engine::RootSignature::ShaderStage::PS))
			.AddParameter(Engine::RootSignature::RootParameter::Constants(
				6, 1, Engine::RootSignature::ShaderStage::ALL))
			.AddStaticSampler(Engine::RootSignature::StaticSampler(
				Engine::RootSignature::SamplerState::LinearWrap, 0,
				Engine::RootSignature::ShaderStage::PS))
			.AddFlags(D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED);

		m_rootSigManager->Create("Graphics", desc);
	}

	// Outline用
	{
		Engine::RootSignature::RootSignatureDesc desc;

		desc
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				0, Engine::RootSignature::ShaderStage::ALL))
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				1, Engine::RootSignature::ShaderStage::ALL))
			.AddParameter(Engine::RootSignature::RootParameter::Constants(
				2, 1, Engine::RootSignature::ShaderStage::ALL))
			.AddParameter(Engine::RootSignature::RootParameter::Constants(
				3,1,Engine::RootSignature::ShaderStage::ALL))
			.AddParameter(Engine::RootSignature::RootParameter::Constants(
				4,1,Engine::RootSignature::ShaderStage::ALL))
			.AddFlags(D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED);

		m_rootSigManager->Create("Outline", desc);
	}

	// CSM用
	{
		Engine::RootSignature::RootSignatureDesc desc;
		desc
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				0, Engine::RootSignature::ShaderStage::ALL))
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				1, Engine::RootSignature::ShaderStage::ALL))
			.AddParameter(Engine::RootSignature::RootParameter::Constants(
				2, 1, Engine::RootSignature::ShaderStage::ALL))
			.AddParameter(Engine::RootSignature::RootParameter::Constants(
				3, 1, Engine::RootSignature::ShaderStage::ALL))
			.AddFlags(D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED);

		m_rootSigManager->Create("CSM", desc);
	}

	// StaticShadow用
	{
		Engine::RootSignature::RootSignatureDesc desc;
		desc
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				0, Engine::RootSignature::ShaderStage::ALL))
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				1, Engine::RootSignature::ShaderStage::ALL))
			.AddParameter(Engine::RootSignature::RootParameter::Constants(
				2, 1, Engine::RootSignature::ShaderStage::ALL))
			.AddFlags(D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED);

		m_rootSigManager->Create("StaticShadow", desc);
	}

	// ディファードライティング用
	{
		Engine::RootSignature::RootSignatureDesc desc;
		desc
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				0, Engine::RootSignature::ShaderStage::ALL))
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				1, Engine::RootSignature::ShaderStage::PS))
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				2, Engine::RootSignature::ShaderStage::PS))
			.AddParameter(Engine::RootSignature::RootParameter::Constants(
				3, 11, Engine::RootSignature::ShaderStage::PS))
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				4,Engine::RootSignature::ShaderStage::PS))
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				5,Engine::RootSignature::ShaderStage::PS))
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				6,Engine::RootSignature::ShaderStage::PS))
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				7, Engine::RootSignature::ShaderStage::PS))
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				8, Engine::RootSignature::ShaderStage::PS))
			.AddStaticSampler(Engine::RootSignature::StaticSampler(
				Engine::RootSignature::SamplerState::PointClamp, 0,
				Engine::RootSignature::ShaderStage::PS))
			.AddStaticSampler(Engine::RootSignature::StaticSampler(
				Engine::RootSignature::SamplerState::LinearClamp,1,
				Engine::RootSignature::ShaderStage::PS))
			.AddFlags(D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED);

		m_rootSigManager->Create("DeferredLighting", desc);
	}

	// 3Dスプライト用
	{
		Engine::RootSignature::RootSignatureDesc desc;
		desc
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				0, Engine::RootSignature::ShaderStage::VS))
			.AddStaticSampler(Engine::RootSignature::StaticSampler(
				Engine::RootSignature::SamplerState::LinearWrap,0,
				Engine::RootSignature::ShaderStage::PS))
			.AddFlags(D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED);

		m_rootSigManager->Create("Sprite3D", desc);
	}

	// UI用
	{
		Engine::RootSignature::RootSignatureDesc desc;
		desc
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				0, Engine::RootSignature::ShaderStage::VS))
			.AddStaticSampler(Engine::RootSignature::StaticSampler(
				Engine::RootSignature::SamplerState::LinearWrap, 0,
				Engine::RootSignature::ShaderStage::PS))
			.AddFlags(D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED);

		m_rootSigManager->Create("UI", desc);
	}

	// ライン用
	{
		Engine::RootSignature::RootSignatureDesc desc;
		desc
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				0, Engine::RootSignature::ShaderStage::VS))
			.AddParameter(Engine::RootSignature::RootParameter::SRV(
				0, Engine::RootSignature::ShaderStage::VS));

		m_rootSigManager->Create("Line", desc);
	}

	// オーディオレイトレ用
	{
		Engine::RootSignature::RootSignatureDesc desc;
		desc
			.AddParameter(Engine::RootSignature::RootParameter::SRV(
				0, Engine::RootSignature::ShaderStage::ALL, 0))
			.AddParameter(Engine::RootSignature::RootParameter::UAV(
				0, Engine::RootSignature::ShaderStage::ALL, 0))
			.AddParameter(Engine::RootSignature::RootParameter::Constants(
				0, 3, Engine::RootSignature::ShaderStage::ALL))
			.AddStaticSampler(Engine::RootSignature::StaticSampler(
				Engine::RootSignature::SamplerState::LinearWrap, 0,
				Engine::RootSignature::ShaderStage::ALL))
			.AddFlags(D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED);

		m_rootSigManager->Create("AudioRaytracing", desc);
	}

	// ライティングレイトレ用
	{
		Engine::RootSignature::RootSignatureDesc desc;
		desc
			.AddParameter(Engine::RootSignature::RootParameter::SRV(
				0, Engine::RootSignature::ShaderStage::ALL, 0))
			.AddParameter(Engine::RootSignature::RootParameter::Constants(
				0, 9, Engine::RootSignature::ShaderStage::ALL))
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				1, Engine::RootSignature::ShaderStage::ALL, 0))
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				2, Engine::RootSignature::ShaderStage::ALL, 0))
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				3,Engine::RootSignature::ShaderStage::ALL,0))
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				4,Engine::RootSignature::ShaderStage::ALL,0))
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				5, Engine::RootSignature::ShaderStage::ALL, 0))
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				6, Engine::RootSignature::ShaderStage::ALL, 0))
			.AddStaticSampler(Engine::RootSignature::StaticSampler(
				Engine::RootSignature::SamplerState::LinearWrap, 0,
				Engine::RootSignature::ShaderStage::ALL))
			.AddStaticSampler(Engine::RootSignature::StaticSampler(
				Engine::RootSignature::SamplerState::LinearClamp, 1,
				Engine::RootSignature::ShaderStage::ALL))
			.AddFlags(D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED);

		m_rootSigManager->Create("LightingRaytracing", desc);
	}

	// リフレクションレイトレ用
	{
		Engine::RootSignature::RootSignatureDesc desc;
		desc
			.AddParameter(Engine::RootSignature::RootParameter::SRV(
				0, Engine::RootSignature::ShaderStage::ALL, 0))
			.AddParameter(Engine::RootSignature::RootParameter::Constants(
				0, 7, Engine::RootSignature::ShaderStage::ALL))
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				1, Engine::RootSignature::ShaderStage::ALL, 0))
			.AddParameter(Engine::RootSignature::RootParameter::CBV(
				2, Engine::RootSignature::ShaderStage::ALL, 0))
			.AddStaticSampler(Engine::RootSignature::StaticSampler(
				Engine::RootSignature::SamplerState::LinearWrap, 0,
				Engine::RootSignature::ShaderStage::ALL))
			.AddFlags(D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED);

		m_rootSigManager->Create("ReflectionRaytracing", desc);
	}

	// デフォルトポストプロセス用
	{
		Engine::RootSignature::RootSignatureDesc desc;
		desc
			.AddParameter(Engine::RootSignature::RootParameter::Constants(
				0, 4, Engine::RootSignature::ShaderStage::PS))
			.AddParameter(Engine::RootSignature::RootParameter::Constants(
				1, 2, Engine::RootSignature::ShaderStage::PS))
			.AddStaticSampler(Engine::RootSignature::StaticSampler(
				Engine::RootSignature::SamplerState::LinearClamp, 0,
				Engine::RootSignature::ShaderStage::PS))
			.AddFlags(D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED);

		m_rootSigManager->Create("DefaultPostProcess", desc);
	}
}

void Renderer::Term()
{
	m_commandQueue.Sync();

	m_upDisplayManager->Term();

	m_pipelineManager->ClearCache();
	m_pipelineManager.reset();
	m_rootSigManager.reset();

	m_materialManager->Term();
	m_materialManager.reset();

	m_commandList.Term();
	m_commandQueue.Term();

	m_spCamera.reset();

	m_graphics = nullptr;
}

bool Renderer::OnResize(uint32_t width, uint32_t height)
{
	if (width == 0 || height == 0) return false;

	if (!m_upDisplayManager) return false;

	if (!m_upRenderTargetManager) return false;

	m_commandQueue.Sync();

	auto* pDevice  = m_graphics->GetDevice();
	auto* pRtvPool = m_graphics->GetDescriptorPool(Graphics::POOL_TYPE_RTV);

	if (!m_upDisplayManager->OnResize(pDevice, pRtvPool, width, height)) return false;

	m_upRenderTargetManager->OnResize(pDevice, width, height);

	m_graphics->SetSize(width, height);

	return true;
}

void Renderer::BeginFrame()
{
	// このフレームのフレームリソースを取得
	m_currFrameResource = m_frameResources[m_frameIndex].get();

	// 前回このフレームが使われたときにフェンス値を取得してGPU完了待機
	uint64_t fenceValue = m_currFrameResource->GetFenceValue();
	if (fenceValue != 0)
	{
		m_commandQueue.WaitCPU(fenceValue);
	}

	// マテリアル情報をGPUにアップロード
	m_materialManager->SyncToGPU();

	// アロケータとコマンドリストをリセット
	auto cmd = m_commandList.Reset(m_currFrameResource);

	// 現在の描画フレームのバッファを取ってくる
	auto* pBackBuffer = m_upDisplayManager->GetCurrentBackBuffer();

	pBackBuffer->Transition(cmd, D3D12_RESOURCE_STATE_RENDER_TARGET);

	const float clearColor[] = { 0.0f,0.0f,0.0f,1.0f };
	cmd->ClearRenderTargetView(pBackBuffer->GetHandleRTV().m_handleCPU, clearColor, 0, nullptr);

	// バックバッファをマネージャーに登録
	m_upRenderTargetManager->SetCurrentBackBuffer(pBackBuffer->GetResource(), pBackBuffer->GetHandleRTV().m_handleCPU);

	// Effekseer開始
	App::GetInstance().GetResourceManager().GetEffectManager().BeginFrame(cmd);
}

void Renderer::EndFrame()
{
	auto cmd = m_commandList.GetList();

	auto* pBackBuffer = m_upDisplayManager->GetCurrentBackBuffer();

	// ImGui描画
	ID3D12DescriptorHeap* heaps[] = { App::GetInstance().GetGraphics().GetDescriptorPool(Graphics::POOL_TYPE_IMGUI)->GetHeap()};
	cmd->SetDescriptorHeaps(1, heaps);

	ImGui_ImplDX12_RenderDrawData(
		ImGui::GetDrawData(),
		cmd);

	// Effekseer終了
	App::GetInstance().GetResourceManager().GetEffectManager().EndFrame();

	pBackBuffer->Transition(cmd, D3D12_RESOURCE_STATE_PRESENT);
	
	cmd->Close();

	m_commandQueue.Execute(cmd);

	App::GetInstance().GetGraphics().DumpD3D12Messages();

	if(ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
	{
		ImGui::UpdatePlatformWindows();
		ImGui::RenderPlatformWindowsDefault();
	}

	auto fenceValue = m_commandQueue.Signal();
	m_currFrameResource->SetFenceValue(fenceValue);

	auto& graphics = App::GetInstance().GetGraphics();

	graphics.GetBufferPool(Graphics::BUFFER_POOL_TYPE_CPU)->ComitPendingFrees(fenceValue);
	graphics.GetBufferPool(Graphics::BUFFER_POOL_TYPE_GPU)->ComitPendingFrees(fenceValue);

	Present(0);
}