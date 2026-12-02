#include "CloseRayLightingPass.h"
#include "../../../Raytracing/RaytracingManager.h"
#include "../../../RenderTargetManager/RenderTargetManager.h"
#include "../../../FrameResource/FrameResource.h"

struct ShadowPayload
{
	uint32_t IsHit;
	DirectX::SimpleMath::Vector3 Normal;
	DirectX::SimpleMath::Vector3 WorldPos;
	uint32_t MaterialIndex;
};

CloseRayLightingPass::CloseRayLightingPass(RaytracingManager* pRayManager, ID3D12Device5* pDevice)
	:m_pRayManager(pRayManager)
	,m_pDevice5(pDevice)
{
}

CloseRayLightingPass::~CloseRayLightingPass()
{
}

void CloseRayLightingPass::Execute
(
	ID3D12GraphicsCommandList6* pCmdList,
	PipelineManager*			pPipelineManager,
	FrameResource*				pCurrFrameResource,
	RenderTargetManager*		pRTManager,
	const std::vector<Render::Item>& renderItems
)
{
	if (renderItems.empty()) return;

	uint32_t frameIndex = pCurrFrameResource->GetFrameIndex();

	// TALSのGPUアドレスを取得
	D3D12_GPU_VIRTUAL_ADDRESS tlasAddress = m_pRayManager->GetTLASAddress(frameIndex);
	if (tlasAddress == 0)return;

	// 現在の画面解像度を取得
	uint32_t currentWidth  = (uint32_t)pRTManager->GetGBuffer(0)->GetDesc().Width;
	uint32_t currentHeight = (uint32_t)pRTManager->GetGBuffer(0)->GetDesc().Height;

	// 画面サイズが変わっていれば変更する
	if (m_width != currentWidth || m_height != currentHeight)
	{
		m_width					= currentWidth;
		m_height				= currentHeight;
		m_dispatchDesc.Width	= m_width;
		m_dispatchDesc.Height	= m_height;
	}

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

	auto materialBufferIdx = App::GetInstance().GetRenderer().GetMaterialManager()->GetMaterialBufferDescriptorIndex();
	auto geometryBufferIdx = m_pRayManager->GetGeometryDataBufferIdx(frameIndex);

	auto gBufferIndices			= pRTManager->GetGBufferIndices();
	auto lightingOutputUAVIdx	= pRTManager->GetRayLighting()->GetHandleUAV().GetIndex();

	uint32_t configData[9];
	configData[0] = materialBufferIdx;
	configData[1] = geometryBufferIdx;
	configData[2] = gBufferIndices.AlbedoIdx;
	configData[3] = gBufferIndices.NormalIdx;
	configData[4] = gBufferIndices.MetallicIdx;
	configData[5] = gBufferIndices.DepthIdx;
	configData[6] = App::GetInstance().GetSceneManager().GetCurrentScene()->GetIBLTextureIndex();
	configData[7] = pRTManager->GetReflectionMap()->GetHandleSRV().GetIndex();
	configData[8] = lightingOutputUAVIdx;

	pCmdList->SetComputeRoot32BitConstants(1, 9,&configData, 0);

	pCmdList->SetComputeRootConstantBufferView(2, pCurrFrameResource->GetCameraCB().GetGPUAddress(0));
	pCmdList->SetComputeRootConstantBufferView(3, pCurrFrameResource->GetDirLightCB().GetGPUAddress(0));
	pCmdList->SetComputeRootConstantBufferView(4, pCurrFrameResource->GetAmbientCB().GetGPUAddress(0));

	pCmdList->SetComputeRootConstantBufferView(5, pCurrFrameResource->GetPointLightsCB().GetGPUAddress(0));
	pCmdList->SetComputeRootConstantBufferView(6, pCurrFrameResource->GetSpotLightsCB().GetGPUAddress(0));
	pCmdList->SetComputeRootConstantBufferView(7, pCurrFrameResource->GetCapsuleLightsCB().GetGPUAddress(0));

	pCmdList->DispatchRays(&m_dispatchDesc);
}

bool CloseRayLightingPass::Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager)
{
	m_rtRootSignature = pRootSigManager->Find("LightingRaytracing")->Get();
	if (!m_rtRootSignature)
	{
		return false;
	}

	auto& shaderMana = App::GetInstance().GetResourceManager().GetShaderManager();

	auto csoID	 = shaderMana.LoadShader("Lighting_Raytracing.cso", Shader::Type::Raytracing);
	auto csoData = shaderMana.GetShader(csoID)->GetBytecode();
	CreateRaytracingPipelineState(m_rtRootSignature.Get(), csoData);

	m_width  = App::GetInstance().GetGraphics().GetWidth();
	m_height = App::GetInstance().GetGraphics().GetHeight();
	BuildShaderBindingTable();
	return true;
}

