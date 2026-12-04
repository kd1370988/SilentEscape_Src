#include "RenderTargetManager.h"

RenderTargetManager::RenderTargetManager()
{
}

RenderTargetManager::~RenderTargetManager()
{
	Term();
}

void RenderTargetManager::Init(ID3D12Device* pDevice, const DirectX::SimpleMath::Color& clearColor)
{
	auto& graphics = App::GetInstance().GetGraphics();

	// プールを取得
	m_pPoolRTV = graphics.GetDescriptorPool(Graphics::POOL_TYPE_RTV);
	m_pPoolDSV = graphics.GetDescriptorPool(Graphics::POOL_TYPE_DSV);
	m_pPoolRES = graphics.GetDescriptorPool(Graphics::POOL_TYPE_RES);

	// クリアカラーを設定
	float color[4] = {};

	color[0] = clearColor.x;
	color[1] = clearColor.y;
	color[2] = clearColor.z;
	color[3] = clearColor.w;

	// 画面サイズを設定
	m_width  = Engine::Config::DefaultWidth;
	m_height = Engine::Config::DefaultHeight;

	// GBuffer用
	m_gBuffers[0].Init(pDevice, m_pPoolRTV, m_pPoolRES, m_width, m_height, DXGI_FORMAT_R8G8B8A8_UNORM, color, false);
	m_gBuffers[1].Init(pDevice, m_pPoolRTV, m_pPoolRES, m_width, m_height, DXGI_FORMAT_R16G16B16A16_FLOAT, color, false);
	m_gBuffers[2].Init(pDevice, m_pPoolRTV, m_pPoolRES, m_width, m_height, DXGI_FORMAT_R8G8B8A8_UNORM, color, false);
	m_gBuffers[3].Init(pDevice, m_pPoolRTV, m_pPoolRES, m_width, m_height, DXGI_FORMAT_R8_UNORM, color, false);

	// GBuffer深度用
	m_gBufferDepth.Init(pDevice, m_pPoolDSV, m_pPoolRES, m_width, m_height, DXGI_FORMAT_D32_FLOAT, 1.0f, 0);

	// 反射画像用
	m_reflectionMap.Init(pDevice, m_pPoolRTV, m_pPoolRES, m_width, m_height, DXGI_FORMAT_R16G16B16A16_FLOAT, color, false, true);

	// CSM用
	for (int i = 0; i < Engine::RenderConstants::NUM_CASCADES; ++i)
	{
		m_shadowMap[i].Init(pDevice, m_pPoolDSV, m_pPoolRES, 2048, 2048, DXGI_FORMAT_D32_FLOAT, 1.0f, 0);
	}

	// 静的影用
	m_staticShadowMap.Init(pDevice, m_pPoolDSV, m_pPoolRES, 8192, 8192, DXGI_FORMAT_D32_FLOAT, 1.0f, 0);

	// レイトレーシングライティング用
	m_rayLighting.Init(pDevice, m_pPoolRTV, m_pPoolRES, m_width, m_height, DXGI_FORMAT_R16G16B16A16_FLOAT, color, false, true);

	// シーンの出力用
	m_sceneColor.Init(pDevice, m_pPoolRTV, m_pPoolRES, m_width, m_height, DXGI_FORMAT_R16G16B16A16_FLOAT, color, false);

	// ポストプロセス入れ替え用
	m_ppWorkColor.Init(pDevice, m_pPoolRTV, m_pPoolRES, m_width, m_height, DXGI_FORMAT_R16G16B16A16_FLOAT, color, false);

	// ブルーム用
	m_ppBloomBrightColor.Init(pDevice, m_pPoolRTV, m_pPoolRES, m_width / 2, m_height / 2, DXGI_FORMAT_R16G16B16A16_FLOAT, color, false);

	// ブラー用
	m_ppBlurHColor.Init(pDevice, m_pPoolRTV, m_pPoolRES, m_width / 2, m_height / 2, DXGI_FORMAT_R16G16B16A16_FLOAT, color , false);
	m_ppBlurVColor.Init(pDevice, m_pPoolRTV, m_pPoolRES, m_width / 2, m_height / 2, DXGI_FORMAT_R16G16B16A16_FLOAT, color, false);
}

