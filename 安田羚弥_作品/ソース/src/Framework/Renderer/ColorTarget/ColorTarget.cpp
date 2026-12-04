// ==========================
// Includes
// ==========================
#include "ColorTarget.h"

namespace {
	// =========================
	// SRGBフォーマット変換
	// =========================
	DXGI_FORMAT ConvertToSRGB(DXGI_FORMAT format)
	{
		DXGI_FORMAT result = format;
		switch (format)
		{
		case DXGI_FORMAT_R8G8B8A8_UNORM:
		{
			result = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
		}
		break;

		case DXGI_FORMAT_BC1_UNORM:
		{
			result = DXGI_FORMAT_BC1_UNORM_SRGB;
		}
		break;

		case DXGI_FORMAT_BC2_UNORM:
		{
			result = DXGI_FORMAT_BC2_UNORM_SRGB;
		}
		break;

		case DXGI_FORMAT_BC3_UNORM:
		{
			result = DXGI_FORMAT_BC3_UNORM_SRGB;
		}
		break;

		case DXGI_FORMAT_B8G8R8A8_UNORM:
		{
			result = DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
		}
		break;

		case DXGI_FORMAT_B8G8R8X8_UNORM:
		{
			result = DXGI_FORMAT_B8G8R8X8_UNORM_SRGB;
		}
		break;

		case DXGI_FORMAT_BC7_UNORM:
		{
			result = DXGI_FORMAT_BC7_UNORM_SRGB;
		}
		break;

		default:
			break;
		}
		return result;
	}

} // namespace

ColorTarget::ColorTarget()
	:m_pTarget(nullptr)
	, m_handleRTV()
	, m_handleSRV()
	, m_pPoolRTV(nullptr)
	, m_pPoolSRV(nullptr)
	, m_rtvDesc()
	, m_srvDesc()
	, m_resourceState(D3D12_RESOURCE_STATE_PRESENT)
{
	m_clearColor[0] = 0.0f;
	m_clearColor[1] = 0.1f;
	m_clearColor[2] = 0.3f;
	m_clearColor[3] = 1.0f;
}

ColorTarget::~ColorTarget()
{
	Term();
}

