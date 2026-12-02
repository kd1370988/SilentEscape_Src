#pragma once

// =================================
// ComputeSkinningPass class
// =================================
class ComputeSkinningPass
{
public:

	struct SkinnedVertex
	{
		DirectX::SimpleMath::Vector3 Position;
		DirectX::SimpleMath::Vector3 Normal;
		DirectX::SimpleMath::Vector2 UV;
		DirectX::SimpleMath::Vector4 Tangent;
	};

	ComputeSkinningPass();
	~ComputeSkinningPass();

	bool Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager);

	void Execute(
		ID3D12GraphicsCommandList6* pCmdList,
		FrameResource* pCurrFrameResource,
		Render::SceneData& sceneData);

	void Reset(FrameResource* pCurrFrameResource);

private:

	void DispatchComputeShader(
		ID3D12GraphicsCommandList6* pCmdList,
		const Render::Item& item,
		std::shared_ptr<Buffer> pOutputBuffer,
		FrameResource* pCurrFrameResource,
		uint32_t drawIndex);

	std::vector<std::shared_ptr<Buffer>> m_activeBuffers;

	PipelineState* m_pPSO = nullptr;
	Engine::RootSignature::RootSignature* m_pRootSig = nullptr;
};