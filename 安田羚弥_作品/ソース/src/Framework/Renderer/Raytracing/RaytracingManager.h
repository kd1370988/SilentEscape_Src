#pragma once

// ==========================
// RaytracingManager Class
// ==========================
class RaytracingManager
{
public:

	RaytracingManager(ID3D12Device5* pDevice);
	~RaytracingManager() = default;

	void Build(ID3D12GraphicsCommandList6* pCmdList, const std::vector<Render::Item>& items, uint32_t frameIndex);

	D3D12_GPU_VIRTUAL_ADDRESS GetTLASAddress(uint32_t frameIndex) const
	{
		if (!m_tlas[frameIndex]) return 0;
		return m_tlas[frameIndex]->GetGPUVirtualAddress();
	}

	ID3D12Resource* GetGeometryDataBuffer(uint32_t frameIndex) const
	{
		return m_geometryDataBuffer[frameIndex].GetResource();
	}
	uint32_t GetGeometryDataBufferIdx(uint32_t frameIndex) const
	{
		return m_geometryDataBuffer[frameIndex].GetSRVDescriptorIndex();
	}

	static ComPtr<ID3D12Resource> CreateBuffer(ID3D12Device5* pDevice,UINT64 size, D3D12_RESOURCE_FLAGS flags, D3D12_RESOURCE_STATES state);

	void ClearData();

private:

	// オブジェクト毎のBLAS識別キー
	struct BLASKey
	{
		Engine::Util::Guid  ObjectGUID;
		const Mesh*			MeshPrt = nullptr;
		uint32_t			StartIndex = 0;

		bool operator<(const BLASKey& other) const
		{
			if (ObjectGUID != other.ObjectGUID) return ObjectGUID < other.ObjectGUID;

			if (MeshPrt != other.MeshPrt) return std::less<const Mesh*>{}(MeshPrt, other.MeshPrt);

			return StartIndex < other.StartIndex;
		}
	};

	ID3D12Device5* m_pDevice5 = nullptr;

	std::map<BLASKey, ComPtr<ID3D12Resource>> m_blasMap;
	std::map<BLASKey, ComPtr<ID3D12Resource>> m_blasScratchMap;

	ComPtr<ID3D12Resource> m_instanceDescBuffer[Engine::Config::FrameCount];
	ComPtr<ID3D12Resource> m_tlas[Engine::Config::FrameCount];
	ComPtr<ID3D12Resource> m_tlasScratch[Engine::Config::FrameCount];

	struct RaytracingGeometryData
	{
		uint32_t VertexBufferIndex;
		uint32_t IndexBufferIndex;
		uint32_t MaterialIndex;
		uint32_t IndexStart;
		uint32_t VertexOffset;
	};
	StructuredBuffer m_geometryDataBuffer[Engine::Config::FrameCount];
};