void CloseRayLightingPass::CreateRaytracingPipelineState(ID3D12RootSignature* globalRootSig, D3D12_SHADER_BYTECODE csoData)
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
	dxilLibDesc.pExports   = exports;
	dxilLibDesc.NumExports = _countof(exports);

	D3D12_STATE_SUBOBJECT dxilSubobject = {};
	dxilSubobject.Type  = D3D12_STATE_SUBOBJECT_TYPE_DXIL_LIBRARY;
	dxilSubobject.pDesc = &dxilLibDesc;
	subobjects.push_back(dxilSubobject);

	// ヒットグループ設定
	D3D12_HIT_GROUP_DESC hitGroupDesc = {};
	hitGroupDesc.HitGroupExport			= L"MyHitGroup";
	hitGroupDesc.Type					= D3D12_HIT_GROUP_TYPE_TRIANGLES;
	hitGroupDesc.ClosestHitShaderImport = L"MiniClosestHit";

	D3D12_STATE_SUBOBJECT hitGroupSubobject = {};
	hitGroupSubobject.Type  = D3D12_STATE_SUBOBJECT_TYPE_HIT_GROUP;
	hitGroupSubobject.pDesc = &hitGroupDesc;
	subobjects.push_back(hitGroupSubobject);

	// シェーダー設定
	static D3D12_RAYTRACING_SHADER_CONFIG shaderConfig = {};
	shaderConfig.MaxPayloadSizeInBytes	 = sizeof(ShadowPayload);
	shaderConfig.MaxAttributeSizeInBytes = D3D12_RAYTRACING_MAX_ATTRIBUTE_SIZE_IN_BYTES;

	D3D12_STATE_SUBOBJECT configSubobject = {};
	configSubobject.Type	= D3D12_STATE_SUBOBJECT_TYPE_RAYTRACING_SHADER_CONFIG;
	configSubobject.pDesc	= &shaderConfig;
	subobjects.push_back(configSubobject);

	// パイプライン設定
	D3D12_RAYTRACING_PIPELINE_CONFIG pipelineConfig = {};
	pipelineConfig.MaxTraceRecursionDepth = 1;

	D3D12_STATE_SUBOBJECT pipeSubobject = {};
	pipeSubobject.Type	= D3D12_STATE_SUBOBJECT_TYPE_RAYTRACING_PIPELINE_CONFIG;
	pipeSubobject.pDesc = &pipelineConfig;
	subobjects.push_back(pipeSubobject);

	// グローバルルートシグネチャ設定
	D3D12_GLOBAL_ROOT_SIGNATURE globalRootSignatureDesc = {};
	globalRootSignatureDesc.pGlobalRootSignature = globalRootSig;

	D3D12_STATE_SUBOBJECT rootSigSubobject = {};
	rootSigSubobject.Type	= D3D12_STATE_SUBOBJECT_TYPE_GLOBAL_ROOT_SIGNATURE;
	rootSigSubobject.pDesc	= &globalRootSignatureDesc;
	subobjects.push_back(rootSigSubobject);

	// パイプライン状態オブジェクトの構築
	D3D12_STATE_OBJECT_DESC stateObjectDesc = {};
	stateObjectDesc.Type			= D3D12_STATE_OBJECT_TYPE_RAYTRACING_PIPELINE;
	stateObjectDesc.pSubobjects		= subobjects.data();
	stateObjectDesc.NumSubobjects	= static_cast<UINT>(subobjects.size());

	auto hr = m_pDevice5->CreateStateObject(&stateObjectDesc, IID_PPV_ARGS(&m_rtStateObject));
	if (FAILED(hr))
	{
		assert(false && "Raytracing Error");
	}
}

void CloseRayLightingPass::BuildShaderBindingTable()
{
	assert(m_rtStateObject != nullptr && "Pipeline State Object is null");

	ComPtr<ID3D12StateObjectProperties> stateObjectProps;
	m_rtStateObject.As(&stateObjectProps);

	void* rayGenShaderIdentifier	= stateObjectProps->GetShaderIdentifier(L"MiniRayGen");
	void* missShaderIdentifier		= stateObjectProps->GetShaderIdentifier(L"MiniMiss");
	void* hitGroupShaderIdentifier	= stateObjectProps->GetShaderIdentifier(L"MyHitGroup");

	// 各レコードのサイズ
	UINT shaderIdentifierSize = D3D12_SHADER_IDENTIFIER_SIZE_IN_BYTES;
	UINT recordSize = (shaderIdentifierSize + 63) & ~63;				// 64バイトアライメント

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
	m_dispatchDesc.MissShaderTable.SizeInBytes	 = recordSize;
	m_dispatchDesc.MissShaderTable.StrideInBytes = recordSize;

	// HitGroupの設定
	m_dispatchDesc.HitGroupTable.StartAddress	= sbtAddress + (recordSize * 2);
	m_dispatchDesc.HitGroupTable.SizeInBytes	= recordSize;
	m_dispatchDesc.HitGroupTable.StrideInBytes	= recordSize;

	// シミュレーション回数
	m_dispatchDesc.Width  = m_width;
	m_dispatchDesc.Height = m_height;
	m_dispatchDesc.Depth  = 1;
}
