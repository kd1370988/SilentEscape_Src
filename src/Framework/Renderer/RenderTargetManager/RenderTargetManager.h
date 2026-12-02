#pragma once

#include "../ColorTarget/ColorTarget.h"
#include "../DepthTarget/DepthTarget.h"

// =================================
// RenderTargetManager class
// =================================
class RenderTargetManager
{
public:

	struct GBufferIndices
	{
		uint32_t AlbedoIdx;
		uint32_t NormalIdx;
		uint32_t MetallicIdx;
		uint32_t OutlineMaskIdx;
		uint32_t DepthIdx;
	};

	RenderTargetManager();
	~RenderTargetManager();

	// 初期化
	void Init(ID3D12Device* pDevice,const DirectX::SimpleMath::Color& clearColor = {0.0f,0.0f,1.0f,1.0f});

	// 画面リサイズ
	void OnResize(ID3D12Device* pDevice, uint32_t width, uint32_t height);

	// リソースステイトのリセット
	void ResetResourceStates(ID3D12GraphicsCommandList6* pCmdList);

	// 解放
	void Term();

	// ========== Shadow ==========
	void GetShadowMapSRVHandles(D3D12_GPU_DESCRIPTOR_HANDLE* outHandles);

	void BeginStaticShadowPass(ID3D12GraphicsCommandList6* pCmdList);
	void EndStaticShadowPass(ID3D12GraphicsCommandList6* pCmdList);

	void BeginShadowPass(ID3D12GraphicsCommandList6* pCmdList, int cascadeIdx);
	void EndShadowPass(ID3D12GraphicsCommandList6* pCmdList, int cascadeIdx);
	
	DepthTarget* GetShadowMap(int cascadeIdx)	{ return &m_shadowMap[cascadeIdx]; }
	DepthTarget* GetStaticShadowMap()			{ return &m_staticShadowMap; }
	// ============================

	// ========== GBuffer ==========
	ColorTarget* GetGBuffer(int idx)			{ return &m_gBuffers[idx]; }
	DepthTarget* GetGBufferDepth()				{ return &m_gBufferDepth; }
	ColorTarget* GetSceneColor()				{ return &m_sceneColor; }

	void GetGBufferRTVHandles(D3D12_CPU_DESCRIPTOR_HANDLE* outHandles);
	void GetGBufferSRVHandles(D3D12_GPU_DESCRIPTOR_HANDLE* outHandles);

	void BeginGBufferPass(ID3D12GraphicsCommandList6* pCmdList);
	void EndGBufferPass(ID3D12GraphicsCommandList6* pCmdList);

	GBufferIndices GetGBufferIndices()
	{
		GBufferIndices indices = {};
		indices.AlbedoIdx		= m_gBuffers[0].GetHandleSRV().GetIndex();
		indices.NormalIdx		= m_gBuffers[1].GetHandleSRV().GetIndex();
		indices.MetallicIdx		= m_gBuffers[2].GetHandleSRV().GetIndex();
		indices.OutlineMaskIdx	= m_gBuffers[3].GetHandleSRV().GetIndex();
		indices.DepthIdx		= m_gBufferDepth.GetHandleSRV().GetIndex();

		return indices;
	}
	// =============================

	// ========== Lighting ==========
	void BeginLightingPass(ID3D12GraphicsCommandList6* pCmdList);
	void EndLightingPass(ID3D12GraphicsCommandList6* pCmdList);

	ColorTarget* GetRayLighting()				{ return &m_rayLighting; }
	uint32_t	 GetRayLightingSRVIndex() const { return m_rayLighting.GetHandleSRV().GetIndex(); }

	void BeginRayLightingPass(ID3D12GraphicsCommandList6* pCmdList);
	void EndRayLightingPass(ID3D12GraphicsCommandList6* pCmdList);
	// ==============================

	// ========== Unlit ==========
	void BeginUnlitPass(ID3D12GraphicsCommandList6* pCmdList);
	void EndUnlitPass(ID3D12GraphicsCommandList6* pCmdList);
	// ==============================

