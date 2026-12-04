#pragma once
#include "Material.h"
#include "../Buffer/StructuredBuffer/StructuredBuffer.h"

class MaterialManager
{
public:

	bool Init(ID3D12Device* pDevice, DescriptorPool* pPool, uint32_t maxMaterials = 1024);
	void Term();

	uint32_t RegisterMaterial(const Material::MaterialData& data);

	void UpdateMaterial(uint32_t id,const Material::MaterialData& data);

	void SyncToGPU();

	ID3D12Resource* GetMaterialBuffer();
	D3D12_GPU_DESCRIPTOR_HANDLE GetMaterialBufferSRV() const;
	uint32_t GetMaterialBufferDescriptorIndex() const;

	const Material::MaterialData& GetMaterialData(uint32_t matIdx) const
	{
		return m_materialDataList[matIdx];
	}

private:

	std::vector<Material::MaterialData> m_materialDataList;
	StructuredBuffer					m_materialBuffer;
	bool								m_isDirty = false;
	uint32_t							m_maxMaterials = 0;
};