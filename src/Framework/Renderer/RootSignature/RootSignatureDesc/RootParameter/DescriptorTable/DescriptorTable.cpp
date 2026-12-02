#include "DescriptorTable.h"

Engine::RootSignature::DescriptorTable&
Engine::RootSignature::DescriptorTable::AddSRV
(
	uint32_t reg,
	uint32_t count,
	uint32_t space
)
{
	return AddRange(
		D3D12_DESCRIPTOR_RANGE_TYPE_SRV,
		reg,
		count,
		space);
}

Engine::RootSignature::DescriptorTable&
Engine::RootSignature::DescriptorTable::AddUAV
(
	uint32_t reg,
	uint32_t count,
	uint32_t space
)
{
	return AddRange(
		D3D12_DESCRIPTOR_RANGE_TYPE_UAV,
		reg,
		count,
		space);
}

Engine::RootSignature::DescriptorTable&
Engine::RootSignature::DescriptorTable::AddCBV
(
	uint32_t reg,
	uint32_t count,
	uint32_t space
)
{
	return AddRange(
		D3D12_DESCRIPTOR_RANGE_TYPE_CBV,
		reg,
		count,
		space);
}

Engine::RootSignature::DescriptorTable&
Engine::RootSignature::DescriptorTable::AddSampler
(
	uint32_t reg,
	uint32_t count,
	uint32_t space
)
{
	return AddRange(
		D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER,
		reg,
		count,
		space);
}

const std::vector<D3D12_DESCRIPTOR_RANGE>& 
Engine::RootSignature::DescriptorTable::GetRanges() const
{
	return m_ranges;
}

Engine::RootSignature::DescriptorTable&
Engine::RootSignature::DescriptorTable::AddRange
(
	D3D12_DESCRIPTOR_RANGE_TYPE type,
	uint32_t reg,
	uint32_t count,
	uint32_t space
)
{
	D3D12_DESCRIPTOR_RANGE range{};

	range.RangeType							= type;
	range.NumDescriptors					= count;
	range.BaseShaderRegister				= reg;
	range.RegisterSpace						= space;
	range.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	m_ranges.push_back(range);

	return *this;
}
