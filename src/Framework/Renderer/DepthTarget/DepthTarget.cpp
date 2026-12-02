// ==========================
// Includes
// ==========================
#include "DepthTarget.h"

namespace
{
	struct DepthFromat
	{
		DXGI_FORMAT Resource;
		DXGI_FORMAT DSV;
		DXGI_FORMAT SRV;
	};

	DepthFromat GetDepthFormat(DXGI_FORMAT format)
	{
		switch (format)
		{
		case DXGI_FORMAT_D32_FLOAT:
			return {
				DXGI_FORMAT_R32_TYPELESS,
				DXGI_FORMAT_D32_FLOAT,
				DXGI_FORMAT_R32_FLOAT
			};

		case DXGI_FORMAT_D24_UNORM_S8_UINT:
			return {
				DXGI_FORMAT_R24G8_TYPELESS,
				DXGI_FORMAT_D24_UNORM_S8_UINT,
				DXGI_FORMAT_R24_UNORM_X8_TYPELESS
			};

		default:
			assert(false);
			return{};
		}
	}
}

DepthTarget::DepthTarget()
	: m_pTarget(nullptr)
	, m_handleDSV()
	, m_handleSRV()
	, m_pPoolDSV(nullptr)
	, m_pPoolSRV(nullptr)
{
}

DepthTarget::~DepthTarget()
{
	Term();
}

bool DepthTarget::Init
(
	ID3D12Device* pDevice,
	DescriptorPool* pPoolDSV,
	DescriptorPool* pPoolSRV,
	uint32_t		width,
	uint32_t		height,
	DXGI_FORMAT		format,
	float			clearDepth,
	uint8_t			clearStencil
)
{
	if (pDevice == nullptr || pPoolDSV == nullptr || width == 0 || height == 0)
	{
		return false;
	}

	m_width  = width;
	m_height = height;

	m_resourceState = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
	auto formats	= GetDepthFormat(format);

	m_pPoolDSV = pPoolDSV;
	m_pPoolDSV->AddRef();

	m_handleDSV = m_pPoolDSV->AllocHandle();
	if (!m_handleDSV.HasCPU())
	{
		Term();
		return false;
	}

	if (pPoolSRV != nullptr)
	{
		m_pPoolSRV = pPoolSRV;
		m_pPoolSRV->AddRef();

		m_handleSRV = m_pPoolSRV->AllocHandle();
	}

	D3D12_HEAP_PROPERTIES prop = {};
	prop.Type					= D3D12_HEAP_TYPE_DEFAULT;
	prop.CPUPageProperty		= D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
	prop.MemoryPoolPreference	= D3D12_MEMORY_POOL_UNKNOWN;
	prop.CreationNodeMask		= 1;
	prop.VisibleNodeMask		= 1;

	D3D12_RESOURCE_DESC desc = {};
	desc.Dimension			= D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	desc.Alignment			= 0;
	desc.Width				= UINT64(m_width);
	desc.Height				= m_height;
	desc.DepthOrArraySize	= 1;
	desc.MipLevels			= 1;
	desc.Format				= formats.Resource;
	desc.SampleDesc.Count	= 1;
	desc.SampleDesc.Quality = 0;
	desc.Layout				= D3D12_TEXTURE_LAYOUT_UNKNOWN;
	desc.Flags				= D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;

	m_clearDepth   = clearDepth;
	m_clearStencil = clearStencil;

	D3D12_CLEAR_VALUE clearValue;
	clearValue.Format				= formats.DSV;
	clearValue.DepthStencil.Depth	= m_clearDepth;
	clearValue.DepthStencil.Stencil = m_clearStencil;

	auto hr = pDevice->CreateCommittedResource(
		&prop,
		D3D12_HEAP_FLAG_NONE,
		&desc,
		D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,
		&clearValue,
		IID_PPV_ARGS(m_pTarget.GetAddressOf()));
	if (FAILED(hr))
	{
		Term();
		return false;
	}

	m_dsvDesc.ViewDimension			= D3D12_DSV_DIMENSION_TEXTURE2D;
	m_dsvDesc.Format				= formats.DSV;
	m_dsvDesc.Texture2D.MipSlice	= 0;
	m_dsvDesc.Flags					= D3D12_DSV_FLAG_NONE;

	pDevice->CreateDepthStencilView(
		m_pTarget.Get(),
		&m_dsvDesc,
		m_handleDSV.m_handleCPU);

	if (m_handleSRV)
	{
		m_srvDesc.Format						= formats.SRV;
		m_srvDesc.ViewDimension					= D3D12_SRV_DIMENSION_TEXTURE2D;
		m_srvDesc.Shader4ComponentMapping		= D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
		m_srvDesc.Texture2D.MipLevels			= 1;
		m_srvDesc.Texture2D.MostDetailedMip		= 0;
		m_srvDesc.Texture2D.PlaneSlice			= 0;
		m_srvDesc.Texture2D.ResourceMinLODClamp = 0;

		pDevice->CreateShaderResourceView(m_pTarget.Get(), &m_srvDesc, m_handleSRV->m_handleCPU);
	}

	return true;
}

void DepthTarget::Term()
{
	m_pTarget.Reset();

	m_handleSRV.reset();
	m_handleDSV = DescriptorHandle();

	if (m_pPoolDSV != nullptr)
	{
		m_pPoolDSV->Release();
		m_pPoolDSV = nullptr;
	}

	if (m_pPoolSRV != nullptr)
	{
		m_pPoolSRV->Release();
		m_pPoolSRV = nullptr;
	}
}

const DescriptorHandle& DepthTarget::GetHandleDSV() const
{
	return m_handleDSV;
}

const DescriptorHandle& DepthTarget::GetHandleSRV() const
{
	assert(m_handleSRV.has_value());
	return m_handleSRV.value();
}

ID3D12Resource* DepthTarget::GetResource() const
{
	return m_pTarget.Get();
}

D3D12_RESOURCE_DESC DepthTarget::GetDesc() const
{
	if (m_pTarget == nullptr)
	{
		return D3D12_RESOURCE_DESC();
	}

	return m_pTarget->GetDesc();
}

D3D12_DEPTH_STENCIL_VIEW_DESC DepthTarget::GetDSVDesc() const
{
	return m_dsvDesc;
}

D3D12_SHADER_RESOURCE_VIEW_DESC DepthTarget::GetSRVDesc() const
{
	return m_srvDesc;
}

void DepthTarget::ClearView(ID3D12GraphicsCommandList* pCmdList)
{
	pCmdList->ClearDepthStencilView(
		m_handleDSV.m_handleCPU,
		D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL,
		m_clearDepth,
		m_clearStencil,
		0,
		nullptr);
}

void DepthTarget::Transition(ID3D12GraphicsCommandList* pCmdList, D3D12_RESOURCE_STATES newState)
{
	if (m_resourceState == newState)
	{
		return;
	}

	D3D12_RESOURCE_BARRIER barrier = {};
	barrier.Type					= D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Transition.pResource	= m_pTarget.Get();
	barrier.Transition.StateBefore	= m_resourceState;
	barrier.Transition.StateAfter	= newState;
	barrier.Transition.Subresource	= D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;

	pCmdList->ResourceBarrier(1, &barrier);

	m_resourceState = newState;
}
