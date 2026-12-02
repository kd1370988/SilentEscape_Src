// ==========================
// Includes
// ==========================
#include "IndexBuffer.h"

bool IndexBuffer::CreateBuffer(ID3D12Device* pDevice, size_t size, const void* data)
{
	// インデックスバッファの生成
	D3D12_HEAP_PROPERTIES heapProp = {};
	heapProp.Type					= D3D12_HEAP_TYPE_UPLOAD;
	heapProp.CPUPageProperty		= D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
	heapProp.MemoryPoolPreference	= D3D12_MEMORY_POOL_UNKNOWN;
	heapProp.CreationNodeMask		= 1;
	heapProp.VisibleNodeMask		= 1;

	D3D12_RESOURCE_DESC resDesc = {};
	resDesc.Dimension			= D3D12_RESOURCE_DIMENSION_BUFFER;
	resDesc.Width				= size;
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
		return false;
	}
	// インデックスバッファをマップ
	void* mappedData = nullptr;
	m_bufferResource->Map(0, nullptr, &mappedData);
	memcpy(mappedData, data, size);

	m_bufferResource->Unmap(0, nullptr);

	m_indexBufferView.BufferLocation = m_bufferResource->GetGPUVirtualAddress();
	m_indexBufferView.SizeInBytes	 = static_cast<UINT>(size);
	m_indexBufferView.Format		 = DXGI_FORMAT_R32_UINT; // 32ビットインデックス

	return true;
}

void IndexBuffer::Term()
{
	m_bufferResource.Reset();
	memset(&m_indexBufferView, 0, sizeof(m_indexBufferView));
}
