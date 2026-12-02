#include "RenderPassManager.h"
#include "../../RenderTargetManager/RenderTargetManager.h"
#include "../../Raytracing/RaytracingManager.h"
#include "../../FrameResource/FrameResource.h"

#include "../ComputeSkinningPass/ComputeSkinningPass.h"
#include "../HearingCSPass/HearingCSPass.h"
#include "../AudioRaytracingPass/AudioRaytracingPass.h"
#include "../BasePass/BasePass.h"
#include "../UIPass/UIPass.h"
#include "../LinePass/LinePass.h"
#include "../Sprite3DPass/Sprite3DPass.h"

RenderPassManager::RenderPassManager()
{
	m_upPPManager = std::make_unique<PostProcessManager>();
}

RenderPassManager::~RenderPassManager()
{
	m_passes.clear();
}

void RenderPassManager::RegisterEvent()
{
	for (auto& pass : m_passes)
	{
		pass->RegisterEvents();
	}
}

void RenderPassManager::AddPass(std::shared_ptr<BasePass> pass)
{
	m_passes.push_back(pass);
}

void RenderPassManager::SetComputeSkinningPass(std::shared_ptr<ComputeSkinningPass> pass)
{
	m_computeSkinningPass = pass;
}

void RenderPassManager::SetHearingCSPass(std::shared_ptr<HearingCSPass> pass)
{
	m_hearingCSPass = pass;
}

void RenderPassManager::SetAudioRaytracingPass(std::shared_ptr<AudioRaytracingPass> pass)
{
	m_audioRaytracingPass = pass;
}

void RenderPassManager::SetUIPass(std::shared_ptr<UIPass> pass)
{
	m_uiPass = pass;
}

void RenderPassManager::SetLinePass(std::shared_ptr<LinePass> pass)
{
	m_linePass = pass;
}

void RenderPassManager::SetSprite3DPass(std::shared_ptr<Sprite3DPass> pass)
{
	m_sprite3DPass = pass;
}

void RenderPassManager::ExecuteAll
(
	ID3D12GraphicsCommandList6* pCmdList,
	PipelineManager*			pPipelineManager,
	FrameResource*				pCurrFrameResource,
	RenderTargetManager*		pRTManager,
	Render::SceneData&			sceneData
)
{
	// 前フレームの結果を取得
	if (m_audioRaytracingPass)
	{
		m_audioRaytracingPass->FetchResult();
		if (m_hearingCSPass)
		{
			m_hearingCSPass->FetchResult(m_audioRaytracingPass.get());
		}
	}

	// コンピュートシェーダーでスキニング計算
	if (m_computeSkinningPass)
	{
		m_computeSkinningPass->Execute(pCmdList, pCurrFrameResource, sceneData);
	}

	// レイトレのTLAS構築
	auto pRayMng = App::GetInstance().GetRenderer().GetRaytracingManager();
	if (pRayMng)
	{
		// レイトレする全メッシュ情報の入ったデータを取得
		const auto& rtItems = sceneData.Queues[(int)Render::QueueType::CloseRaytracing];
		if (!rtItems.empty())
		{
			uint32_t frameIdx = pCurrFrameResource->GetFrameIndex();
			pRayMng->Build(pCmdList, rtItems, frameIdx);
		}
	}

	// レイトレパス実行
	if(m_audioRaytracingPass && pRayMng)
	{
		// Itemを取得する
		auto& audioItems = sceneData.Queues[(int)Render::QueueType::AudioRaytracing];
		if (!audioItems.empty())
		{
			// 前フレームのデータを消す
			if(m_audioRaytracingPass->Execute(pCmdList, pCurrFrameResource,*pRayMng))
			{
				// レイトレパスが実行されていたら通す
				if (m_hearingCSPass)
				{
					m_hearingCSPass->Execute(pCmdList, pCurrFrameResource,m_audioRaytracingPass.get());

					m_hearingCSPass->Reset(pCurrFrameResource);
				}
			}
		}
	}

	// 各パス実行
	for (auto& pass : m_passes)
	{
		// 各パスからキューを取得してItemを取り出す
		Render::QueueType targetQueue = pass->GetTargetQueue();
		const auto& renderItems = sceneData.Queues[(int)targetQueue];
		pass->Execute(pCmdList, pPipelineManager, pCurrFrameResource, pRTManager, renderItems);
	}

	// 3D Sprite
	if(m_sprite3DPass)
	{
		m_sprite3DPass->Execute(pCmdList, pPipelineManager,pRTManager, pCurrFrameResource);
	}

	// Effekseer 
	{
		pRTManager->BeginEffectPass(pCmdList);
		App::GetInstance().GetResourceManager().GetEffectManager().Draw();
		pRTManager->EndEffectPass(pCmdList);
	}

	// ポストプロセスが存在するならポストプロセス実行
	auto isActivePP = m_upPPManager->HasActivePasses();
	if (isActivePP)
	{
		m_upPPManager->Execute(pCmdList, pRTManager);
	}
	// ポストプロセス終了時にバックバッファに戻している

	// デバッグライン描画
	if (m_linePass)
	{
		m_linePass->Execute(pCmdList, pPipelineManager, pCurrFrameResource);
	}

	// 2Dテクスチャ・UI描画
	if (m_uiPass)
	{
		m_uiPass->Execute(pCmdList, pPipelineManager, pCurrFrameResource);
	}

	// リソースのリセット
	if (m_computeSkinningPass)
	{
		m_computeSkinningPass->Reset(pCurrFrameResource);
	}
	if (m_audioRaytracingPass)
	{
		m_audioRaytracingPass->Reset(pCurrFrameResource);
	}
	if (m_hearingCSPass)
	{
		m_hearingCSPass->ClearHearingTargets();
	}
}