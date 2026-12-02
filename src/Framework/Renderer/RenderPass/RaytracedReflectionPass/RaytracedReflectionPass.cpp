#include "RaytracedReflectionPass.h"
#include "../../Raytracing/RaytracingManager.h"
#include "../../RenderTargetManager/RenderTargetManager.h"
#include "../../FrameResource/FrameResource.h"

RaytracedReflectionPass::RaytracedReflectionPass(RaytracingManager* pRayManager, ID3D12Device5* pDevice)
	:m_pRayManager(pRayManager)
	, m_pDevice5(pDevice)
{
}

RaytracedReflectionPass::~RaytracedReflectionPass()
{
}

bool RaytracedReflectionPass::Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager)
{
	m_rtRootSignature = pRootSigManager->Find("ReflectionRaytracing")->Get();
	if(!m_rtRootSignature)
	{
		return false;
	}

	auto& shaderMng = App::GetInstance().GetResourceManager().GetShaderManager();

	auto csoID	 = shaderMng.LoadShader("Reflection_Raytracing.cso", Shader::Type::Raytracing);
	auto csoData = shaderMng.GetShader(csoID)->GetBytecode();
	CreateRaytracingPipelineState(m_rtRootSignature.Get(), csoData);

	m_width  = App::GetInstance().GetGraphics().GetWidth();
	m_height = App::GetInstance().GetGraphics().GetHeight();
	BuildShaderBindingTable();

	return true;
}

void RaytracedReflectionPass::Execute(ID3D12GraphicsCommandList6* pCmdList, PipelineManager* pPipelineManager, FrameResource* pCurrFrameResource, RenderTargetManager* pRTManager, const std::vector<Render::Item>& renderItems)
{
	if (renderItems.empty()) return;

	// 現在のフレームインデックスを取得
	uint32_t frameIndex = pCurrFrameResource->GetFrameIndex();

	// TLASのアドレスを取得
	D3D12_GPU_VIRTUAL_ADDRESS tlasAddress = m_pRayManager->GetTLASAddress(frameIndex);
	if (tlasAddress == 0) return;

	// 現在のサイズを取得
	uint32_t currentWidth  = (uint32_t)pRTManager->GetGBuffer(0)->GetDesc().Width;
	uint32_t currentHeight = (uint32_t)pRTManager->GetGBuffer(0)->GetDesc().Height;

	// 変更があれば切り替える
	if (m_width != currentWidth || m_height != currentHeight)
	{
		m_width				  = currentWidth;
		m_height			  = currentHeight;
		m_dispatchDesc.Width  = m_width;
		m_dispatchDesc.Height = m_height;
	}

	// ヒープ設定
	ID3D12DescriptorHeap* heaps[] = {
		App::GetInstance().GetGraphics().GetDescriptorPool(Graphics::POOL_TYPE_RES)->GetHeap()
	};
	pCmdList->SetDescriptorHeaps(_countof(heaps), heaps);

	// ルートシグネチャとパイプラインステート設定
	pCmdList->SetPipelineState1(m_rtStateObject.Get());
	pCmdList->SetComputeRootSignature(m_rtRootSignature.Get());
	pCmdList->SetComputeRootShaderResourceView(0, tlasAddress);

	// マテリアルとジオメトリのバッファインデックスを取得
	auto materialBufferIdx = App::GetInstance().GetRenderer().GetMaterialManager()->GetMaterialBufferDescriptorIndex();
	auto geometryBufferIdx = m_pRayManager->GetGeometryDataBufferIdx(frameIndex);

	// ジオメトリ出力のインデックスを取得
	auto gBufferIndices = pRTManager->GetGBufferIndices();

	// 現在のIBLテクスチャのインデックスを取得
	auto iblTextureIdx = App::GetInstance().GetSceneManager().GetCurrentScene()->GetIBLTextureIndex();

	// リフレクション出力用UAVインデックス取得
	auto reflectionOutputUAVIdx = pRTManager->GetReflectionMap()->GetHandleUAV().GetIndex();

	// 各インデックスを設定
	pCmdList->SetComputeRoot32BitConstant(1, materialBufferIdx, 0);
	pCmdList->SetComputeRoot32BitConstant(1, geometryBufferIdx, 1);
	pCmdList->SetComputeRoot32BitConstant(1, gBufferIndices.AlbedoIdx, 2);
	pCmdList->SetComputeRoot32BitConstant(1, gBufferIndices.NormalIdx, 3);
	pCmdList->SetComputeRoot32BitConstant(1, gBufferIndices.DepthIdx, 4);
	pCmdList->SetComputeRoot32BitConstant(1, iblTextureIdx, 5);
	pCmdList->SetComputeRoot32BitConstant(1, reflectionOutputUAVIdx, 6);

	// カメラ・ディレクショナルライト バッファ設定
	pCmdList->SetComputeRootConstantBufferView(2, pCurrFrameResource->GetCameraCB().GetGPUAddress(0));
	pCmdList->SetComputeRootConstantBufferView(3, pCurrFrameResource->GetDirLightCB().GetGPUAddress(0));

	// 実行
	pCmdList->DispatchRays(&m_dispatchDesc);
}

