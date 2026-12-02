#include "LinePass.h"
#include "../../../ResourceManager/Shader/ShaderManager.h"
#include "../../Pipeline/PipelineState.h"
#include "../../FrameResource/FrameResource.h"

LinePass::LinePass(ID3D12Device* pDevice, Engine::RootSignature::RootSignature* pRootSig, PipelineManager* pipelineManager)
	:m_pDevice(pDevice),m_pRootSig(pRootSig)
{
	m_vertexBuffer.CreateBuffer(m_pDevice.Get(), m_maxVertexCount, (LineVertex*)nullptr);

	CreatePSO(pipelineManager);
}

LinePass::~LinePass()
{
	m_linePoses.clear();
}

void LinePass::Execute(ID3D12GraphicsCommandList6* pCmdList, PipelineManager* pipelineManager, FrameResource* pCurrFrameResource)
{
	if (m_linePoses.empty())return;

	float screenWidth  = static_cast<float>(App::GetInstance().GetWindow().GetWidth());
	float screenHeight = static_cast<float>(App::GetInstance().GetWindow().GetHeight());

	D3D12_VIEWPORT viewport = { 0.0f, 0.0f, screenWidth,                    screenHeight,                  0.0f, 1.0f };
	D3D12_RECT	   scissor  = { 0,    0,    static_cast<long>(screenWidth), static_cast<long>(screenHeight) };
	pCmdList->RSSetViewports(1, &viewport);
	pCmdList->RSSetScissorRects(1, &scissor);

	// 頂点バッファの更新
	size_t vertexCount = std::min(m_linePoses.size(), m_maxVertexCount);
	m_vertexBuffer.UpdateRaw(m_linePoses.data(), sizeof(LineVertex) * vertexCount);

	// ルートシグネチャ＆PSO設定
	pCmdList->SetPipelineState(m_pPSO->GetPSO());
	pCmdList->SetGraphicsRootSignature(m_pRootSig->Get());

	// フレームリソースからカメラバッファのGPUアドレス設定
	pCmdList->SetGraphicsRootConstantBufferView(0, pCurrFrameResource->GetCameraCB().GetGPUAddress(0));

	// トポロジーを設定
	pCmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_LINELIST);

	// 頂点バッファを設定
	pCmdList->IASetVertexBuffers(0, 1, &m_vertexBuffer.GetView());

	// 描画
	pCmdList->DrawInstanced(static_cast<UINT>(vertexCount), 1, 0, 0);

	// 描画リストをクリア
	m_linePoses.clear();
}

void LinePass::CreatePSO(PipelineManager* pipelineManager)
{
	static const D3D12_INPUT_ELEMENT_DESC inputElementDescs[] = {
		{ "COLOR",  0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0,   0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{"POSITION",0, DXGI_FORMAT_R32G32B32_FLOAT,	   0,  16, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
	};

	PipelineManager::PipelineDesc desc = {};
	desc.VSID = App::GetInstance().GetResourceManager().GetShaderManager().LoadShader("Line_VS.cso", Shader::Type::Vertex);
	desc.PSID = App::GetInstance().GetResourceManager().GetShaderManager().LoadShader("Line_PS.cso", Shader::Type::Pixel);

	desc.Blend		= PipelineManager::PipelineDesc::BlendMode::Opaque;
	desc.Depth		= PipelineManager::PipelineDesc::DepthMode::Disable;
	desc.Raster		= PipelineManager::PipelineDesc::RasterMode::Solid;
	desc.Topology	= PipelineManager::PipelineDesc::TopologyType::Line;

	desc.InputLayout.pInputElementDescs = inputElementDescs;
	desc.InputLayout.NumElements		= _countof(inputElementDescs);

	desc.RootSig = m_pRootSig;

	desc.RTVFormats[0]		= DXGI_FORMAT_R8G8B8A8_UNORM;
	desc.DSVFormat			= DXGI_FORMAT_D32_FLOAT;
	desc.NumRenderTargets	= 1;

	m_pPSO = pipelineManager->GetPSO(desc);
}
