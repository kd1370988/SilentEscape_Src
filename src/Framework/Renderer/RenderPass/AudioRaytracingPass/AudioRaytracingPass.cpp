#include "AudioRaytracingPass.h"
#include "../../Raytracing/RaytracingManager.h"
#include "../../FrameResource/FrameResource.h"
#include "../../Buffer/BufferPool/BufferPool.h"
#include <d3dx12.h>

namespace
{
	// 線分の始点・終点と任意の点を受け取り、点から線分までの距離を返す
	float DistancePointToSegent(
		const DirectX::SimpleMath::Vector3& point,
		const DirectX::SimpleMath::Vector3& start,
		const DirectX::SimpleMath::Vector3& end
	)
	{
		DirectX::SimpleMath::Vector3 segment = end - start;

		float lengthSq = segment.LengthSquared();

		if (lengthSq < 0.0001f)
		{
			return (point - start).Length();
		}

		float t = (point - start).Dot(segment) / lengthSq;

		t = std::clamp(t, 0.0f, 1.0f);

		DirectX::SimpleMath::Vector3 closest = start + segment * t;

		return (point - closest).Length();
	}
}

AudioRaytracingPass::AudioRaytracingPass(ID3D12Device5* pDevice, ID3D12RootSignature* globalRootSig)
	:m_pDevice5(pDevice),m_rtRootSignature(globalRootSig)
{
	auto& shaderMana = App::GetInstance().GetResourceManager().GetShaderManager();

	auto csoID   = shaderMana.LoadShader("Audio_Raytracing.cso", Shader::Type::Raytracing);
	auto csoData = shaderMana.GetShader(csoID)->GetBytecode();
	CreateRaytracingPipelineState(globalRootSig, csoData);

	BuildShaderBindingTable();

	UINT64 bufferSize = sizeof(AudioRayResult) * m_maxRayCount;

	// 読み戻し用バッファ
	if (!m_readbackBuffer)
	{
		D3D12_HEAP_PROPERTIES heapProps = {};
		heapProps.Type = D3D12_HEAP_TYPE_READBACK;

		D3D12_RESOURCE_DESC desc = {};
		desc.Dimension		  = D3D12_RESOURCE_DIMENSION_BUFFER;
		desc.Width			  = bufferSize;
		desc.Height			  = 1;
		desc.DepthOrArraySize = 1;
		desc.MipLevels		  = 1;
		desc.Format			  = DXGI_FORMAT_UNKNOWN;
		desc.SampleDesc.Count = 1;
		desc.Layout			  = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
		desc.Flags			  = D3D12_RESOURCE_FLAG_NONE;

		auto hr = m_pDevice5->CreateCommittedResource(
			&heapProps,
			D3D12_HEAP_FLAG_NONE,
			&desc,
			D3D12_RESOURCE_STATE_COPY_DEST,
			nullptr,
			IID_PPV_ARGS(&m_readbackBuffer));

		if (FAILED(hr))
		{
			assert(false && "Readback Buffer Create Error");
		}
	}

	Engine::Core::DebugUIManager::GetInstance().Register("Raytracing", [this]() {
		this->DrawDebugLines();
		});
}

AudioRaytracingPass::~AudioRaytracingPass()
{
	m_audioSourceDataList.clear();
	m_lineData.clear();
}

