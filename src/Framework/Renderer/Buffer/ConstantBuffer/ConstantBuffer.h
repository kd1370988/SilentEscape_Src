#pragma once
// ==========================
// Includes
// ==========================
#include "../BaseBuffer/BaseBuffer.h"

// ==========================
// ConstantBuffer Class
// ==========================
template<typename T>
class ConstantBuffer : public Buffer
{
public:
	ConstantBuffer() = default;
	~ConstantBuffer()
	{
		Term();
	}

	bool CreateBuffer(ID3D12Device* pDevice,uint32_t count)
	{
		if (count == 0)
		{
			return false;
		}
		m_count  = count;
		m_stride = (sizeof(T) + 255) & ~255; // 256バイトアライメント

		size_t totalSize = m_stride * count;

		// 定数バッファの生成
		D3D12_HEAP_PROPERTIES heapProp = {};
		heapProp.Type					= D3D12_HEAP_TYPE_UPLOAD;
		heapProp.CPUPageProperty		= D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
		heapProp.MemoryPoolPreference	= D3D12_MEMORY_POOL_UNKNOWN;
		heapProp.CreationNodeMask		= 1;
		heapProp.VisibleNodeMask		= 1;

		D3D12_RESOURCE_DESC resDesc = {};
		resDesc.Dimension			= D3D12_RESOURCE_DIMENSION_BUFFER;
		resDesc.Width				= UINT64(totalSize);
		resDesc.Height				= 1;
		resDesc.DepthOrArraySize	= 1;
		resDesc.MipLevels			= 1;
		resDesc.Format				= DXGI_FORMAT_UNKNOWN;
		resDesc.SampleDesc.Count	= 1;
		resDesc.Layout				= D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
		resDesc.Flags				= D3D12_RESOURCE_FLAG_NONE;

		auto hr = pDevice->CreateCommittedResource(
			&heapProp,
			D3D12_HEAP_FLAG_NONE,
			&resDesc,
			D3D12_RESOURCE_STATE_GENERIC_READ,
			nullptr,
			IID_PPV_ARGS(&m_bufferResource));
		if (FAILED(hr))
		{
			m_bufferResource.Reset();
			return false;
		}

		// 定数バッファをマップ
		void* mapped = nullptr;
		hr = m_bufferResource->Map(0, nullptr, &mapped);
		if (FAILED(hr))
		{
			m_bufferResource.Reset();
			return false;
		}

		m_mappedData = reinterpret_cast<uint8_t*>(mapped);

		return true;
	}

	void UpdateBuffer(uint32_t index,const T& data)
	{
		assert(m_mappedData != nullptr && "Buffer not initialized");
		assert(index < m_count&&"index error");
		memcpy(m_mappedData + index * m_stride, &data, sizeof(T));
	}

	D3D12_GPU_VIRTUAL_ADDRESS GetGPUAddress(uint32_t index) const
	{
		assert(index < m_count && "index error");
		return m_bufferResource->GetGPUVirtualAddress() + index * m_stride;
	}

	void Term() override
	{
		if (m_bufferResource)
		{
			m_bufferResource->Unmap(0, nullptr);
			m_bufferResource.Reset();
		}

		m_mappedData = nullptr;
	}

	uint32_t GetCount() const
	{
		return m_count;
	}

	uint32_t GetStride() const
	{
		return m_stride;
	}

	size_t GetBufferSize() const
	{
		return m_stride * m_count;
	}

	BufferType GetType() const override
	{
		return BufferType::Constant;
	}

private:

	uint8_t* m_mappedData = nullptr;
	uint32_t m_count = 0;
	uint32_t m_stride = 0;
};