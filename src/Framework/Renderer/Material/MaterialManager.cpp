#include "MaterialManager.h"

bool MaterialManager::Init(ID3D12Device* pDevice, DescriptorPool* pPool, uint32_t maxMaterials)
{
	m_maxMaterials = maxMaterials;
	m_materialDataList.reserve(m_maxMaterials);

	return m_materialBuffer.Init(pDevice,pPool,m_maxMaterials,sizeof(Material::MaterialData));
}

void MaterialManager::Term()
{
	m_materialBuffer.Term();
	m_materialDataList.clear();
}

uint32_t MaterialManager::RegisterMaterial(const Material::MaterialData& data)
{
	assert(m_materialDataList.size() < m_maxMaterials && "Material limit exceeded");

	uint32_t id = static_cast<uint32_t>(m_materialDataList.size());
	m_materialDataList.push_back(data);
	m_isDirty = true;
	return id;
}

void MaterialManager::UpdateMaterial(uint32_t id, const Material::MaterialData& data)
{
	assert(id < m_materialDataList.size());
	m_materialDataList[id] = data;
	m_isDirty			   = true;
}

void MaterialManager::SyncToGPU()
{
	if (!m_isDirty) return;

	m_materialBuffer.UpdateRaw(m_materialDataList.data(), sizeof(Material::MaterialData) * m_materialDataList.size());
	m_isDirty = false;
}

ID3D12Resource* MaterialManager::GetMaterialBuffer()
{
	return m_materialBuffer.GetResource();
}

D3D12_GPU_DESCRIPTOR_HANDLE MaterialManager::GetMaterialBufferSRV() const
{
	return m_materialBuffer.GetHandleGPU();
}

uint32_t MaterialManager::GetMaterialBufferDescriptorIndex() const
{
	return m_materialBuffer.GetSRVDescriptorIndex();
}