void RenderTargetManager::OnResize(ID3D12Device* pDevice, uint32_t width, uint32_t height)
{
	for (int i = 0; i < GBUFFER_COUNT; ++i)
	{
		m_gBuffers[i].Term();
	}
	m_gBufferDepth.Term();
	m_reflectionMap.Term();
	m_rayLighting.Term();
	m_sceneColor.Term();
	m_ppWorkColor.Term();

	float clearColor[4] = { 0.0f,0.0f,0.0f,0.0f };

	m_width  = width;
	m_height = height;

	m_gBuffers[0].Init(pDevice, m_pPoolRTV, m_pPoolRES, m_width, m_height, DXGI_FORMAT_R8G8B8A8_UNORM, clearColor, false);
	m_gBuffers[1].Init(pDevice, m_pPoolRTV, m_pPoolRES, m_width, m_height, DXGI_FORMAT_R16G16B16A16_FLOAT, clearColor, false);
	m_gBuffers[2].Init(pDevice, m_pPoolRTV, m_pPoolRES, m_width, m_height, DXGI_FORMAT_R8G8B8A8_UNORM, clearColor, false);
	m_gBuffers[3].Init(pDevice, m_pPoolRTV, m_pPoolRES, m_width, m_height, DXGI_FORMAT_R8_UNORM, clearColor, false);

	m_gBufferDepth.Init(pDevice, m_pPoolDSV, m_pPoolRES, m_width, m_height, DXGI_FORMAT_D32_FLOAT, 1.0f, 0);

	m_reflectionMap.Init(pDevice, m_pPoolRTV, m_pPoolRES, m_width, m_height, DXGI_FORMAT_R16G16B16A16_FLOAT, clearColor, false, true);

	m_rayLighting.Init(pDevice, m_pPoolRTV, m_pPoolRES, m_width, m_height, DXGI_FORMAT_R16G16B16A16_FLOAT, clearColor, false, true);

	m_sceneColor.Init(pDevice, m_pPoolRTV, m_pPoolRES, m_width, m_height, DXGI_FORMAT_R16G16B16A16_FLOAT, clearColor, false);

	m_ppWorkColor.Init(pDevice, m_pPoolRTV, m_pPoolRES, m_width, m_height, DXGI_FORMAT_R16G16B16A16_FLOAT, clearColor, false);

	m_ppBloomBrightColor.Init(pDevice, m_pPoolRTV, m_pPoolRES, m_width / 2, m_height / 2, DXGI_FORMAT_R16G16B16A16_FLOAT, clearColor, false);

	m_ppBlurHColor.Init(pDevice, m_pPoolRTV, m_pPoolRES, m_width / 2, m_height / 2, DXGI_FORMAT_R16G16B16A16_FLOAT, clearColor, false);
	m_ppBlurVColor.Init(pDevice, m_pPoolRTV, m_pPoolRES, m_width / 2, m_height / 2, DXGI_FORMAT_R16G16B16A16_FLOAT, clearColor, false);
}

