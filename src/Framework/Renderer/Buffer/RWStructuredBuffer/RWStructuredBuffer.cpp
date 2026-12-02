#include "RWStructuredBuffer.h"
#include <d3dx12.h>

bool RWStructuredBuffer::Init
(
	ID3D12Device* pDevice,
	DescriptorPool* pPool,
	size_t elementCount,
	size_t stride
)
{
	if (!pDevice || elementCount == 0 || stride == 0) return false;

	m_count	 = elementCount;
	m_stride = stride;
	const UINT64 bufferSize = static_cast<UINT64>(m_count * m_stride);

	// リソース生成
	auto heapProps = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
	auto resDesc   = CD3DX12_RESOURCE_DESC::Buffer(bufferSize,D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);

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

	m_currentState = D3D12_RESOURCE_STATE_COMMON;

	if (pPool)
	{
		m_srvHandle = pPool->AllocHandle();
		m_uavHandle = pPool->AllocHandle();

		// SRV 作成
		D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
		srvDesc.Format						= DXGI_FORMAT_UNKNOWN;
		srvDesc.ViewDimension				= D3D12_SRV_DIMENSION_BUFFER;
		srvDesc.Shader4ComponentMapping		= D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
		srvDesc.Buffer.FirstElement			= 0;
		srvDesc.Buffer.NumElements			= (UINT)m_count;
		srvDesc.Buffer.StructureByteStride	= (UINT)m_stride;
		srvDesc.Buffer.Flags				= D3D12_BUFFER_SRV_FLAG_NONE;

		pDevice->CreateShaderResourceView(m_bufferResource.Get(), &srvDesc, m_srvHandle.m_handleCPU);

		// UAV 作成
		D3D12_UNORDERED_ACCESS_VIEW_DESC uavDesc = {};
		uavDesc.Format						= DXGI_FORMAT_UNKNOWN;
		uavDesc.ViewDimension				= D3D12_UAV_DIMENSION_BUFFER;
		uavDesc.Buffer.FirstElement			= 0;
		uavDesc.Buffer.NumElements			= static_cast<UINT>(m_count);
		uavDesc.Buffer.StructureByteStride	= static_cast<UINT>(m_stride);
		uavDesc.Buffer.CounterOffsetInBytes = 0;
		uavDesc.Buffer.Flags				= D3D12_BUFFER_UAV_FLAG_NONE;

		pDevice->CreateUnorderedAccessView(m_bufferResource.Get(), nullptr, &uavDesc, m_uavHandle.m_handleCPU);
	}

	return true;
}

void RWStructuredBuffer::Term()
{
	if (m_bufferResource)
	{
		m_bufferResource.Reset();
	}
	m_count		   = 0;
	m_stride	   = 0;
	m_currentState = D3D12_RESOURCE_STATE_COMMON;
}