bool ColorTarget::Init
(
	ID3D12Device*	pDevice,
	DescriptorPool* pPoolRTV,
	DescriptorPool* pPoolSRV,
	uint32_t		width,
	uint32_t		height,
	DXGI_FORMAT		format,
	float			clearColor[4],
	bool			isSRGB,
	bool			createUAV
)
{
	Term();

	if (pDevice == nullptr || pPoolRTV == nullptr || width == 0 || height == 0)
	{
		return false;
	}

	m_resourceState = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;

	m_pPoolRTV = pPoolRTV;
	m_pPoolRTV->AddRef();

	m_handleRTV = m_pPoolRTV->AllocHandle();
	if (!m_handleRTV.HasCPU())
	{
		return false;
	}

	if (pPoolSRV != nullptr)
	{
		m_pPoolSRV = pPoolSRV;
		m_pPoolSRV->AddRef();

		m_handleSRV = m_pPoolSRV->AllocHandle();

		if (createUAV)
		{
			m_handleUAV = m_pPoolSRV->AllocHandle();
		}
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
	desc.Width				= UINT64(width);
	desc.Height				= height;
	desc.DepthOrArraySize	= 1;
	desc.MipLevels			= 1;
	desc.Format				= format;
	desc.SampleDesc.Count	= 1;
	desc.SampleDesc.Quality = 0;
	desc.Layout				= D3D12_TEXTURE_LAYOUT_UNKNOWN;
	desc.Flags				= D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
	if (createUAV)
	{
		desc.Flags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
	}

	m_clearColor[0] = clearColor[0];
	m_clearColor[1] = clearColor[1];
	m_clearColor[2] = clearColor[2];
	m_clearColor[3] = clearColor[3];

	D3D12_CLEAR_VALUE clearValue;
	clearValue.Format	= format;
	clearValue.Color[0] = clearColor[0];
	clearValue.Color[1] = clearColor[1];
	clearValue.Color[2] = clearColor[2];
	clearValue.Color[3] = clearColor[3];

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

	m_rtvDesc.ViewDimension			= D3D12_RTV_DIMENSION_TEXTURE2D;
	m_rtvDesc.Format				= format;
	m_rtvDesc.Texture2D.MipSlice	= 0;
	m_rtvDesc.Texture2D.PlaneSlice	= 0;

	pDevice->CreateRenderTargetView(
		m_pTarget.Get(),
		&m_rtvDesc,
		m_handleRTV.m_handleCPU);

	if (pPoolSRV != nullptr)
	{
		m_srvDesc.ViewDimension					= D3D12_SRV_DIMENSION_TEXTURE2D;
		m_srvDesc.Format						= isSRGB ? ConvertToSRGB(format) : format;
		m_srvDesc.Shader4ComponentMapping		= D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
		m_srvDesc.Texture2D.MostDetailedMip		= 0;
		m_srvDesc.Texture2D.MipLevels			= 1;
		m_srvDesc.Texture2D.PlaneSlice			= 0;
		m_srvDesc.Texture2D.ResourceMinLODClamp = 0;

		pDevice->CreateShaderResourceView(m_pTarget.Get(), &m_srvDesc, m_handleSRV->m_handleCPU);
	}


	if (createUAV && m_handleUAV.has_value())
	{
		m_uavDesc.ViewDimension			= D3D12_UAV_DIMENSION_TEXTURE2D;
		m_uavDesc.Format				= format;
		m_uavDesc.Texture2D.MipSlice	= 0;
		m_uavDesc.Texture2D.PlaneSlice	= 0;

		pDevice->CreateUnorderedAccessView(
			m_pTarget.Get(),
			nullptr,
			&m_uavDesc,
			m_handleUAV->m_handleCPU);
	}
	return true;
}

bool ColorTarget::InitFromBackBuffer
(
	ID3D12Device* pDevice,
	DescriptorPool* pPoolRTV,
	bool			useSRGB,
	uint32_t		index,
	IDXGISwapChain* pSwapChain
)
{
	Term();

	if (pDevice == nullptr || pPoolRTV == nullptr || pSwapChain == nullptr)
	{
		return false;
	}

	m_resourceState = D3D12_RESOURCE_STATE_COMMON;

	m_pPoolRTV = pPoolRTV;
	m_pPoolRTV->AddRef();

	m_handleRTV = m_pPoolRTV->AllocHandle();
	if (!m_handleRTV.HasCPU())
	{
		Term();
		return false;
	}

	auto hr = pSwapChain->GetBuffer(index, IID_PPV_ARGS(m_pTarget.GetAddressOf()));
	if (FAILED(hr))
	{
		Term();

		return false;
	}

	DXGI_SWAP_CHAIN_DESC desc;
	pSwapChain->GetDesc(&desc);

	DXGI_FORMAT format = desc.BufferDesc.Format;

	if (useSRGB)
	{
		auto srgb = ConvertToSRGB(format);
		if (srgb != format)
		{
			format = srgb;
		}
	}

	m_rtvDesc.ViewDimension			= D3D12_RTV_DIMENSION_TEXTURE2D;
	m_rtvDesc.Format				= format;
	m_rtvDesc.Texture2D.MipSlice	= 0;
	m_rtvDesc.Texture2D.PlaneSlice	= 0;

	pDevice->CreateRenderTargetView(
		m_pTarget.Get(),
		&m_rtvDesc,
		m_handleRTV.m_handleCPU);

	return true;
}

void ColorTarget::Term()
{
	m_pTarget.Reset();

	m_handleSRV.reset();
	m_handleUAV.reset();
	m_handleRTV = DescriptorHandle();

	if (m_pPoolRTV != nullptr)
	{
		m_pPoolRTV->Release();
		m_pPoolRTV = nullptr;
	}

	if (m_pPoolSRV != nullptr)
	{
		m_pPoolSRV->Release();
		m_pPoolSRV = nullptr;
	}
}

const DescriptorHandle& ColorTarget::GetHandleRTV() const
{
	return m_handleRTV;
}

const DescriptorHandle& ColorTarget::GetHandleSRV() const
{
	assert(m_handleSRV.has_value());
	return m_handleSRV.value();
}

const DescriptorHandle& ColorTarget::GetHandleUAV() const
{
	assert(m_handleUAV.has_value());
	return m_handleUAV.value();
}

ID3D12Resource* ColorTarget::GetResource() const
{
	return m_pTarget.Get();
}

D3D12_RESOURCE_DESC ColorTarget::GetDesc() const
{
	if (m_pTarget == nullptr)
	{
		return D3D12_RESOURCE_DESC();
	}

	return m_pTarget->GetDesc();
}

D3D12_RENDER_TARGET_VIEW_DESC ColorTarget::GetRTVDesc() const
{
	return m_rtvDesc;
}

D3D12_SHADER_RESOURCE_VIEW_DESC ColorTarget::GetSRVDesc() const
{
	return m_srvDesc;
}

D3D12_UNORDERED_ACCESS_VIEW_DESC ColorTarget::GetUAVDesc() const
{
	return m_uavDesc;
}

void ColorTarget::ClearView(ID3D12GraphicsCommandList* pCmdList)
{
	pCmdList->ClearRenderTargetView(m_handleRTV.m_handleCPU, m_clearColor, 0, nullptr);
}

void ColorTarget::Transition(ID3D12GraphicsCommandList* pCmdList, D3D12_RESOURCE_STATES newState)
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
