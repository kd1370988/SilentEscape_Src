#pragma once

namespace Engine::RootSignature
{
	class DescriptorTable
	{
	public:

		DescriptorTable() = default;
		~DescriptorTable() = default;

		DescriptorTable& AddSRV(
			uint32_t reg,
			uint32_t count = 1,
			uint32_t space = 0);

		DescriptorTable& AddUAV(
			uint32_t reg,
			uint32_t count = 1,
			uint32_t space = 0);

		DescriptorTable& AddCBV(
			uint32_t reg,
			uint32_t count = 1,
			uint32_t space = 0);

		DescriptorTable& AddSampler(
			uint32_t reg,
			uint32_t count = 1,
			uint32_t space = 0);

		const std::vector<D3D12_DESCRIPTOR_RANGE>& GetRanges() const;

	private:

		DescriptorTable& AddRange(
			D3D12_DESCRIPTOR_RANGE_TYPE type,
			uint32_t reg,
			uint32_t count,
			uint32_t space);

		std::vector<D3D12_DESCRIPTOR_RANGE> m_ranges;
	};
}