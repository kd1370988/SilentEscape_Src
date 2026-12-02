#pragma once

// ==========================
// Includes
// ==========================
#include "../PostProcessPass/PostProcessManager.h"

// =================================
// Forward Declarations
// =================================
class BasePass;
class ComputeSkinningPass;
class HearingCSPass;
class AudioRaytracingPass;
class Sprite3DPass;
class UIPass;
class LinePass;
class PipelineManager;
class FrameResource;
class RenderTargetManager;

// =================================
// RenderPassManager class
// =================================
class RenderPassManager
{
public:

	RenderPassManager();
	~RenderPassManager();

	void RegisterEvent();

	void AddPass(std::shared_ptr<BasePass> pass);
	void SetComputeSkinningPass(std::shared_ptr<ComputeSkinningPass> pass);
	void SetHearingCSPass(std::shared_ptr<HearingCSPass> pass);
	void SetAudioRaytracingPass(std::shared_ptr<AudioRaytracingPass> pass);
	void SetUIPass(std::shared_ptr<UIPass> pass);
	void SetLinePass(std::shared_ptr<LinePass> pass);
	void SetSprite3DPass(std::shared_ptr<Sprite3DPass> pass);

	ComputeSkinningPass* GetComputeSkinningPass() const { return m_computeSkinningPass.get(); }
	HearingCSPass*		 GetHearingCSPass()		  const { return m_hearingCSPass.get(); }
	AudioRaytracingPass* GetRaytracingPass()	  const { return m_audioRaytracingPass.get(); }
	UIPass*				 GetUIPass()			  const { return m_uiPass.get(); }
	LinePass*			 GetLinePass()			  const { return m_linePass.get(); }
	Sprite3DPass*		 GetSprite3DPass()		  const { return m_sprite3DPass.get(); }

	PostProcessManager* GetPostProcessManager() const { return m_upPPManager.get(); }

	void ExecuteAll(
		ID3D12GraphicsCommandList6* pCmdList,
		PipelineManager* pPipelineManager,
		FrameResource* pCurrFrameResource,
		RenderTargetManager* pRTManager,
		Render::SceneData& sceneData);

private:

	std::vector<std::shared_ptr<BasePass>>	m_passes;
	std::shared_ptr<ComputeSkinningPass>	m_computeSkinningPass;
	std::shared_ptr<HearingCSPass>			m_hearingCSPass;
	std::shared_ptr<AudioRaytracingPass>	m_audioRaytracingPass;
	std::shared_ptr<UIPass>					m_uiPass;
	std::shared_ptr<LinePass>				m_linePass;
	std::shared_ptr<Sprite3DPass>			m_sprite3DPass;

	std::unique_ptr<PostProcessManager>		m_upPPManager;
};