void RaytracedReflectionPass::CreateRaytracingPipelineState(ID3D12RootSignature* globalRootSig, D3D12_SHADER_BYTECODE csoData)
{
	std::vector<D3D12_STATE_SUBOBJECT> subobjects;
	subobjects.reserve(10);

	D3D12_DXIL_LIBRARY_DESC dxilLibDesc = {};
	dxilLibDesc.DXILLibrary = csoData;

	D3D12_EXPORT_DESC exports[] = {
		{L"ReflectionRayGen",	 nullptr,D3D12_EXPORT_FLAG_NONE},
		{L"ReflectionClosestHit",nullptr,D3D12_EXPORT_FLAG_NONE},
		{L"ReflectionMiss",		 nullptr,D3D12_EXPORT_FLAG_NONE}
	};
	dxilLibDesc.pExports	= exports;
	dxilLibDesc.NumExports	= _countof(exports);

	D3D12_STATE_SUBOBJECT dxilSubobject = {};
	dxilSubobject.Type  = D3D12_STATE_SUBOBJECT_TYPE_DXIL_LIBRARY;
	dxilSubobject.pDesc = &dxilLibDesc;
	subobjects.push_back(dxilSubobject);

	D3D12_HIT_GROUP_DESC hitGroupDesc = {};
	hitGroupDesc.HitGroupExport			= L"ReflectionHitGroup";
	hitGroupDesc.Type					= D3D12_HIT_GROUP_TYPE_TRIANGLES;
	hitGroupDesc.ClosestHitShaderImport = L"ReflectionClosestHit";

	D3D12_STATE_SUBOBJECT hitGroupSubobject = {};
	hitGroupSubobject.Type  = D3D12_STATE_SUBOBJECT_TYPE_HIT_GROUP;
	hitGroupSubobject.pDesc = &hitGroupDesc;
	subobjects.push_back(hitGroupSubobject);

	static D3D12_RAYTRACING_SHADER_CONFIG shaderConfig = {};
	shaderConfig.MaxPayloadSizeInBytes   = sizeof(ReflectionPayload);
	shaderConfig.MaxAttributeSizeInBytes = D3D12_RAYTRACING_MAX_ATTRIBUTE_SIZE_IN_BYTES;

	D3D12_STATE_SUBOBJECT configSubobject = {};
	configSubobject.Type  = D3D12_STATE_SUBOBJECT_TYPE_RAYTRACING_SHADER_CONFIG;
	configSubobject.pDesc = &shaderConfig;
	subobjects.push_back(configSubobject);

	D3D12_RAYTRACING_PIPELINE_CONFIG pipelineConfig = {};
	pipelineConfig.MaxTraceRecursionDepth = 1;
	D3D12_STATE_SUBOBJECT pipeSubobject   = {};
	pipeSubobject.Type					  = D3D12_STATE_SUBOBJECT_TYPE_RAYTRACING_PIPELINE_CONFIG;
	pipeSubobject.pDesc					  = &pipelineConfig;
	subobjects.push_back(pipeSubobject);

	D3D12_GLOBAL_ROOT_SIGNATURE globalRootSignatureDesc = {};
	globalRootSignatureDesc.pGlobalRootSignature = globalRootSig;

	D3D12_STATE_SUBOBJECT rootSigSubobject = {};
	rootSigSubobject.Type  = D3D12_STATE_SUBOBJECT_TYPE_GLOBAL_ROOT_SIGNATURE;
	rootSigSubobject.pDesc = &globalRootSignatureDesc;
	subobjects.push_back(rootSigSubobject);

	D3D12_STATE_OBJECT_DESC stateObjectDesc = {};
	stateObjectDesc.Type		  = D3D12_STATE_OBJECT_TYPE_RAYTRACING_PIPELINE;
	stateObjectDesc.pSubobjects   = subobjects.data();
	stateObjectDesc.NumSubobjects = static_cast<UINT>(subobjects.size());

	auto hr = m_pDevice5->CreateStateObject(&stateObjectDesc, IID_PPV_ARGS(&m_rtStateObject));
	assert(SUCCEEDED(hr) && "Raytracing Reflection PSO Creation Failed");
}

