#include "ComputeSkinningPass.h"
#include "../../RenderConstants/RenderConstants.h"
#include "../../Pipeline/PipelineState.h"
#include "../../FrameResource/FrameResource.h"
#include "../../Buffer/BufferPool/BufferPool.h"
#include <d3dx12.h>

ComputeSkinningPass::ComputeSkinningPass()
{
}

ComputeSkinningPass::~ComputeSkinningPass()
{
}

bool ComputeSkinningPass::Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager)
{
	// ルートシグネチャを取得
	m_pRootSig = pRootSigManager->Find("ComputeSkinning");
	if (!m_pRootSig)
	{
		return false;
	}

	// パイプライン設定
	PipelineManager::ComputePipelineDesc desc = {};
	auto& shaderMng = App::GetInstance().GetResourceManager().GetShaderManager();

	desc.CSID	 = shaderMng.LoadShader("ComputeSkinning_CS.cso", Shader::Type::Compute);
	desc.RootSig = m_pRootSig;

	m_pPSO = pPipelineManager->GetComputePSO(desc);

	return (m_pPSO != nullptr);
}

void ComputeSkinningPass::Execute
(
	ID3D12GraphicsCommandList6* pCmdList,
	FrameResource*				pCurrFrameResource,
	Render::SceneData&			sceneData
)
{
	ID3D12DescriptorHeap* heaps[] =
	{
		App::GetInstance().GetGraphics().GetDescriptorPool(Graphics::POOL_TYPE_RES)->GetHeap()
	};
	pCmdList->SetDescriptorHeaps(1, heaps);

	pCmdList->SetComputeRootSignature(m_pRootSig->Get());
	pCmdList->SetPipelineState(m_pPSO->GetPSO());

	auto*    pBufferPool = App::GetInstance().GetGraphics().GetBufferPool(Graphics::BUFFER_POOL_TYPE_GPU);
	uint32_t drawIndex   = 0;

	auto ProcessQueue = [&](Render::QueueType queueType)
		{
			auto& queue = sceneData.Queues[(int)queueType];

			for (auto& item : queue)
			{
				if (!item.pCurrentMatrices || !item.pModelBones) continue;

				uint32_t vertexCount = item.Mesh->GetVerticesBuffer().GetCount();
				auto	 pBuffer	 = pBufferPool->AllocBuffer(vertexCount, sizeof(SkinnedVertex));

				if (!pBuffer)
				{
					Engine::Core::DebugUIManager::GetInstance().AddLog("[ERROR] ComputeSkinningPass : Failed to allocate skinned vertex buffer.");
					continue;
				}

				m_activeBuffers.push_back(pBuffer);
				item.pSkinnedVertexBuffer = pBuffer;

				if (pBuffer->GetCurrentState() != D3D12_RESOURCE_STATE_UNORDERED_ACCESS)
				{
					D3D12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(
						pBuffer->GetResource(),
						pBuffer->GetCurrentState(),
						D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
					pCmdList->ResourceBarrier(1, &barrier);
					pBuffer->SetCurrentState(D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
				}

				DispatchComputeShader(pCmdList, item, pBuffer, pCurrFrameResource, drawIndex);

				++drawIndex;
			}
		};

	ProcessQueue(Render::QueueType::Opaque);
	ProcessQueue(Render::QueueType::CloseRaytracing);
	ProcessQueue(Render::QueueType::Unlit);
	ProcessQueue(Render::QueueType::DynamicCSM);

	// 計算結果を書き込み完了保証のためのBarrier
	D3D12_RESOURCE_BARRIER uavBarrier = {};
	uavBarrier.Type			 = D3D12_RESOURCE_BARRIER_TYPE_UAV;
	uavBarrier.Flags		 = D3D12_RESOURCE_BARRIER_FLAG_NONE;
	uavBarrier.UAV.pResource = nullptr;

	pCmdList->ResourceBarrier(1, &uavBarrier);

	// SRVに状態遷移
	std::vector<D3D12_RESOURCE_BARRIER> transitionBarriers;
	transitionBarriers.reserve(m_activeBuffers.size());

	for (auto& pBuffer : m_activeBuffers)
	{
		if (pBuffer && pBuffer->GetCurrentState() == D3D12_RESOURCE_STATE_UNORDERED_ACCESS)
		{
			D3D12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(
				pBuffer->GetResource(),
				D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
				D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE);
			transitionBarriers.push_back(barrier);
			pBuffer->SetCurrentState(D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE);
		}
	}

	if (!transitionBarriers.empty())
	{
		pCmdList->ResourceBarrier(static_cast<UINT>(transitionBarriers.size()), transitionBarriers.data());
	}
}

void ComputeSkinningPass::Reset(FrameResource* pCurrFrameResource)
{
	auto* pBufferPool = App::GetInstance().GetGraphics().GetBufferPool(Graphics::BUFFER_POOL_TYPE_GPU);
	for (auto& pBuffer : m_activeBuffers)
	{
		pBufferPool->Free(pBuffer,pCurrFrameResource);
	}
	m_activeBuffers.clear();
}

void ComputeSkinningPass::DispatchComputeShader
(
	ID3D12GraphicsCommandList6* pCmdList,
	const Render::Item&			item,
	std::shared_ptr<Buffer>		pOutputBuffer,
	FrameResource*				pCurrFrameResource,
	uint32_t					drawIndex
)
{
	// ボーン行列の計算
	Engine::RenderConstants::CbSkinning cbSkinning = {};

	const auto& currentMatrices = *item.pCurrentMatrices;
	const auto& modelBones		= *item.pModelBones;
	size_t boneCount = std::min(modelBones.size(), size_t(256));

	for (size_t b = 0; b < boneCount; ++b)
	{
		int nodeIdx = modelBones[b].NodeIndex;

		if (nodeIdx >= 0 && nodeIdx < currentMatrices.size())
		{
			cbSkinning.BoneMatrices[b] = modelBones[b].InverseBindMatrix * currentMatrices[nodeIdx];
		}
		else
		{
			cbSkinning.BoneMatrices[b] = DirectX::SimpleMath::Matrix::Identity;
		}
	}

	pCurrFrameResource->GetSkinningCB().UpdateBuffer(drawIndex, cbSkinning);

	D3D12_GPU_VIRTUAL_ADDRESS cbAddress = pCurrFrameResource->GetSkinningCB().GetGPUAddress(drawIndex);

	// バインド
	pCmdList->SetComputeRootConstantBufferView(0, cbAddress);

	uint32_t inSrvIdx = item.Mesh->GetVerticesBuffer().GetSRVDescriptorIndex();
	pCmdList->SetComputeRoot32BitConstant(1, inSrvIdx, 0);

	uint32_t outUavIdx = pOutputBuffer->GetUAVDescriptorIndex();
	pCmdList->SetComputeRoot32BitConstant(1, outUavIdx, 1);

	uint32_t vertexCount = item.Mesh->GetVerticesBuffer().GetCount();
	pCmdList->SetComputeRoot32BitConstant(1, vertexCount, 2);

	// ディスパッチ
	// 1スレッドグループ当たり64スレッドで計算
	uint32_t threadGroupCount = (vertexCount + 63) / 64;

	pCmdList->Dispatch(threadGroupCount, 1, 1);
}
