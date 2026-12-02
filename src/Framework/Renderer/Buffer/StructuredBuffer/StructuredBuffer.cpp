#include "StructuredBuffer.h"
#include "../../../Graphics/DescriptorPool/DescriptorPool.h"
#include <d3dx12.h>

bool StructuredBuffer::Init
(
	ID3D12Device* pDevice,
	DescriptorPool* pPool,
	size_t elementCount,
	size_t stride
)
{
	m_count  = elementCount;
	m_stride = stride;
	const UINT64 bufferSize = static_cast<UINT64>(m_count) * m_stride;

	// 1. リソースの作成
	auto heapProps	= CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD);
	auto resDesc	= CD3DX12_RESOURCE_DESC::Buffer(bufferSize);

	HRESULT hr = pDevice->CreateCommittedResource(
		&heapProps,
		D3D12_HEAP_FLAG_NONE,
		&resDesc,
		D3D12_RESOURCE_STATE_GENERIC_READ,
		nullptr,
		IID_PPV_ARGS(&m_bufferResource));

	if (FAILED(hr)) return false;

	m_currentState = D3D12_RESOURCE_STATE_GENERIC_READ;

	// 2. 常時Map
	m_bufferResource->Map(0, nullptr, &m_pMappedData);

	if(pPool)
	{
		// ハンドル確保
		m_srvHandle = pPool->AllocHandle();

		// 3. SRVの作成 
		D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
		srvDesc.Format						= DXGI_FORMAT_UNKNOWN;
		srvDesc.ViewDimension				= D3D12_SRV_DIMENSION_BUFFER;
		srvDesc.Shader4ComponentMapping		= D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
		srvDesc.Buffer.FirstElement			= 0;
		srvDesc.Buffer.NumElements			= (UINT)m_count;
		srvDesc.Buffer.StructureByteStride	= (UINT)m_stride;
		srvDesc.Buffer.Flags				= D3D12_BUFFER_SRV_FLAG_NONE;

		pDevice->CreateShaderResourceView(m_bufferResource.Get(), &srvDesc, m_srvHandle.m_handleCPU);
	}

	return true;
}

bool StructuredBuffer::Init(ID3D12Device* pDevice, DescriptorPool* pPool, uint32_t count, uint32_t stride, const void* data, DirectX::ResourceUploadBatch& batch)
{
	if (!pDevice || !data || count == 0 || stride == 0) return false;

	m_count = count;
	m_stride = stride;

	const UINT64 bufferSize = static_cast<UINT64>(m_count) * m_stride;

	auto heapProps = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
	auto resDesc   = CD3DX12_RESOURCE_DESC::Buffer(bufferSize);

	auto hr = pDevice->CreateCommittedResource(
		&heapProps,
		D3D12_HEAP_FLAG_NONE,
		&resDesc,
		D3D12_RESOURCE_STATE_COMMON,
		nullptr,
		IID_PPV_ARGS(&m_bufferResource));

	if (FAILED(hr))
	{
		return false;
	}

	D3D12_SUBRESOURCE_DATA subResourceData = {};
	subResourceData.pData		= data;
	subResourceData.RowPitch	= bufferSize;
	subResourceData.SlicePitch	= subResourceData.RowPitch;

	batch.Upload(m_bufferResource.Get(), 0, &subResourceData, 1);

	batch.Transition(
		m_bufferResource.Get(),
		D3D12_RESOURCE_STATE_COPY_DEST,
		D3D12_RESOURCE_STATE_GENERIC_READ);

	m_currentState = D3D12_RESOURCE_STATE_GENERIC_READ;

	if (pPool)
	{
		m_srvHandle = pPool->AllocHandle();

		D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
		srvDesc.Format						= DXGI_FORMAT_UNKNOWN;
		srvDesc.ViewDimension				= D3D12_SRV_DIMENSION_BUFFER;
		srvDesc.Shader4ComponentMapping		= D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
		srvDesc.Buffer.FirstElement			= 0;
		srvDesc.Buffer.NumElements			= (UINT)m_count;
		srvDesc.Buffer.StructureByteStride	= (UINT)m_stride;
		srvDesc.Buffer.Flags				= D3D12_BUFFER_SRV_FLAG_NONE;

		pDevice->CreateShaderResourceView(m_bufferResource.Get(), &srvDesc, m_srvHandle.m_handleCPU);
	}

	return true;
}

void StructuredBuffer::UpdateRaw(const void* pData, size_t dataSize)
{
	if (!m_pMappedData || !pData) return;

	memcpy(m_pMappedData, pData, dataSize);
}

void StructuredBuffer::Term()
{
	if (m_bufferResource)
	{
		if(m_pMappedData != nullptr)
		{
			m_bufferResource->Unmap(0, nullptr);
			m_pMappedData = nullptr;
		}
		m_bufferResource.Reset();
	}
}