#include "HearingCSPass.h"
#include "../../FrameResource/FrameResource.h"
#include "../AudioRaytracingPass/AudioRaytracingPass.h"
#include "../../Buffer/BufferPool/BufferPool.h"
#include <d3dx12.h>

HearingCSPass::HearingCSPass()
{}

HearingCSPass::~HearingCSPass()
{}

bool HearingCSPass::Init(PipelineManager * pPipelineManager, Engine::RootSignature::RootSigManager * pRootSigManager)
{
	// ルートシグネチャを取得
	m_pRootSig = pRootSigManager->Find("Hearing");

	if (!m_pRootSig) return false;

	// パイプラインの設定を作成
	PipelineManager::ComputePipelineDesc desc = {};

	auto& ShaderManager = App::GetInstance().GetResourceManager().GetShaderManager();

	// コンピュートシェーダー読み込み
	desc.CSID = ShaderManager.LoadShader("AudioHearing_CS.cso", Shader::Type::Compute);

	// 使用するルートシグネチャを設定
	desc.RootSig = m_pRootSig;

	// パイプラインステイトを取得
	m_pPSO = pPipelineManager->GetComputePSO(desc);

	return (m_pPSO != nullptr);
}

void HearingCSPass::Execute
(
	ID3D12GraphicsCommandList6* pCmdList, 
	FrameResource*				pCurrFrameResource,
	AudioRaytracingPass*		pARTPass
)
{
	// 音響レイトレの処理結果が無ければ実行しない
	if (!pARTPass) return;

	auto* pRayResultBuffer = pARTPass->GetAudioRayResultBuffer();

	if (!pRayResultBuffer) return;

	// 今回処理する音源数、音源ごとのレイの数、聴覚対象するを取得
	const uint32_t sourceCount	 = pARTPass->GetSourceCount();
	const uint32_t raysPerSource = pARTPass->GetRaysPerSource();
	const uint32_t listenerCount = static_cast<uint32_t>(m_hearingTargets.size());

	// 計算対象が存在しない場合は処理をスキップする
	if (sourceCount == 0 || raysPerSource == 0 || listenerCount == 0) return;

	// 今回のGPU計算結果に対応する聴覚対象数とGUIDを保存
	m_lastListenerCount = listenerCount;
	m_lastListenerGuids = m_hearingTargetGuids;

	// ReadbackBuffer作成
	EnsureReadbackBuffer();

	auto* pBufferPool = App::GetInstance().GetGraphics().GetBufferPool(Graphics::BUFFER_POOL_TYPE_GPU);

	// 聴覚対象の位置と聴取範囲を格納するGPUバッファ確保
	m_hearingTargetBuffer = pBufferPool->AllocBuffer(listenerCount, sizeof(HearingTargetData),Buffer::BufferType::Structured);

	// データを転送
	m_hearingTargetBuffer->UpdateRaw(m_hearingTargets.data(), sizeof(HearingTargetData) * m_hearingTargets.size());

	// 聴覚判定の計算結果を書き込むためのUAVバッファ確保
	m_hearingResultBuffer = pBufferPool->AllocBuffer(listenerCount, sizeof(HearingResult), Buffer::BufferType::RWStructured);

	// ヒープ設定
	ID3D12DescriptorHeap* heaps[] =
	{
		App::GetInstance().GetGraphics().GetDescriptorPool(Graphics::POOL_TYPE_RES)->GetHeap()
	};
	pCmdList->SetDescriptorHeaps(1, heaps);

	// 音響レイトレの結果を読み取れる状態に遷移する
	if(pRayResultBuffer->GetCurrentState() != D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE)
	{
		auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(
			pRayResultBuffer->GetResource(),
			pRayResultBuffer->GetCurrentState(),
			D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
		pCmdList->ResourceBarrier(1, &barrier);
		pRayResultBuffer->SetCurrentState(D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
	}

	// 聴覚判定結果の出力先を、シェーダーから書き込めるUAV状態にする
	if(m_hearingResultBuffer->GetCurrentState() != D3D12_RESOURCE_STATE_UNORDERED_ACCESS)
	{
		auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(
			m_hearingResultBuffer->GetResource(),
			m_hearingResultBuffer->GetCurrentState(),
			D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
		pCmdList->ResourceBarrier(1, &barrier);
		m_hearingResultBuffer->SetCurrentState(D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
	}

	// ルートシグネチャとPSO設定
	pCmdList->SetComputeRootSignature(m_pRootSig->Get());
	pCmdList->SetPipelineState(m_pPSO->GetPSO());

	// コンピュートシェーダーをディスパッチして、聞こえる音を計算
	DispatchComputeShader(pCmdList, pCurrFrameResource,pARTPass,sourceCount,listenerCount,raysPerSource);

	// 計算結果をコピー元として使える状態に遷移
	auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(
		m_hearingResultBuffer->GetResource(),
		m_hearingResultBuffer->GetCurrentState(),
		D3D12_RESOURCE_STATE_COPY_SOURCE);
	pCmdList->ResourceBarrier(1, &barrier);
	m_hearingResultBuffer->SetCurrentState(D3D12_RESOURCE_STATE_COPY_SOURCE);

	// GPU上の計算結果をReadback Bufferへコピー
	const UINT64 copySize = sizeof(HearingResult) * listenerCount;
	pCmdList->CopyBufferRegion(
		m_readbackBuffer.Get(),
		0,
		m_hearingResultBuffer->GetResource(),
		0,
		copySize);

	// 次回の計算でも使用できるようにバッファをUAV状態に戻す
	barrier = CD3DX12_RESOURCE_BARRIER::Transition(
		m_hearingResultBuffer->GetResource(),
		D3D12_RESOURCE_STATE_COPY_SOURCE,
		D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
	pCmdList->ResourceBarrier(1, &barrier);
	m_hearingResultBuffer->SetCurrentState(D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

	// 音響レイトレの結果を次の処理で書き込めるようにUAV状態に戻す
	barrier = CD3DX12_RESOURCE_BARRIER::Transition(
		pRayResultBuffer->GetResource(),
		D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
		D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
	pCmdList->ResourceBarrier(1, &barrier);
	pRayResultBuffer->SetCurrentState(D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

	// 新しい聴覚判定結果を取得する準備ができたことを記録
	m_hasNewResult = true;
}

void HearingCSPass::FetchResult(AudioRaytracingPass* pARTPass)
{
	// 読み戻し用のバッファが存在しない場合や、新しい結果がない場合は処理しない
	if (!m_readbackBuffer) return;
	if (!m_hasNewResult) return;

	// Execute()で保存した聴覚対象数を使用する
	const uint32_t listenerCount = m_lastListenerCount;

	if (listenerCount == 0) return;

	HearingResult* pData = nullptr;

	// CPU側から読み取る範囲を指定
	D3D12_RANGE readRange =
	{
		0,
		sizeof(HearingResult) * listenerCount
	};

	// Readback Bufferをマップし、GPUが書き込んだ計算結果にアクセスする
	auto hr = m_readbackBuffer->Map(
		0, &readRange, reinterpret_cast<void**>(&pData));

	if (FAILED(hr) || !pData) return;

	// 聴覚対象ごとに計算結果を処理する
	for (uint32_t listenerIdx = 0; listenerIdx < listenerCount; ++listenerIdx)
	{
		const HearingResult& result = pData[listenerIdx];

		// GPU計算時に保存したGUIDから、オブジェクトを特定
		const auto& guid = m_lastListenerGuids[listenerIdx];

		auto obj = App::GetInstance().GetSceneManager().GetCurrentScene()->FindObjectByGuid(guid);
		if (!obj) continue;

		// オブジェクトへ通知する聴覚情報を作成
		HearingSound sound;

		// 聞き取った音を順番に処理
		for (uint32_t soundIdx = 0; soundIdx < result.HeardCount; ++soundIdx)
		{
			const auto& gpuSound = result.Sounds[soundIdx];

			// 音源インデックスから元の音源情報を取得
			auto sourceSound = pARTPass->GetLastSourceSound(gpuSound.SoundIndex);

			// 対応する音源情報が存在しない場合はスキップする
			if (!sourceSound) continue;

			// GPUで計算した情報をCPU側の聴覚情報構造体へ変換
			sound.SourceSound		= sourceSound;
			sound.PerceivedVolume	= gpuSound.PerceivedVolume / 100.0f; // 計算用に入れていた補正を外す
			sound.SoundPos			= gpuSound.SoundPos;
			sound.HeardPos			= gpuSound.HeardPos;
			sound.PathCount			= gpuSound.PathCount;

			// 音の伝達経路をコピー
			for (uint32_t i = 0; i < sound.PathCount; ++i)
			{
				sound.SoundPath[i] = gpuSound.SoundPath[i];
			}

			// 今回取得した音を反射音として扱う
			sound.Type = HearingSoundType::Reflection;

			// 音の情報をオブジェクトへ通知
			obj->OnHearingSound(sound);
		}
	}

	// CPU側からの読み取りを終了
	D3D12_RANGE writeRange = { 0,0 };
	m_readbackBuffer->Unmap(0, &writeRange);

	// 今回の結果を処理済みにする
	m_hasNewResult = false;
}

void HearingCSPass::Reset(FrameResource* pCurrFrameResource)
{
	if (!pCurrFrameResource) return;

	auto* pBufferPool = App::GetInstance().GetGraphics().GetBufferPool(Graphics::BUFFER_POOL_TYPE_GPU);

	// 聴覚対象バッファをバッファプールへ返却
	if (m_hearingTargetBuffer)
	{
		pBufferPool->Free(m_hearingTargetBuffer, pCurrFrameResource);
		m_hearingTargetBuffer.reset();
	}

	// 聴覚判定結果バッファをバッファプールへ返却
	if (m_hearingResultBuffer)
	{
		pBufferPool->Free(m_hearingResultBuffer, pCurrFrameResource);
		m_hearingResultBuffer.reset();
	}
}

void HearingCSPass::AddHearingTarget(GameObject* pObj, float hearingRadius)
{
	// 登録上限を超える場合は追加しない
	if (m_hearingTargets.size() >= MAX_HEARING_TARGET_COUNT) return;

	// 無効なオブジェクトや非アクティブなオブジェクトは登録しない
	if (!pObj || !pObj->IsActive()) return;

	// オブジェクトの位置と聴取範囲を登録
	m_hearingTargets.push_back({ pObj->GetPos(),hearingRadius});

	// 計算結果を元のオブジェクトと紐づけるためのGUIDも保存
	m_hearingTargetGuids.push_back(pObj->GetGuid());
}

void HearingCSPass::ClearHearingTargets()
{
	m_hearingTargets.clear();
	m_hearingTargetGuids.clear();
}

void HearingCSPass::DispatchComputeShader
(
	ID3D12GraphicsCommandList6* pCmdList,
	FrameResource*				pCurrFrameResource,
	AudioRaytracingPass*		pRaytracingPass,
	uint32_t					sourceCount,
	uint32_t					listenerCount,
	uint32_t					raysPerSource
)
{
	// 現在のフレームに対応する音源バッファを選択するためのインデックスを取得
	const uint32_t frameIndex = pCurrFrameResource->GetFrameIndex();

	// パラメータ０に聴覚判定に必要なパラメータを設定
	pCmdList->SetComputeRoot32BitConstant(0, sourceCount,   0);						// 音源数
	pCmdList->SetComputeRoot32BitConstant(0, listenerCount, 1);						// 聴覚対象数
	pCmdList->SetComputeRoot32BitConstant(0, raysPerSource, 2);						// 音源ごとのレイの数
	pCmdList->SetComputeRoot32BitConstant(0, AudioRaytracingPass::MaxTraceNum, 3);	// レイトレースの最大反射回数

	// 書くバッファのディスクリプタインデックスを取得
	uint32_t audioRayResultBufferIdx = pRaytracingPass->GetAudioRayResultBufferIdx();
	uint32_t audioSourceBufferIdx    = pRaytracingPass->GetAudioSourceBufferIdx(frameIndex);

	uint32_t hearingTargetBufferIdx = m_hearingTargetBuffer->GetSRVDescriptorIndex();
	uint32_t hearingResultBufferIdx = m_hearingResultBuffer->GetUAVDescriptorIndex();

	// パラメータ１に各バッファのディスクリプタインデックスを設定
	pCmdList->SetComputeRoot32BitConstant(1, audioRayResultBufferIdx, 0);	// 音響レイトレ結果
	pCmdList->SetComputeRoot32BitConstant(1, audioSourceBufferIdx,    1);	// 音源情報
	pCmdList->SetComputeRoot32BitConstant(1, hearingTargetBufferIdx,  2);	// 聴覚対象情報
	pCmdList->SetComputeRoot32BitConstant(1, hearingResultBufferIdx,  3);	// 聴覚判定結果の出力先

	// １グループ当たり64スレッドとして、グループ数を計算
	uint32_t threadGroupCount = (listenerCount + 63) / 64;

	// コンピュートシェーダーを実行
	pCmdList->Dispatch(threadGroupCount, 1, 1);
}

void HearingCSPass::EnsureReadbackBuffer()
{
	// 最大聴覚対象数分の結果を格納できるサイズを計算
	const UINT64 bufferSize = sizeof(HearingResult) * MAX_HEARING_TARGET_COUNT;

	// すでに確保されている場合は再利用
	if (m_readbackBuffer) return;

	auto* pDevice = App::GetInstance().GetGraphics().GetDevice();

	// CPうから読み取るためのReadback ヒープを指定
	D3D12_HEAP_PROPERTIES heapProps = {};
	heapProps.Type = D3D12_HEAP_TYPE_READBACK;

	// バッファリソースの設定
	D3D12_RESOURCE_DESC desc = {};
	desc.Dimension			= D3D12_RESOURCE_DIMENSION_BUFFER;
	desc.Width				= bufferSize;
	desc.Height				= 1;
	desc.DepthOrArraySize	= 1;
	desc.MipLevels			= 1;
	desc.Format				= DXGI_FORMAT_UNKNOWN;
	desc.SampleDesc.Count	= 1;
	desc.Layout				= D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
	desc.Flags				= D3D12_RESOURCE_FLAG_NONE;

	// Readback Bufferを作成
	auto hr = pDevice->CreateCommittedResource(
		&heapProps,
		D3D12_HEAP_FLAG_NONE,
		&desc,
		D3D12_RESOURCE_STATE_COPY_DEST,
		nullptr,
		IID_PPV_ARGS(&m_readbackBuffer));

	assert(SUCCEEDED(hr));
}
