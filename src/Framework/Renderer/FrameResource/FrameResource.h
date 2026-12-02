#pragma once

#include "../Buffer/ConstantBuffer/ConstantBuffer.h"

// ==========================
// FrameResource
// ==========================
class FrameResource
{
public:

	static const uint32_t MAX_DRAW_OBJECT = 10000;

	FrameResource(ID3D12Device* pDevice,uint32_t frameIndex)
		: m_frameIndex(frameIndex)
	{
		pDevice->CreateCommandAllocator(
			D3D12_COMMAND_LIST_TYPE_DIRECT,
			IID_PPV_ARGS(m_cmdAlloc.GetAddressOf()));

		m_cbCamera.CreateBuffer(pDevice, 1);
		m_cbDirLight.CreateBuffer(pDevice, 1);
		m_cbAmbient.CreateBuffer(pDevice, 1);
		m_cbMesh.CreateBuffer(pDevice, MAX_DRAW_OBJECT);
		m_cbUnlitMesh.CreateBuffer(pDevice, MAX_DRAW_OBJECT);
		m_cbOutlineMesh.CreateBuffer(pDevice, MAX_DRAW_OBJECT);
		m_cbCS.CreateBuffer(pDevice, 1);
		m_cbShadowMesh.CreateBuffer(pDevice, MAX_DRAW_OBJECT * Engine::RenderConstants::NUM_CASCADES);
		m_cbStaticShadow.CreateBuffer(pDevice, 1);
		m_cbStaticShadowMesh.CreateBuffer(pDevice, MAX_DRAW_OBJECT * Engine::RenderConstants::NUM_CASCADES);
		m_cbSkinning.CreateBuffer(pDevice, MAX_DRAW_OBJECT);
		m_cbPointLights.CreateBuffer(pDevice, 1);
		m_cbSpotLights.CreateBuffer(pDevice, 1);
		m_cbCapsuleLights.CreateBuffer(pDevice, 1);
	}

	~FrameResource() {}

	void ResetAlloc()
	{
		m_cmdAlloc->Reset();
	}

	ID3D12CommandAllocator* GetAlloc() const
	{
		return m_cmdAlloc.Get();
	}

	uint64_t GetFenceValue() const
	{
		return m_fenceValue;
	}

	void SetFenceValue(uint64_t value)
	{
		m_fenceValue = value;
	}

	uint32_t GetFrameIndex() const
	{
		return m_frameIndex;
	}

	// バッファゲッター関数
	ConstantBuffer<Engine::RenderConstants::CbCamera>&		  GetCameraCB()			{ return m_cbCamera; }
	ConstantBuffer<Engine::RenderConstants::CbDirLight>&	  GetDirLightCB()		{ return m_cbDirLight; }
	ConstantBuffer<Engine::RenderConstants::CbAmbient>&		  GetAmbientCB()		{ return m_cbAmbient; }
	ConstantBuffer<Engine::RenderConstants::CbMesh>&		  GetMeshCB()			{ return m_cbMesh; }
	ConstantBuffer<Engine::RenderConstants::CbMesh>&		  GetUnlitMeshCB()		{ return m_cbUnlitMesh; }
	ConstantBuffer<Engine::RenderConstants::CbMesh>&		  GetOutlineMeshCB()	{ return m_cbOutlineMesh; }
	ConstantBuffer<Engine::RenderConstants::CbCascadeShadow>& GetCSCB()				{ return m_cbCS; }
	ConstantBuffer<Engine::RenderConstants::CbMesh>&		  GetShadowMesh()		{ return m_cbShadowMesh; }
	ConstantBuffer<Engine::RenderConstants::CbStaticShadow>&  GetStaticShadowCB()	{ return m_cbStaticShadow; }
	ConstantBuffer<Engine::RenderConstants::CbMesh>&		  GetStaticShadowMesh() { return m_cbStaticShadowMesh; }
	ConstantBuffer<Engine::RenderConstants::CbSkinning>&	  GetSkinningCB()		{ return m_cbSkinning; }
	ConstantBuffer<Engine::RenderConstants::CbPointLights>&   GetPointLightsCB()	{ return m_cbPointLights; }
	ConstantBuffer<Engine::RenderConstants::CbSpotLights>&	  GetSpotLightsCB()		{ return m_cbSpotLights; }
	ConstantBuffer<Engine::RenderConstants::CbCapsuleLights>& GetCapsuleLightsCB()	{ return m_cbCapsuleLights; }

private:

	uint32_t m_frameIndex = 0;

	ComPtr<ID3D12CommandAllocator>	m_cmdAlloc;
	uint64_t						m_fenceValue = 0;

	// 定数バッファ
	ConstantBuffer<Engine::RenderConstants::CbCamera>		 m_cbCamera;
	ConstantBuffer<Engine::RenderConstants::CbDirLight>		 m_cbDirLight;
	ConstantBuffer<Engine::RenderConstants::CbAmbient>		 m_cbAmbient;
	ConstantBuffer<Engine::RenderConstants::CbMesh>			 m_cbMesh;
	ConstantBuffer<Engine::RenderConstants::CbMesh>			 m_cbUnlitMesh;
	ConstantBuffer<Engine::RenderConstants::CbMesh>			 m_cbOutlineMesh;
	ConstantBuffer<Engine::RenderConstants::CbCascadeShadow> m_cbCS;
	ConstantBuffer<Engine::RenderConstants::CbMesh>			 m_cbShadowMesh;
	ConstantBuffer<Engine::RenderConstants::CbStaticShadow>  m_cbStaticShadow;
	ConstantBuffer<Engine::RenderConstants::CbMesh>			 m_cbStaticShadowMesh;
	ConstantBuffer<Engine::RenderConstants::CbSkinning>		 m_cbSkinning;
	ConstantBuffer<Engine::RenderConstants::CbPointLights>   m_cbPointLights;
	ConstantBuffer<Engine::RenderConstants::CbSpotLights>    m_cbSpotLights;
	ConstantBuffer<Engine::RenderConstants::CbCapsuleLights> m_cbCapsuleLights;
};