bool AudioRaytracingPass::Execute(ID3D12GraphicsCommandList6* pCmdList, FrameResource* pCurrFrameResource, const RaytracingManager& rayManager)
{
	// 音源登録されていなければパスをスキップ
	if (m_audioSourceDataList.empty())return false;

	// インターバルを開けて計算する
	++m_audioRTFrameCounter;
	if (m_audioRTFrameCounter < AUDIO_RT_INTERVAL) return false;
	m_audioRTFrameCounter = 0;

	uint32_t frameIndex = pCurrFrameResource->GetFrameIndex();

	// TALSのGPUアドレスを取得
	D3D12_GPU_VIRTUAL_ADDRESS tlasAddress = rayManager.GetTLASAddress(frameIndex);
	if (tlasAddress == 0)return false;

	// 音源データの初期化＋GPU転送
	m_sourceCount = static_cast<uint32_t>(m_audioSourceDataList.size());
	if (m_sourceCount == 0) return false;

	m_raysPerSource = std::max(1u, m_maxRayCount / static_cast<uint32_t>(m_sourceCount));

	auto* pBufferPool = App::GetInstance().GetGraphics().GetBufferPool(Graphics::BUFFER_POOL_TYPE_GPU);

	m_audioRayResultBuffer = pBufferPool->AllocBuffer(m_maxRayCount, sizeof(AudioRayResult));
	if (m_audioRayResultBuffer->GetCurrentState() != D3D12_RESOURCE_STATE_UNORDERED_ACCESS)
	{
		// Barrier遷移
		auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(m_audioRayResultBuffer->GetResource(),
			m_audioRayResultBuffer->GetCurrentState(),
			D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
		pCmdList->ResourceBarrier(1, &barrier);
		m_audioRayResultBuffer->SetCurrentState(D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
	}

	if (m_audioSourceDataBuffer[frameIndex].GetResource() == nullptr || m_audioSourceDataBuffer[frameIndex].GetCount() != m_sourceCount)
	{
		auto pPool	 = App::GetInstance().GetGraphics().GetDescriptorPool(Graphics::POOL_TYPE_RES);
		auto pDevice = App::GetInstance().GetGraphics().GetDevice();
		m_audioSourceDataBuffer[frameIndex].Init(pDevice, pPool, m_sourceCount, sizeof(AudioSourceData));
	}
	// GPUへコピー
	m_audioSourceDataBuffer[frameIndex].Update(m_audioSourceDataList);

	// ヒープをセット
	ID3D12DescriptorHeap* heaps[] =
	{
		App::GetInstance().GetGraphics().GetDescriptorPool(Graphics::POOL_TYPE_RES)->GetHeap()
	};
	pCmdList->SetDescriptorHeaps(_countof(heaps), heaps);

	// PSOとルートシグネチャをセット
	pCmdList->SetPipelineState1(m_rtStateObject.Get());
	pCmdList->SetComputeRootSignature(m_rtRootSignature.Get());
	pCmdList->SetComputeRootShaderResourceView(0, tlasAddress);

	if (m_audioRayResultBuffer)
	{
		pCmdList->SetComputeRootUnorderedAccessView(1, m_audioRayResultBuffer->GetGPUVirtualAddress());
	}

	auto	 materialBufferIdx		= App::GetInstance().GetRenderer().GetMaterialManager()->GetMaterialBufferDescriptorIndex();
	auto	 geometryBufferIdx		= rayManager.GetGeometryDataBufferIdx(frameIndex);
	uint32_t audioSourceBufferIdx	= m_audioSourceDataBuffer[frameIndex].GetSRVDescriptorIndex();

	pCmdList->SetComputeRoot32BitConstant(2, materialBufferIdx, 0);
	pCmdList->SetComputeRoot32BitConstant(2, geometryBufferIdx, 1);
	pCmdList->SetComputeRoot32BitConstant(2, audioSourceBufferIdx, 2);

	// DispatchRaysの幅を音源ごとのレイの数、高さを音源数に設定
	m_dispatchDesc.Width	= m_raysPerSource;
	m_dispatchDesc.Height	= static_cast<UINT>(m_sourceCount);
	m_dispatchDesc.Depth	= 1;

	pCmdList->DispatchRays(&m_dispatchDesc);

	m_lastSourceCount	= m_sourceCount;
	m_lastRaysPerSource = m_raysPerSource;
	m_lastLineData		= m_lineData;
	m_lastSourceSounds  = m_audioSoundList;

	// 新しい結果
	m_hasNewResult = true;

	// コピーできるように状態を遷移
	D3D12_RESOURCE_BARRIER barrier = {};
	barrier.Type					= D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Transition.pResource	= m_audioRayResultBuffer->GetResource();
	barrier.Transition.StateBefore	= D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
	barrier.Transition.StateAfter	= D3D12_RESOURCE_STATE_COPY_SOURCE;
	barrier.Transition.Subresource	= D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	pCmdList->ResourceBarrier(1, &barrier);

	m_audioSourceDataList.clear();
	m_audioSoundList.clear();

	// UAVからReadbackへデータコピー
	pCmdList->CopyResource(m_readbackBuffer.Get(), m_audioRayResultBuffer->GetResource());

	std::swap(barrier.Transition.StateBefore, barrier.Transition.StateAfter);
	pCmdList->ResourceBarrier(1, &barrier);

	m_lineData.clear();

	return true;
}

void AudioRaytracingPass::Reset(FrameResource* pCurrFrameResource)
{
	if (!m_audioRayResultBuffer) return;

	auto* pBufferPool = App::GetInstance().GetGraphics().GetBufferPool(Graphics::BUFFER_POOL_TYPE_GPU);

	pBufferPool->Free(m_audioRayResultBuffer, pCurrFrameResource);

	m_audioRayResultBuffer.reset();
}

void AudioRaytracingPass::FetchResult()
{
	if (!m_readbackBuffer)return;
	if (!m_hasNewResult)return;
	if (!m_isDebugDrawEnabled) return;

	m_debugLines.clear();

	uint32_t sourceCount	= m_lastSourceCount;
	uint32_t raysPerSource	= m_lastRaysPerSource;
	uint32_t totalRays		= raysPerSource * sourceCount;

	if (sourceCount == 0 || raysPerSource == 0) return;

	if (m_lastLineData.size() < sourceCount)
	{
		m_hasNewResult = false;
		return;
	}

	AudioRayResult* pCapturedData	= nullptr;
	D3D12_RANGE		readRange		= { 0,sizeof(AudioRayResult) * totalRays };

	assert(sizeof(AudioRayResult) * totalRays <= m_readbackBuffer->GetDesc().Width * m_readbackBuffer->GetDesc().Height);

	m_readbackBuffer->Map(0, &readRange, reinterpret_cast<void**>(&pCapturedData));

	if (pCapturedData)
	{
		// 音源数（Y軸）とレイ本数（X軸）の2次元ループに展開
		for (uint32_t sourceIdx = 0; sourceIdx < sourceCount; ++sourceIdx)
		{
			// このレイの塊（グループ）に対応する音源の実際の位置を取得
			DirectX::SimpleMath::Vector3 sourcePos   = m_lastLineData[sourceIdx].StartPos;
			DirectX::SimpleMath::Color	 sourceColor = m_lastLineData[sourceIdx].Color;

			// 画面がデバッグ線で埋め尽くされないようにステップ幅を計算
			uint32_t step = std::max(1u, raysPerSource / m_rayStepCount);

			for (uint32_t rayIdx = 0; rayIdx < raysPerSource; rayIdx += step)
			{
				// HLSLの「globalIndex」と完全に一致するフラットインデックスを計算
				uint32_t globalIndex = sourceIdx * raysPerSource + rayIdx;

				AudioRayResult result = pCapturedData[globalIndex];

				if (result.IsHit)
				{
					// 最初の発射点を、この音源の固有位置に動的リセット！
					DirectX::SimpleMath::Vector3 lastPos = sourcePos;

					for (uint32_t j = 0; j < MaxTraceNum; ++j)
					{
						const auto& currentPos = result.HitPosition[j];

						if (currentPos.LengthSquared() <= 0.0001f) continue;

						float volume = std::clamp(result.HitVolume[j] / 100.0f, 0.0f, 1.0f);

						m_debugLines.push_back({ lastPos,currentPos,sourceColor * volume });

						lastPos = currentPos;
					}
				}
			}
		}

		D3D12_RANGE writeRange = { 0,0 };
		m_readbackBuffer->Unmap(0, &writeRange);
	}
	m_hasNewResult = false;
}

void AudioRaytracingPass::SetAudioSourceData
(
	const DirectX::SimpleMath::Vector3& pos,
	float								vol,
	const DirectX::SimpleMath::Vector3& dir, 
	float								ConeAng, 
	const DirectX::SimpleMath::Color&	color,
	const std::shared_ptr<Sound>&		sound
)
{
	m_lineData.push_back({ pos,color ,vol});

	AudioSourceData data;
	data.Position = pos;
	data.Volume	  = vol;

	data.Direction = dir;
	data.Direction.Normalize();

	float radianAng	  = DirectX::XMConvertToRadians(ConeAng);
	data.CosConeAngle = cosf(radianAng);

	m_audioSourceDataList.push_back(data);

	m_audioSoundList.push_back(sound);
}

void AudioRaytracingPass::CreateRaytracingPipelineState(ID3D12RootSignature* globalRootSig, D3D12_SHADER_BYTECODE csoData)
{
	assert(csoData.pShaderBytecode != nullptr && "csoData null");
	assert(csoData.BytecodeLength > 0 && "csoData size 0");

	assert(m_pDevice5 != nullptr && "Device is null");
	assert(globalRootSig != nullptr && "RootSig is null");

	if (!App::GetInstance().GetGraphics().IsSupportRaytracing())
	{
		assert(false && "Raytracing No Support");
	}

	assert(globalRootSig != nullptr && "RootSig None");

	// サブオブジェクト設定をメモリに一時保存
	std::vector<D3D12_STATE_SUBOBJECT> subobjects;
	subobjects.reserve(10);

	// DXILライブラリ設定
	D3D12_DXIL_LIBRARY_DESC dxilLibDesc = {};
	dxilLibDesc.DXILLibrary = csoData;

	// 配列を定義
	D3D12_EXPORT_DESC exports[] =
	{
		{ L"MiniRayGen",	 nullptr, D3D12_EXPORT_FLAG_NONE },
		{ L"MiniClosestHit", nullptr, D3D12_EXPORT_FLAG_NONE },
		{ L"MiniMiss",		 nullptr, D3D12_EXPORT_FLAG_NONE }
	};
	dxilLibDesc.pExports	= exports;
	dxilLibDesc.NumExports	= _countof(exports);

	D3D12_STATE_SUBOBJECT dxilSubobject = {};
	dxilSubobject.Type	= D3D12_STATE_SUBOBJECT_TYPE_DXIL_LIBRARY;
	dxilSubobject.pDesc = &dxilLibDesc;
	subobjects.push_back(dxilSubobject);

	// ヒットグループ設定
	D3D12_HIT_GROUP_DESC hitGroupDesc = {};
	hitGroupDesc.HitGroupExport			= L"MyHitGroup";
	hitGroupDesc.Type					= D3D12_HIT_GROUP_TYPE_TRIANGLES;
	hitGroupDesc.ClosestHitShaderImport = L"MiniClosestHit";

	D3D12_STATE_SUBOBJECT hitGroupSubobject = {};
	hitGroupSubobject.Type	= D3D12_STATE_SUBOBJECT_TYPE_HIT_GROUP;
	hitGroupSubobject.pDesc = &hitGroupDesc;
	subobjects.push_back(hitGroupSubobject);

	// シェーダー設定
	static D3D12_RAYTRACING_SHADER_CONFIG shaderConfig = {};
	shaderConfig.MaxPayloadSizeInBytes	 = sizeof(AudioPayload);
	shaderConfig.MaxAttributeSizeInBytes = D3D12_RAYTRACING_MAX_ATTRIBUTE_SIZE_IN_BYTES;

	D3D12_STATE_SUBOBJECT configSubobject = {};
	configSubobject.Type  = D3D12_STATE_SUBOBJECT_TYPE_RAYTRACING_SHADER_CONFIG;
	configSubobject.pDesc = &shaderConfig;
	subobjects.push_back(configSubobject);

	// パイプライン設定
	D3D12_RAYTRACING_PIPELINE_CONFIG pipelineConfig = {};
	pipelineConfig.MaxTraceRecursionDepth = MaxTraceNum;

	D3D12_STATE_SUBOBJECT pipeSubobject = {};
	pipeSubobject.Type	= D3D12_STATE_SUBOBJECT_TYPE_RAYTRACING_PIPELINE_CONFIG;
	pipeSubobject.pDesc = &pipelineConfig;
	subobjects.push_back(pipeSubobject);

	// グローバルルートシグネチャ設定
	D3D12_GLOBAL_ROOT_SIGNATURE globalRootSignatureDesc = {};
	globalRootSignatureDesc.pGlobalRootSignature = globalRootSig;

	D3D12_STATE_SUBOBJECT rootSigSubobject = {};
	rootSigSubobject.Type  = D3D12_STATE_SUBOBJECT_TYPE_GLOBAL_ROOT_SIGNATURE;
	rootSigSubobject.pDesc = &globalRootSignatureDesc;
	subobjects.push_back(rootSigSubobject);

	// パイプライン状態オブジェクトの構築
	D3D12_STATE_OBJECT_DESC stateObjectDesc = {};
	stateObjectDesc.Type		  = D3D12_STATE_OBJECT_TYPE_RAYTRACING_PIPELINE;
	stateObjectDesc.pSubobjects   = subobjects.data();
	stateObjectDesc.NumSubobjects = static_cast<UINT>(subobjects.size());

	auto hr = m_pDevice5->CreateStateObject(&stateObjectDesc, IID_PPV_ARGS(&m_rtStateObject));
	if (FAILED(hr))
	{
		assert(false && "Raytracing Error");
	}
}

void AudioRaytracingPass::BuildShaderBindingTable()
{
	assert(m_rtStateObject != nullptr && "Pipeline State Object is null");

	ComPtr<ID3D12StateObjectProperties> stateObjectProps;
	m_rtStateObject.As(&stateObjectProps);

	void* rayGenShaderIdentifier   = stateObjectProps->GetShaderIdentifier(L"MiniRayGen");
	void* missShaderIdentifier     = stateObjectProps->GetShaderIdentifier(L"MiniMiss");
	void* hitGroupShaderIdentifier = stateObjectProps->GetShaderIdentifier(L"MyHitGroup");

	// 各レコードのサイズ
	UINT shaderIdentifierSize = D3D12_SHADER_IDENTIFIER_SIZE_IN_BYTES;
	UINT recordSize			  = (shaderIdentifierSize + 63) & ~63;				// 64バイトアライメント

	// バッファを生成
	UINT64 sbtBufferSize = recordSize * 3;
	m_sbtBuffer = RaytracingManager::CreateBuffer(
		m_pDevice5.Get(),
		sbtBufferSize,
		D3D12_RESOURCE_FLAG_NONE,
		D3D12_RESOURCE_STATE_GENERIC_READ);

	// CPU側からデータ書き込み
	uint8_t* pData = nullptr;
	m_sbtBuffer->Map(0, nullptr, reinterpret_cast<void**>(&pData));

	// RayGen レコード書き込み
	memcpy(pData, rayGenShaderIdentifier, shaderIdentifierSize);
	pData += recordSize;

	// Miss レコード書き込み
	memcpy(pData, missShaderIdentifier, shaderIdentifierSize);
	pData += recordSize;

	// HitGroup レコード書き込み
	memcpy(pData, hitGroupShaderIdentifier, shaderIdentifierSize);

	m_sbtBuffer->Unmap(0, nullptr);

	// DispatchRays に渡す設定構造体を作る
	D3D12_GPU_VIRTUAL_ADDRESS sbtAddress = m_sbtBuffer->GetGPUVirtualAddress();

	// RayGenの設定
	m_dispatchDesc.RayGenerationShaderRecord.StartAddress = sbtAddress;
	m_dispatchDesc.RayGenerationShaderRecord.SizeInBytes  = recordSize;

	// Missの設定
	m_dispatchDesc.MissShaderTable.StartAddress  = sbtAddress + recordSize;
	m_dispatchDesc.MissShaderTable.SizeInBytes   = recordSize;
	m_dispatchDesc.MissShaderTable.StrideInBytes = recordSize;

	// HitGroupの設定
	m_dispatchDesc.HitGroupTable.StartAddress  = sbtAddress + (recordSize * 2);
	m_dispatchDesc.HitGroupTable.SizeInBytes   = recordSize;
	m_dispatchDesc.HitGroupTable.StrideInBytes = recordSize;

	// シミュレーション回数
	m_dispatchDesc.Width  = m_maxRayCount;
	m_dispatchDesc.Height = 1;
	m_dispatchDesc.Depth  = 1;
}

void AudioRaytracingPass::DrawDebugLines()
{
	ImGui::Begin("RayDebug");
	{
		ImGui::Checkbox("Draw Audio Raytracing", &m_isDebugDrawEnabled);

		std::string totalRayCount = "Total Ray Count : " + std::to_string(m_debugLines.size());
		ImGui::Text(totalRayCount.c_str());

		ImGui::DragInt("Draw Ray Step Count", &m_rayStepCount, 1.0f, 1, 1000);

		if (m_isDebugDrawEnabled)
		{
			auto& renderer = App::GetInstance().GetRenderer();

			for (const auto& line : m_debugLines)
			{
				renderer.AddLine(line.StartPos, line.EndPos, line.Color);
			}
		}
	}
	ImGui::End();
}