void RenderTargetManager::ResetResourceStates(ID3D12GraphicsCommandList6* pCmdList)
{
	// リソースバリアの変更
	m_gBufferDepth.Transition(pCmdList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
}

void RenderTargetManager::Term()
{
	for (int i = 0; i < GBUFFER_COUNT; ++i)
	{
		m_gBuffers[i].Term();
	}
	m_gBufferDepth.Term();

	m_reflectionMap.Term();

	for (int i = 0; i < Engine::RenderConstants::NUM_CASCADES; ++i)
	{
		m_shadowMap[i].Term();
	}
	m_staticShadowMap.Term();

	m_sceneColor.Term();

	m_ppWorkColor.Term();

	m_ppBloomBrightColor.Term();

	m_ppBlurHColor.Term();
	m_ppBlurVColor.Term();
}

void RenderTargetManager::GetGBufferRTVHandles(D3D12_CPU_DESCRIPTOR_HANDLE* outHandles)
{
	for (int i = 0; i < GBUFFER_COUNT; ++i)
	{
		outHandles[i] = m_gBuffers[i].GetHandleRTV().m_handleCPU;
	}
}

void RenderTargetManager::GetGBufferSRVHandles(D3D12_GPU_DESCRIPTOR_HANDLE* outHandles)
{
	for (int i = 0; i < GBUFFER_COUNT; ++i)
	{
		outHandles[i] = m_gBuffers[i].GetHandleSRV().m_handleGPU;
	}
}

void RenderTargetManager::GetShadowMapSRVHandles(D3D12_GPU_DESCRIPTOR_HANDLE* outHandles)
{
	for (int i = 0; i < Engine::RenderConstants::NUM_CASCADES; ++i)
	{
		outHandles[i] = m_shadowMap[i].GetHandleSRV().m_handleGPU;
	}
}

void RenderTargetManager::BeginStaticShadowPass(ID3D12GraphicsCommandList6* pCmdList)
{
	// Barrierを設定
	m_staticShadowMap.Transition(pCmdList, D3D12_RESOURCE_STATE_DEPTH_WRITE);

	// 深度ステンシルのDesc生成
	D3D12_RENDER_PASS_DEPTH_STENCIL_DESC dsDesc = {};
	dsDesc.cpuDescriptor											= m_staticShadowMap.GetHandleDSV().m_handleCPU;
	dsDesc.DepthBeginningAccess.Type								= D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_CLEAR;
	dsDesc.DepthBeginningAccess.Clear.ClearValue.Format				= m_staticShadowMap.GetFormat();
	dsDesc.DepthBeginningAccess.Clear.ClearValue.DepthStencil.Depth = m_staticShadowMap.GetClearDepth();
	dsDesc.DepthEndingAccess.Type									= D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE;
	dsDesc.StencilBeginningAccess.Type								= D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_NO_ACCESS;
	dsDesc.StencilEndingAccess.Type									= D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_NO_ACCESS;

	pCmdList->BeginRenderPass(0, nullptr, &dsDesc, D3D12_RENDER_PASS_FLAG_NONE);

	// シャドウマップからサイズを取得
	float width  = static_cast<float>(m_staticShadowMap.GetWidth());
	float height = static_cast<float>(m_staticShadowMap.GetHeight());

	D3D12_VIEWPORT viewport = { 0.0f,0.0f,width,height,0.0f,1.0f };
	D3D12_RECT	   scissor  = { 0,0,static_cast<LONG>(width),static_cast<LONG>(height) };

	// ビューポートとシザー矩形設定
	pCmdList->RSSetViewports(1, &viewport);
	pCmdList->RSSetScissorRects(1, &scissor);
}

void RenderTargetManager::EndStaticShadowPass(ID3D12GraphicsCommandList6* pCmdList)
{
	pCmdList->EndRenderPass();

	// Barrierを設定
	m_staticShadowMap.Transition(pCmdList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
}

void RenderTargetManager::BeginShadowPass(ID3D12GraphicsCommandList6* pCmdList, int cascadeIdx)
{
	// Barrierを設定
	m_shadowMap[cascadeIdx].Transition(pCmdList, D3D12_RESOURCE_STATE_DEPTH_WRITE);

	// 深度ステンシルのDesc生成
	D3D12_RENDER_PASS_DEPTH_STENCIL_DESC dsDesc = {};
	dsDesc.cpuDescriptor											= m_shadowMap[cascadeIdx].GetHandleDSV().m_handleCPU;
	dsDesc.DepthBeginningAccess.Type								= D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_CLEAR;
	dsDesc.DepthBeginningAccess.Clear.ClearValue.Format				= m_shadowMap[cascadeIdx].GetFormat();
	dsDesc.DepthBeginningAccess.Clear.ClearValue.DepthStencil.Depth = m_shadowMap[cascadeIdx].GetClearDepth();
	dsDesc.DepthEndingAccess.Type									= D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE;
	dsDesc.StencilBeginningAccess.Type								= D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_NO_ACCESS;
	dsDesc.StencilEndingAccess.Type									= D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_NO_ACCESS;

	pCmdList->BeginRenderPass(0, nullptr, &dsDesc, D3D12_RENDER_PASS_FLAG_NONE);

	// シャドウマップからサイズを取得
	float width  = static_cast<float>(m_shadowMap[cascadeIdx].GetWidth());
	float height = static_cast<float>(m_shadowMap[cascadeIdx].GetHeight());

	D3D12_VIEWPORT  viewport = { 0.0f,0.0f,width,height,0.0f,1.0f };
	D3D12_RECT		scissor  = { 0,0,static_cast<LONG>(width),static_cast<LONG>(height) };

	// ビューポートとシザー矩形設定
	pCmdList->RSSetViewports(1, &viewport);
	pCmdList->RSSetScissorRects(1, &scissor);
}

void RenderTargetManager::EndShadowPass(ID3D12GraphicsCommandList6* pCmdList, int cascadeIdx)
{
	pCmdList->EndRenderPass();

	// Barrierを設定
	m_shadowMap[cascadeIdx].Transition(pCmdList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
}

void RenderTargetManager::BeginRayLightingPass(ID3D12GraphicsCommandList6* pCmdList)
{
	// Barrierを遷移
	m_rayLighting.Transition(pCmdList, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
}

void RenderTargetManager::EndRayLightingPass(ID3D12GraphicsCommandList6* pCmdList)
{
	// Barrierを遷移
	m_rayLighting.Transition(pCmdList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
}

void RenderTargetManager::BeginGBufferPass(ID3D12GraphicsCommandList6* pCmdList)
{
	// シーンバッファ
	for (int i = 0; i < GBUFFER_COUNT; ++i)
	{
		m_gBuffers[i].Transition(pCmdList, D3D12_RESOURCE_STATE_RENDER_TARGET);
	}

	// 深度バッファ
	m_gBufferDepth.Transition(pCmdList, D3D12_RESOURCE_STATE_DEPTH_WRITE);


	// レンダーターゲットのDesc作成
	D3D12_RENDER_PASS_RENDER_TARGET_DESC rtDesc[GBUFFER_COUNT] = {};
	for (int i = 0; i < GBUFFER_COUNT; ++i)
	{
		rtDesc[i].cpuDescriptor			= m_gBuffers[i].GetHandleRTV().m_handleCPU;
		rtDesc[i].BeginningAccess.Type	= D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_CLEAR;

		rtDesc[i].BeginningAccess.Clear.ClearValue.Format	= m_gBuffers[i].GetFormat();
		const float* clearColor								= m_gBuffers[i].GetClearColor();
		rtDesc[i].BeginningAccess.Clear.ClearValue.Color[0] = clearColor[0];
		rtDesc[i].BeginningAccess.Clear.ClearValue.Color[1] = clearColor[1];
		rtDesc[i].BeginningAccess.Clear.ClearValue.Color[2] = clearColor[2];
		rtDesc[i].BeginningAccess.Clear.ClearValue.Color[3] = clearColor[3];

		rtDesc[i].EndingAccess.Type = D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE;
	}

	// デプスステンシルのDesc作成
	D3D12_RENDER_PASS_DEPTH_STENCIL_DESC dsDesc = {};
	dsDesc.cpuDescriptor											= m_gBufferDepth.GetHandleDSV().m_handleCPU;
	dsDesc.DepthBeginningAccess.Type								= D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_CLEAR;
	dsDesc.DepthBeginningAccess.Clear.ClearValue.Format				= m_gBufferDepth.GetFormat();
	dsDesc.DepthBeginningAccess.Clear.ClearValue.DepthStencil.Depth = m_gBufferDepth.GetClearDepth();
	dsDesc.DepthEndingAccess.Type									= D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE;
	dsDesc.StencilBeginningAccess.Type								= D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_NO_ACCESS;
	dsDesc.StencilEndingAccess.Type									= D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_NO_ACCESS;

	// パス開始
	pCmdList->BeginRenderPass(GBUFFER_COUNT, rtDesc, &dsDesc, D3D12_RENDER_PASS_FLAG_NONE);

	D3D12_VIEWPORT	viewport = { 0.0f, 0.0f,	static_cast<float>(m_width), static_cast<float>(m_height),0.0f,1.0f };
	D3D12_RECT		scissor  = { 0,	   0,		static_cast<LONG>(m_width),  static_cast<LONG>(m_height) };

	pCmdList->RSSetViewports(1, &viewport);
	pCmdList->RSSetScissorRects(1, &scissor);
}

void RenderTargetManager::EndGBufferPass(ID3D12GraphicsCommandList6* pCmdList)
{
	pCmdList->EndRenderPass();

	// シーンバッファ
	for (int i = 0; i < GBUFFER_COUNT; ++i)
	{
		m_gBuffers[i].Transition(pCmdList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
	}

	// 深度バッファ
	m_gBufferDepth.Transition(pCmdList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
}

void RenderTargetManager::BeginLightingPass(ID3D12GraphicsCommandList6* pCmdList)
{
	// シーンバッファ
	m_sceneColor.Transition(pCmdList, D3D12_RESOURCE_STATE_RENDER_TARGET);

	// レンダーターゲットのDesc作成
	D3D12_RENDER_PASS_RENDER_TARGET_DESC rtDesc = {};
	rtDesc.cpuDescriptor		= m_sceneColor.GetHandleRTV().m_handleCPU;
	rtDesc.BeginningAccess.Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_CLEAR;

	rtDesc.BeginningAccess.Clear.ClearValue.Format   = m_sceneColor.GetDesc().Format;
	const float* clearColor							 = m_sceneColor.GetClearColor();
	rtDesc.BeginningAccess.Clear.ClearValue.Color[0] = clearColor[0];
	rtDesc.BeginningAccess.Clear.ClearValue.Color[1] = clearColor[1];
	rtDesc.BeginningAccess.Clear.ClearValue.Color[2] = clearColor[2];
	rtDesc.BeginningAccess.Clear.ClearValue.Color[3] = clearColor[3]; 
	
	rtDesc.EndingAccess.Type = D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE;

	pCmdList->BeginRenderPass(1, &rtDesc, nullptr, D3D12_RENDER_PASS_FLAG_NONE);

	D3D12_VIEWPORT viewport = { 0.0f,0.0f,static_cast<float>(m_width),static_cast<float>(m_height),0.0f,1.0f };
	D3D12_RECT	   scissor  = { 0,   0,   static_cast<LONG>(m_width), static_cast<LONG>(m_height) };

	pCmdList->RSSetViewports(1, &viewport);
	pCmdList->RSSetScissorRects(1, &scissor);


	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = m_sceneColor.GetHandleRTV().m_handleCPU;
}

void RenderTargetManager::EndLightingPass(ID3D12GraphicsCommandList6* pCmdList)
{
	pCmdList->EndRenderPass();

	// シーンバッファ
	m_sceneColor.Transition(pCmdList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
}

void RenderTargetManager::BeginUnlitPass(ID3D12GraphicsCommandList6* pCmdList)
{
	// シーンバッファ
	m_sceneColor.Transition(pCmdList, D3D12_RESOURCE_STATE_RENDER_TARGET);

	// 深度バッファ
	m_gBufferDepth.Transition(pCmdList, D3D12_RESOURCE_STATE_DEPTH_WRITE);

	D3D12_RENDER_PASS_RENDER_TARGET_DESC rtDesc = {};
	rtDesc.cpuDescriptor		= m_sceneColor.GetHandleRTV().m_handleCPU;
	rtDesc.BeginningAccess.Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_PRESERVE;
	rtDesc.EndingAccess.Type	= D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE;

	D3D12_RENDER_PASS_DEPTH_STENCIL_DESC dsDesc = {};
	dsDesc.cpuDescriptor				= m_gBufferDepth.GetHandleDSV().m_handleCPU;
	dsDesc.DepthBeginningAccess.Type	= D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_PRESERVE;
	dsDesc.DepthEndingAccess.Type		= D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE;
	dsDesc.StencilBeginningAccess.Type	= D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_NO_ACCESS;
	dsDesc.StencilEndingAccess.Type		= D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_NO_ACCESS;

	pCmdList->BeginRenderPass(1, &rtDesc, &dsDesc, D3D12_RENDER_PASS_FLAG_NONE);

	// ビューポートとシザーの設定
	D3D12_VIEWPORT	viewport = { 0.0f, 0.0f, static_cast<float>(m_width), static_cast<float>(m_height), 0.0f, 1.0f };
	D3D12_RECT		scissor  = { 0,    0,    static_cast<LONG>(m_width),  static_cast<LONG>(m_height) };

	pCmdList->RSSetViewports(1, &viewport);
	pCmdList->RSSetScissorRects(1, &scissor);
}

void RenderTargetManager::EndUnlitPass(ID3D12GraphicsCommandList6* pCmdList)
{
	pCmdList->EndRenderPass();

	// シーンバッファ
	m_sceneColor.Transition(pCmdList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
	
	// 深度バッファ
	m_gBufferDepth.Transition(pCmdList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
}

void RenderTargetManager::BeginSprite3DPass(ID3D12GraphicsCommandList6* pCmdList)
{
	// シーンバッファ
	m_sceneColor.Transition(pCmdList, D3D12_RESOURCE_STATE_RENDER_TARGET);

	// 深度バッファ
	m_gBufferDepth.Transition(pCmdList, D3D12_RESOURCE_STATE_DEPTH_WRITE);

	D3D12_RENDER_PASS_RENDER_TARGET_DESC rtDesc = {};
	rtDesc.cpuDescriptor		= m_sceneColor.GetHandleRTV().m_handleCPU;
	rtDesc.BeginningAccess.Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_PRESERVE;
	rtDesc.EndingAccess.Type	= D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE;

	D3D12_RENDER_PASS_DEPTH_STENCIL_DESC dsDesc = {};
	dsDesc.cpuDescriptor				= m_gBufferDepth.GetHandleDSV().m_handleCPU;
	dsDesc.DepthBeginningAccess.Type	= D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_PRESERVE;
	dsDesc.DepthEndingAccess.Type		= D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE;
	dsDesc.StencilBeginningAccess.Type	= D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_NO_ACCESS;
	dsDesc.StencilEndingAccess.Type		= D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_NO_ACCESS;

	pCmdList->BeginRenderPass(1, &rtDesc, &dsDesc, D3D12_RENDER_PASS_FLAG_NONE);

	// ビューポートとシザーの設定
	D3D12_VIEWPORT	viewport = { 0.0f, 0.0f, static_cast<float>(m_width), static_cast<float>(m_height), 0.0f, 1.0f };
	D3D12_RECT		scissor  = { 0,    0,    static_cast<LONG>(m_width),  static_cast<LONG>(m_height) };

	pCmdList->RSSetViewports(1, &viewport);
	pCmdList->RSSetScissorRects(1, &scissor);
}

void RenderTargetManager::EndSprite3DPass(ID3D12GraphicsCommandList6 * pCmdList)
{
	pCmdList->EndRenderPass();

	// シーンバッファ
	m_sceneColor.Transition(pCmdList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
	// 深度バッファ
	m_gBufferDepth.Transition(pCmdList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
}

void RenderTargetManager::BeginOutlinePass(ID3D12GraphicsCommandList6* pCmdList)
{
	D3D12_RESOURCE_BARRIER barriers[2] = {};

	// シーンバッファ
	m_sceneColor.Transition(pCmdList, D3D12_RESOURCE_STATE_RENDER_TARGET);

	// 深度バッファ
	m_gBufferDepth.Transition(pCmdList, D3D12_RESOURCE_STATE_DEPTH_WRITE);

	D3D12_RENDER_PASS_RENDER_TARGET_DESC rtDesc = {};
	rtDesc.cpuDescriptor		= m_sceneColor.GetHandleRTV().m_handleCPU;
	rtDesc.BeginningAccess.Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_PRESERVE;
	rtDesc.EndingAccess.Type	= D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE;

	D3D12_RENDER_PASS_DEPTH_STENCIL_DESC dsDesc = {};
	dsDesc.cpuDescriptor				= m_gBufferDepth.GetHandleDSV().m_handleCPU;
	dsDesc.DepthBeginningAccess.Type	= D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_PRESERVE;
	dsDesc.DepthEndingAccess.Type		= D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE;
	dsDesc.StencilBeginningAccess.Type	= D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_NO_ACCESS;
	dsDesc.StencilEndingAccess.Type		= D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_NO_ACCESS;

	pCmdList->BeginRenderPass(1, &rtDesc, &dsDesc, D3D12_RENDER_PASS_FLAG_NONE);

	// ビューポートとシザーの設定
	D3D12_VIEWPORT	viewport = { 0.0f, 0.0f, static_cast<float>(m_width), static_cast<float>(m_height), 0.0f, 1.0f };
	D3D12_RECT		scissor  = { 0,    0,    static_cast<LONG>(m_width),  static_cast<LONG>(m_height) };

	pCmdList->RSSetViewports(1, &viewport);
	pCmdList->RSSetScissorRects(1, &scissor);
}

void RenderTargetManager::EndOutlinePass(ID3D12GraphicsCommandList6 * pCmdList)
{
	pCmdList->EndRenderPass();

	// シーンバッファ
	m_sceneColor.Transition(pCmdList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);

	// 深度バッファ
	m_gBufferDepth.Transition(pCmdList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
}

void RenderTargetManager::BeginEffectPass(ID3D12GraphicsCommandList6* pCmdList)
{
	// シーンバッファ
	m_sceneColor.Transition(pCmdList, D3D12_RESOURCE_STATE_RENDER_TARGET);

	// 深度バッファ
	m_gBufferDepth.Transition(pCmdList, D3D12_RESOURCE_STATE_DEPTH_WRITE);

	D3D12_RENDER_PASS_RENDER_TARGET_DESC rtDesc = {};
	rtDesc.cpuDescriptor		= m_sceneColor.GetHandleRTV().m_handleCPU;
	rtDesc.BeginningAccess.Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_PRESERVE;
	rtDesc.EndingAccess.Type	= D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE;

	D3D12_RENDER_PASS_DEPTH_STENCIL_DESC dsDesc = {};
	dsDesc.cpuDescriptor				= m_gBufferDepth.GetHandleDSV().m_handleCPU;
	dsDesc.DepthBeginningAccess.Type	= D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_PRESERVE;
	dsDesc.DepthEndingAccess.Type		= D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE;
	dsDesc.StencilBeginningAccess.Type	= D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_NO_ACCESS;
	dsDesc.StencilEndingAccess.Type		= D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_NO_ACCESS;

	pCmdList->BeginRenderPass(1, &rtDesc, &dsDesc, D3D12_RENDER_PASS_FLAG_NONE);

	// ビューポートとシザーの設定
	D3D12_VIEWPORT	viewport = { 0.0f, 0.0f, static_cast<float>(m_width), static_cast<float>(m_height), 0.0f, 1.0f };
	D3D12_RECT		scissor  = { 0,    0,    static_cast<LONG>(m_width),  static_cast<LONG>(m_height) };

	pCmdList->RSSetViewports(1, &viewport);
	pCmdList->RSSetScissorRects(1, &scissor);
}

void RenderTargetManager::EndEffectPass(ID3D12GraphicsCommandList6 * pCmdList)
{
	pCmdList->EndRenderPass();

	// シーンバッファ
	m_sceneColor.Transition(pCmdList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
	
	// 深度バッファ
	m_gBufferDepth.Transition(pCmdList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
}

void RenderTargetManager::ResetPPStates()
{
	m_pCurrentInput  = &m_sceneColor;
	m_pCurrentOutput = &m_ppWorkColor;
}

void RenderTargetManager::BeginPPPass(ID3D12GraphicsCommandList6* pCmdList)
{
	// Barrier設定
	m_pCurrentOutput->Transition(pCmdList, D3D12_RESOURCE_STATE_RENDER_TARGET);

	// m_pCurrentOutput に対してレンダーパスを開始
	D3D12_RENDER_PASS_RENDER_TARGET_DESC rtDesc = {};
	rtDesc.cpuDescriptor		= m_pCurrentOutput->GetHandleRTV().m_handleCPU;
	rtDesc.BeginningAccess.Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_DISCARD;
	rtDesc.EndingAccess.Type	= D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE;

	pCmdList->BeginRenderPass(1, &rtDesc, nullptr, D3D12_RENDER_PASS_FLAG_NONE);


	// ビューポートとシザーの設定
	D3D12_VIEWPORT	viewport = { 0.0f, 0.0f, static_cast<float>(m_width), static_cast<float>(m_height), 0.0f, 1.0f };
	D3D12_RECT		scissor  = { 0,    0,    static_cast<LONG>(m_width),  static_cast<LONG>(m_height) };

	pCmdList->RSSetViewports(1, &viewport);
	pCmdList->RSSetScissorRects(1, &scissor);
}

void RenderTargetManager::EndPPPass(ID3D12GraphicsCommandList6* pCmdList)
{
	pCmdList->EndRenderPass();

	m_pCurrentOutput->Transition(pCmdList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);

	std::swap(m_pCurrentInput, m_pCurrentOutput);
}

void RenderTargetManager::BeginBloomBright(ID3D12GraphicsCommandList6* pCmdList)
{
	// Barrier設定
	m_ppBloomBrightColor.Transition(pCmdList, D3D12_RESOURCE_STATE_RENDER_TARGET);

	// レンダーパス開始
	D3D12_RENDER_PASS_RENDER_TARGET_DESC rtDesc = {};
	rtDesc.cpuDescriptor		= m_ppBloomBrightColor.GetHandleRTV().m_handleCPU;
	rtDesc.BeginningAccess.Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_DISCARD;
	rtDesc.EndingAccess.Type	= D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE;

	pCmdList->BeginRenderPass(1, &rtDesc, nullptr, D3D12_RENDER_PASS_FLAG_NONE);

	// ビューポートとシザーの設定
	D3D12_VIEWPORT	viewport = { 0.0f, 0.0f, static_cast<float>(m_width/2), static_cast<float>(m_height/2), 0.0f, 1.0f };
	D3D12_RECT		scissor  = { 0,    0,    static_cast<LONG>(m_width/2),  static_cast<LONG>(m_height/2) };

	pCmdList->RSSetViewports(1, &viewport);
	pCmdList->RSSetScissorRects(1, &scissor);
}

void RenderTargetManager::EndBloomBright(ID3D12GraphicsCommandList6 * pCmdList)
{
	pCmdList->EndRenderPass();

	m_ppBloomBrightColor.Transition(pCmdList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
}

void RenderTargetManager::BeginBlurH(ID3D12GraphicsCommandList6* pCmdList)
{
	// Barrier設定
	m_ppBlurHColor.Transition(pCmdList, D3D12_RESOURCE_STATE_RENDER_TARGET);

	// レンダーパス開始
	D3D12_RENDER_PASS_RENDER_TARGET_DESC rtDesc = {};
	rtDesc.cpuDescriptor		= m_ppBlurHColor.GetHandleRTV().m_handleCPU;
	rtDesc.BeginningAccess.Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_DISCARD;
	rtDesc.EndingAccess.Type	= D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE;

	pCmdList->BeginRenderPass(1, &rtDesc, nullptr, D3D12_RENDER_PASS_FLAG_NONE);


	// ビューポートとシザーの設定
	D3D12_VIEWPORT	viewport = { 0.0f, 0.0f, static_cast<float>(m_width/2), static_cast<float>(m_height/2), 0.0f, 1.0f };
	D3D12_RECT		scissor  = { 0,    0,    static_cast<LONG>(m_width/2),  static_cast<LONG>(m_height/2) };

	pCmdList->RSSetViewports(1, &viewport);
	pCmdList->RSSetScissorRects(1, &scissor);
}

void RenderTargetManager::EndBlurH(ID3D12GraphicsCommandList6 * pCmdList)
{
	pCmdList->EndRenderPass();

	m_ppBlurHColor.Transition(pCmdList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
}

void RenderTargetManager::BeginBlurV(ID3D12GraphicsCommandList6 * pCmdList)
{
	// Barrier設定
	m_ppBlurVColor.Transition(pCmdList, D3D12_RESOURCE_STATE_RENDER_TARGET);

	// レンダーパス開始
	D3D12_RENDER_PASS_RENDER_TARGET_DESC rtDesc = {};
	rtDesc.cpuDescriptor		= m_ppBlurVColor.GetHandleRTV().m_handleCPU;
	rtDesc.BeginningAccess.Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_DISCARD;
	rtDesc.EndingAccess.Type	= D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE;

	pCmdList->BeginRenderPass(1, &rtDesc, nullptr, D3D12_RENDER_PASS_FLAG_NONE);


	// ビューポートとシザーの設定
	D3D12_VIEWPORT	viewport = { 0.0f, 0.0f, static_cast<float>(m_width/2), static_cast<float>(m_height/2), 0.0f, 1.0f };
	D3D12_RECT		scissor  = { 0,    0,    static_cast<LONG>(m_width/2),  static_cast<LONG>(m_height/2) };

	pCmdList->RSSetViewports(1, &viewport);
	pCmdList->RSSetScissorRects(1, &scissor);
}

void RenderTargetManager::EndBlurV(ID3D12GraphicsCommandList6 * pCmdList)
{
	pCmdList->EndRenderPass();

	m_ppBlurVColor.Transition(pCmdList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
}

void RenderTargetManager::BindBackBuffer(ID3D12GraphicsCommandList6* pCmdList)
{
	if (!m_pTargetBuffer) return;

	// レンダーターゲットをセット
	auto dsvHandle = m_gBufferDepth.GetHandleDSV().m_handleCPU;
	pCmdList->OMSetRenderTargets(1, &m_targetRTV, FALSE, &dsvHandle);
}