void RaytracedReflectionPass::BuildShaderBindingTable()
{
	ComPtr<ID3D12StateObjectProperties> stateObjectProps;
	m_rtStateObject.As(&stateObjectProps);

	void* rayGenShaderIdentifier	= stateObjectProps->GetShaderIdentifier(L"ReflectionRayGen");
	void* missShaderIdentifier		= stateObjectProps->GetShaderIdentifier(L"ReflectionMiss");
	void* hitGroupShaderIdentifier  = stateObjectProps->GetShaderIdentifier(L"ReflectionHitGroup");

	UINT shaderIdentifierSize = D3D12_SHADER_IDENTIFIER_SIZE_IN_BYTES;
	UINT recordSize			  = (shaderIdentifierSize + 63) & ~63;

	UINT64 sbtBufferSize = recordSize * 3;
	m_sbtBuffer = RaytracingManager::CreateBuffer(
		m_pDevice5.Get(),
		sbtBufferSize,
		D3D12_RESOURCE_FLAG_NONE,
		D3D12_RESOURCE_STATE_GENERIC_READ);

	uint8_t* pData = nullptr;
	m_sbtBuffer->Map(0, nullptr, reinterpret_cast<void**>(&pData));

	memcpy(pData, rayGenShaderIdentifier, shaderIdentifierSize);	pData += recordSize;
	memcpy(pData, missShaderIdentifier, shaderIdentifierSize);		pData += recordSize;
	memcpy(pData, hitGroupShaderIdentifier, shaderIdentifierSize);
	m_sbtBuffer->Unmap(0, nullptr);

	D3D12_GPU_VIRTUAL_ADDRESS sbtAddress = m_sbtBuffer->GetGPUVirtualAddress();

	// レイの発射情報設定
	m_dispatchDesc.RayGenerationShaderRecord.StartAddress = sbtAddress;
	m_dispatchDesc.RayGenerationShaderRecord.SizeInBytes  = recordSize;

	m_dispatchDesc.MissShaderTable.StartAddress  = sbtAddress + recordSize;
	m_dispatchDesc.MissShaderTable.SizeInBytes	 = recordSize;
	m_dispatchDesc.MissShaderTable.StrideInBytes = recordSize;

	m_dispatchDesc.HitGroupTable.StartAddress  = sbtAddress + (recordSize * 2);
	m_dispatchDesc.HitGroupTable.SizeInBytes   = recordSize;
	m_dispatchDesc.HitGroupTable.StrideInBytes = recordSize;

	m_dispatchDesc.Width  = m_width;
	m_dispatchDesc.Height = m_height;
	m_dispatchDesc.Depth  = 1;
}