	// =========== Reflection ===========
	ColorTarget* GetReflectionMap() { return &m_reflectionMap; }
	// ==================================

	// ============ Sprite3D  ============
	void BeginSprite3DPass(ID3D12GraphicsCommandList6* pCmdList);
	void EndSprite3DPass(ID3D12GraphicsCommandList6* pCmdList);
	// ===================================

	// ============  Outline  ============
	void BeginOutlinePass(ID3D12GraphicsCommandList6* pCmdList);
	void EndOutlinePass(ID3D12GraphicsCommandList6* pCmdList);
	// ==================================

	// ============  Effect  ============
	void BeginEffectPass(ID3D12GraphicsCommandList6* pCmdList);
	void EndEffectPass(ID3D12GraphicsCommandList6* pCmdList);
	// ==================================

	// ============  PP  ============
	void ResetPPStates();

	void BeginPPPass(ID3D12GraphicsCommandList6* pCmdList);
	void EndPPPass(ID3D12GraphicsCommandList6* pCmdList);

	uint32_t GetCurrentInputSRVIndex()const
	{
		return m_pCurrentInput->GetHandleSRV().GetIndex();
	}

	//--------------- Bloom ---------------
	void BeginBloomBright(ID3D12GraphicsCommandList6* pCmdList);
	void EndBloomBright(ID3D12GraphicsCommandList6* pCmdList);

	void BeginBlurH(ID3D12GraphicsCommandList6* pCmdList);
	void EndBlurH(ID3D12GraphicsCommandList6* pCmdList);

	void BeginBlurV(ID3D12GraphicsCommandList6* pCmdList);
	void EndBlurV(ID3D12GraphicsCommandList6* pCmdList);
	
	uint32_t GetBloomBrightSRVIndex() const
	{
		return m_ppBloomBrightColor.GetHandleSRV().GetIndex();
	}

	uint32_t GetBlurHSRVIndex() const
	{
		return m_ppBlurHColor.GetHandleSRV().GetIndex();
	}

	uint32_t GetBlurVSRVIndex() const
	{
		return m_ppBlurVColor.GetHandleSRV().GetIndex();
	}
	//-------------------------------------
	// ==============================

	// ========== BackBuffer ==========
	void BindBackBuffer(ID3D12GraphicsCommandList6* pCmdList);

	void SetCurrentBackBuffer(ID3D12Resource* res, D3D12_CPU_DESCRIPTOR_HANDLE rtv)
	{
		m_pTargetBuffer = res;
		m_targetRTV		= rtv;
	}
	// ================================

private:
	
	static constexpr int GBUFFER_COUNT = 4;

	ColorTarget m_gBuffers[GBUFFER_COUNT];
	uint32_t	m_width  = 0;
	uint32_t	m_height = 0;
	DepthTarget m_gBufferDepth;

	// シャドウマップ
	DepthTarget m_shadowMap[Engine::RenderConstants::NUM_CASCADES];
	DepthTarget m_staticShadowMap;

	// ライティング
	ColorTarget m_rayLighting;

	// リフレクトマップ
	ColorTarget m_reflectionMap;

	// ライティング結果
	ColorTarget m_sceneColor;

	// ポストプロセス用
	ColorTarget m_ppWorkColor;
	ColorTarget* m_pCurrentInput = nullptr;		// 入力用Targetポインタ
	ColorTarget* m_pCurrentOutput = nullptr;	// 出力用Targetポインタ

	// Bloom用
	ColorTarget m_ppBloomBrightColor;
	ColorTarget m_ppBlurHColor;
	ColorTarget m_ppBlurVColor;

	ID3D12Resource* m_pTargetBuffer = nullptr;
	D3D12_CPU_DESCRIPTOR_HANDLE m_targetRTV = {};

	DescriptorPool* m_pPoolRTV = nullptr;
	DescriptorPool* m_pPoolDSV = nullptr;
	DescriptorPool* m_pPoolRES = nullptr;

};