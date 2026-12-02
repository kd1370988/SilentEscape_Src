#include "SpriteRenderer.h"
#include "../../../FrameResource/FrameResource.h"


SpriteRenderer::SpriteRenderer(ID3D12Device* pDevice, Engine::RootSignature::RootSignature* pRootSig, PipelineManager* pPipelineManager)
	:m_pDevice(pDevice), m_pRootSig(pRootSig)
{
	m_cbUIConfig.CreateBuffer(m_pDevice.Get(), Engine::Config::FrameCount);

	m_vertexBuffer.CreateBuffer(m_pDevice.Get(), m_maxVertexCount, (SpriteVertex*)nullptr);

	CreatePSO(pPipelineManager);
}

SpriteRenderer::~SpriteRenderer()
{
	m_spriteVertices.clear();
}

void SpriteRenderer::Execute(ID3D12GraphicsCommandList6 * pCmdList, PipelineManager * pPipelineManager, FrameResource * pCurrFrameResource)
{
	// 描画するものがなければリターン
	if (m_spriteVertices.empty())return;

	// ウィンドウサイズ取得
	float windowWidth  = static_cast<float>(App::GetInstance().GetWindow().GetWidth());
	float windowHeight = static_cast<float>(App::GetInstance().GetWindow().GetHeight());

	D3D12_VIEWPORT	viewport = { 0.0f, 0.0f, 
								 windowWidth, windowHeight, 0.0f, 1.0f }; 

	D3D12_RECT		scissor  = { 0, 0,	 
								 static_cast<LONG>(windowWidth), static_cast<LONG>(windowHeight) };

	pCmdList->RSSetViewports(1, &viewport);
	pCmdList->RSSetScissorRects(1, &scissor);

	uint32_t frameIndex = pCurrFrameResource->GetFrameIndex();

	CbUIConfig cbUI;
	cbUI.OrthoMatrix = DirectX::SimpleMath::Matrix::CreateOrthographicOffCenter(
		0.0f, windowWidth,
		windowHeight, 0.0f,
		0.0f, 1.0f);

	m_cbUIConfig.UpdateBuffer(frameIndex, cbUI);

	// ヒープをセット
	ID3D12DescriptorHeap* heaps[] =
	{
		App::GetInstance().GetGraphics().GetDescriptorPool(Graphics::POOL_TYPE_RES)->GetHeap()
	};
	pCmdList->SetDescriptorHeaps(_countof(heaps), heaps);

	// 頂点バッファの更新
	size_t vertexCount = std::min(m_spriteVertices.size(), m_maxVertexCount);
	m_vertexBuffer.UpdateRaw(m_spriteVertices.data(), sizeof(SpriteVertex) * vertexCount);

	// PSO・ルートシグネチャ設定
	pCmdList->SetPipelineState(m_pPSO->GetPSO());
	pCmdList->SetGraphicsRootSignature(m_pRootSig->Get());

	// バッファ設定
	pCmdList->SetGraphicsRootConstantBufferView(0, m_cbUIConfig.GetGPUAddress(frameIndex));

	pCmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	pCmdList->IASetVertexBuffers(0, 1, &m_vertexBuffer.GetView());

	// ドロー
	pCmdList->DrawInstanced(static_cast<UINT>(vertexCount), 1, 0, 0);

	// 描画リストクリア
	m_spriteVertices.clear();
}

void SpriteRenderer::AddSprite(float x, float y, float width, float height, const DirectX::SimpleMath::Color & color, uint32_t textureIdx)
{
	// 頂点数が限界の場合リターン
	if (m_spriteVertices.size() + 6 > m_maxVertexCount) return;

	auto windowWidth  = static_cast<float>(App::GetInstance().GetWindow().GetWidth())  / Engine::Config::DefaultWidth;
	auto windowHeight = static_cast<float>(App::GetInstance().GetWindow().GetHeight()) / Engine::Config::DefaultHeight;

	// 4頂点の座標を計算
	float left		= x * windowWidth;
	float right		= (x + width) * windowWidth;
	float top	    = y * windowHeight;
	float bottom	= (y + height) * windowHeight;

	// 左上
	SpriteVertex vlt = {
		{left,top},{0.0f,0.0f},
		color,textureIdx
	};
	// 右上
	SpriteVertex vrt = {
		{right,top},{1.0f,0.0f},
		color,textureIdx
	};
	// 左下
	SpriteVertex vlb = {
		{left,bottom},{0.0f,1.0f},
		color,textureIdx
	};
	// 右下
	SpriteVertex vrb = {
		{right,bottom},{1.0f,1.0f},
		color,textureIdx
	};

	// 1つ目の3角形
	m_spriteVertices.push_back(vlt);
	m_spriteVertices.push_back(vrt);
	m_spriteVertices.push_back(vrb);

	// 2つ目の3角形
	m_spriteVertices.push_back(vlt);
	m_spriteVertices.push_back(vrb);
	m_spriteVertices.push_back(vlb);
}

void SpriteRenderer::CreatePSO(PipelineManager* pipelineManager)
{
	static const D3D12_INPUT_ELEMENT_DESC inputElementDescs[] = {
		{ "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT,       0,  0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,       0,  8, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{ "COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 16, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{ "TEXINDEX", 0, DXGI_FORMAT_R32_UINT,           0, 32, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
	};

	PipelineManager::PipelineDesc desc = {};
	desc.VSID = App::GetInstance().GetResourceManager().GetShaderManager().LoadShader("UI_VS.cso", Shader::Type::Vertex);
	desc.PSID = App::GetInstance().GetResourceManager().GetShaderManager().LoadShader("UI_PS.cso", Shader::Type::Pixel);

	desc.Blend		= PipelineManager::PipelineDesc::BlendMode::Alpha;
	desc.Depth		= PipelineManager::PipelineDesc::DepthMode::Disable;
	desc.Raster		= PipelineManager::PipelineDesc::RasterMode::Solid;
	desc.Topology	= PipelineManager::PipelineDesc::TopologyType::Triangle;

	desc.InputLayout.pInputElementDescs = inputElementDescs;
	desc.InputLayout.NumElements		= _countof(inputElementDescs);

	desc.RootSig = m_pRootSig;

	desc.RTVFormats[0]		= DXGI_FORMAT_R8G8B8A8_UNORM;
	desc.DSVFormat			= DXGI_FORMAT_D32_FLOAT;
	desc.NumRenderTargets	= 1;

	m_pPSO = pipelineManager->GetPSO(desc);
}