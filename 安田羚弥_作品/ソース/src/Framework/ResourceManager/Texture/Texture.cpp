// ==========================
// Includes
// ==========================
#include "Texture.h"
#include <DirectXTex.h>

namespace {

	DXGI_FORMAT ConvertToSRGB(DXGI_FORMAT format)
	{
		DXGI_FORMAT result = format;
		switch (format)
		{
		case DXGI_FORMAT_R8G8B8A8_UNORM:
		{ result = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB; }
		break;

		case DXGI_FORMAT_BC1_UNORM:
		{ result = DXGI_FORMAT_BC1_UNORM_SRGB; }
		break;

		case DXGI_FORMAT_BC2_UNORM:
		{ result = DXGI_FORMAT_BC2_UNORM_SRGB; }
		break;

		case DXGI_FORMAT_BC3_UNORM:
		{ result = DXGI_FORMAT_BC3_UNORM_SRGB; }
		break;

		case DXGI_FORMAT_B8G8R8A8_UNORM:
		{ result = DXGI_FORMAT_B8G8R8A8_UNORM_SRGB; }
		break;

		case DXGI_FORMAT_B8G8R8X8_UNORM:
		{ result = DXGI_FORMAT_B8G8R8X8_UNORM_SRGB; }
		break;

		case DXGI_FORMAT_BC7_UNORM:
		{ result = DXGI_FORMAT_BC7_UNORM_SRGB; }
		break;

		default:
			break;
		}

		return result;
	}

	using Clock = std::chrono::high_resolution_clock;

	auto LogTime(const std::string name, Clock::time_point start)
	{
		auto end = Clock::now();
	
		Engine::Core::DebugUIManager::GetInstance().AddLog("[INFO] (" + name + "):" + std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count()) + "ms");
	};
}

Engine::GraphicResource::Texture::Texture()
{
}

Engine::GraphicResource::Texture::~Texture()
{
}

bool Engine::GraphicResource::Texture::LoadFromFile
(
	ID3D12Device* pDevice,
	DescriptorHandle handle,
	const std::filesystem::path& filename,
	bool isSRGB,
	Graphics& graphics
)
{
	return LoadFromFileInternal(pDevice, std::move(handle), filename, isSRGB, &graphics, nullptr);
}

bool Engine::GraphicResource::Texture::LoadFromFile(ID3D12Device* pDevice, DescriptorHandle handle, const std::filesystem::path& filename, bool isSRGB, DirectX::ResourceUploadBatch& batch)
{
	return LoadFromFileInternal(pDevice,std::move(handle),filename,isSRGB,nullptr,&batch);
}


bool Engine::GraphicResource::Texture::CreateFromDesc
(
	ID3D12Device* pDevice,
	DescriptorHandle Handle,
	const D3D12_RESOURCE_DESC& Desc,
	D3D12_RESOURCE_STATES initState,
	bool isCube,
	bool isSRGB
)
{
	m_srvHandle		  = std::move(Handle);
	m_descriptorIndex = m_srvHandle.GetIndex();

	// ヒープ設定
	D3D12_HEAP_PROPERTIES heapProps = {};
	heapProps.Type = D3D12_HEAP_TYPE_DEFAULT;

	// リソース生成
	ComPtr<ID3D12Resource> resource;

	auto t = Clock::now();

	HRESULT hr = pDevice->CreateCommittedResource(
		&heapProps,
		D3D12_HEAP_FLAG_NONE,
		&Desc,
		initState,
		nullptr,
		IID_PPV_ARGS(&resource));
	if (FAILED(hr))
	{
		return false;
	}
	
	DXGI_FORMAT format = Desc.Format;

	if (isSRGB)
	{
		format = ConvertToSRGB(format);
	}

	// SRV作成
	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
	srvDesc.Format					= format;
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;

	if (isCube)
	{
		srvDesc.ViewDimension		  = D3D12_SRV_DIMENSION_TEXTURECUBE;
		srvDesc.TextureCube.MipLevels = Desc.MipLevels;
	}
	else
	{
		srvDesc.ViewDimension		= D3D12_SRV_DIMENSION_TEXTURE2D;
		srvDesc.Texture2D.MipLevels = Desc.MipLevels;
	}

	pDevice->CreateShaderResourceView(
		resource.Get(),
		&srvDesc,
		m_srvHandle.m_handleCPU);


	LogTime("CreateFromDesc", t);

	// 保存
	m_resource = resource;
	m_isSRGB   = isSRGB;

	// 正常終了
	return true;
}

bool Engine::GraphicResource::Texture::CreateFromMemory
(
	ID3D12Device* pDevice,
	DescriptorHandle handle,
	uint32_t width,
	uint32_t height,
	DXGI_FORMAT	format,
	const void* data,
	Graphics& graphics
)
{
	D3D12_RESOURCE_DESC desc{};

	desc.Dimension			= D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	desc.Alignment			= 0;
	desc.Width				= width;
	desc.Height				= height;
	desc.DepthOrArraySize	= 1;
	desc.MipLevels			= 1;
	desc.Format				= format;
	desc.SampleDesc.Count	= 1;
	desc.SampleDesc.Quality = 0;
	desc.Layout				= D3D12_TEXTURE_LAYOUT_UNKNOWN;
	desc.Flags				= D3D12_RESOURCE_FLAG_NONE;

	auto t = Clock::now();

	if (!CreateFromDesc(
		pDevice,
		std::move(handle),
		desc,
		D3D12_RESOURCE_STATE_COPY_DEST,
		false,
		false))
	{
		return false;
	}

	D3D12_SUBRESOURCE_DATA subresource{};
	subresource.pData		= data;
	subresource.RowPitch	= width * 4;
	subresource.SlicePitch	= subresource.RowPitch * height;

	graphics.UploadResource([&](auto& batch)
		{
			batch.Upload(
				m_resource.Get(),
				0,
				&subresource,
				1);

			batch.Transition(
				m_resource.Get(),
				D3D12_RESOURCE_STATE_COPY_DEST,
				D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
		});

	LogTime("CreateFromMemory", t);

	return true;
}

bool Engine::GraphicResource::Texture::CreateFromEncodedMemory
(
	ID3D12Device* pDevice,
	DescriptorHandle handle,
	const void* data,
	size_t dataSize,
	bool isSRGB,
	Graphics& graphics
)
{
	return CreateFromEncodedMemoryInternal(pDevice, std::move(handle), data, dataSize, isSRGB, &graphics, nullptr);
}

bool Engine::GraphicResource::Texture::CreateFromEncodedMemory
(
	ID3D12Device* pDevice,
	DescriptorHandle handle,
	const void* data,
	size_t dataSize,
	bool isSRGB,
	DirectX::ResourceUploadBatch& batch
)
{
	return CreateFromEncodedMemoryInternal(pDevice,std::move(handle),data,dataSize,isSRGB,nullptr,&batch);
}

bool Engine::GraphicResource::Texture::UpdateFromMemory(uint32_t width, uint32_t height, const void* data, Graphics& graphics)
{
	if(!m_resource) return false;

	D3D12_RESOURCE_DESC desc = m_resource->GetDesc();

	if (desc.Width != width || desc.Height != height) return false;

	D3D12_SUBRESOURCE_DATA subresource{};
	subresource.pData = data;
	subresource.RowPitch = width * 4;
	subresource.SlicePitch = subresource.RowPitch * height;

	graphics.UploadResource([&](auto& batch)
		{
			batch.Transition(
				m_resource.Get(),
				D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,
				D3D12_RESOURCE_STATE_COPY_DEST);

			batch.Upload(
				m_resource.Get(),
				0,
				&subresource,
				1);

			batch.Transition(
				m_resource.Get(),
				D3D12_RESOURCE_STATE_COPY_DEST,
				D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
		});

	return true;
}

D3D12_GPU_DESCRIPTOR_HANDLE Engine::GraphicResource::Texture::GetHandleGPU() const
{
	return m_srvHandle.m_handleGPU;
}

ID3D12Resource* Engine::GraphicResource::Texture::GetResource() const
{
	return m_resource.Get();
}

void Engine::GraphicResource::Texture::SubmitTexture(Renderer* pRenderer, float x, float y, float width, float height, const DirectX::SimpleMath::Color& color)
{
	auto texWidth  = m_resource->GetDesc().Width * width;
	auto texHeight = m_resource->GetDesc().Height * height;
	pRenderer->AddTexture(x, y, texWidth, texHeight, color, m_descriptorIndex);
}

bool Engine::GraphicResource::Texture::LoadFromFileInternal(ID3D12Device* pDevice, DescriptorHandle handle, const std::filesystem::path& filename, bool isSRGB, Graphics* pGraphics, DirectX::ResourceUploadBatch* pBatch)
{
	if ((pBatch == nullptr) == (pGraphics == nullptr)) return false;

	m_srvHandle			= std::move(handle);
	m_descriptorIndex	= m_srvHandle.GetIndex();

	std::wstring wpath = filename.wstring();

	DirectX::TexMetadata  metadata = {};
	DirectX::ScratchImage image = {};

	HRESULT hr;

	if (filename.extension() == ".dds")
	{
		hr = DirectX::LoadFromDDSFile(
			wpath.c_str(),
			DirectX::DDS_FLAGS_NONE,
			&metadata,
			image);
	}
	else
	{
		hr = DirectX::LoadFromWICFile(
			wpath.c_str(),
			DirectX::WIC_FLAGS_NONE,
			&metadata,
			image);

		if (SUCCEEDED(hr))
		{
			if (isSRGB)
			{
				metadata.format = ConvertToSRGB(metadata.format);
			}

			DirectX::ScratchImage mipImage;
			hr = DirectX::GenerateMipMaps(
				image.GetImages(),
				image.GetImageCount(),
				metadata,
				DirectX::TEX_FILTER_DEFAULT,
				0,
				mipImage);

			if (FAILED(hr))
			{
				assert(false && "ミップマップ生成失敗");
				return false;
			}
			image	 = std::move(mipImage);
			metadata = image.GetMetadata();
		}
	}

	if (FAILED(hr))
	{
		assert(false && "テクスチャ読み込み失敗");
		return false;
	}

	// GPUリソース作成
	ComPtr<ID3D12Resource> texture;

	hr = DirectX::CreateTexture(
		pDevice,
		metadata,
		&texture);

	if (FAILED(hr))
	{
		return false;
	}

	// サブリソース
	std::vector<D3D12_SUBRESOURCE_DATA> subresources;

	hr = DirectX::PrepareUpload(
		pDevice,
		image.GetImages(),
		image.GetImageCount(),
		metadata,
		subresources);

	if (FAILED(hr))
	{
		assert(false && "サブリソース失敗");
		return false;
	}

	if (pBatch)
	{
		pBatch->Upload(texture.Get(), 0, subresources.data(), static_cast<UINT>(subresources.size()));
		pBatch->Transition(texture.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
	}
	else if (pGraphics)
	{
	
		pGraphics->UploadResource([&](auto& batch)
			{
				// UploadBatchで転送
				batch.Upload(
					texture.Get(),
					0,
					subresources.data(),
					(UINT)subresources.size());

				// 状態遷移
				batch.Transition(
					texture.Get(),
					D3D12_RESOURCE_STATE_COPY_DEST,
					D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
			});
	}
	else
	{
		return false;
	}

	DXGI_FORMAT srvFormat = isSRGB ? ConvertToSRGB(metadata.format) : metadata.format;

	// SRV作成
	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
	srvDesc.Format = srvFormat;
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;

	if (metadata.IsCubemap())
	{
		srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBE;
		srvDesc.TextureCube.MipLevels = (UINT)metadata.mipLevels;
	}
	else
	{
		srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
		srvDesc.Texture2D.MipLevels = (UINT)metadata.mipLevels;
	}

	pDevice->CreateShaderResourceView(
		texture.Get(),
		&srvDesc,
		m_srvHandle.m_handleCPU);

	// 保存
	m_resource = texture;
	m_isSRGB = isSRGB;

	// 正常終了
	return true;
}

bool Engine::GraphicResource::Texture::CreateFromEncodedMemoryInternal(ID3D12Device* pDevice, DescriptorHandle handle, const void* data, size_t dataSize, bool isSRGB, Graphics* pGraphics, DirectX::ResourceUploadBatch* pBatch)
{
	if ((pBatch == nullptr) == (pGraphics == nullptr)) return false;

	DirectX::TexMetadata  metadata	= {};
	DirectX::ScratchImage image		= {};

	auto start = Clock::now();

	auto t = Clock::now();

	auto hr = DirectX::LoadFromWICMemory(
		reinterpret_cast<const std::byte*>(data),
		dataSize,
		DirectX::WIC_FLAGS_NONE,
		&metadata,
		image);
	if (FAILED(hr))
	{
		assert(false && "メモリ読み込み失敗");
		return false;
	}

	LogTime("    ->WIC Time", t);

	t = Clock::now();

	DirectX::ScratchImage mipImage;
	// 画像データからミップマップを自動生成する（0を指定すると全レベル生成）
	hr = DirectX::GenerateMipMaps(
		image.GetImages(),
		image.GetImageCount(),
		metadata,
		DirectX::TEX_FILTER_DEFAULT,
		0,
		mipImage);

	// ミップマップ生成に成功したら、古い画像データをミップマップ付きのものに差し替える
	if (FAILED(hr))
	{
		assert(false && "ミップマップ生成失敗");
		return false;
	}
	// ========================================================
	image	 = std::move(mipImage);
	metadata = image.GetMetadata(); // mipLevelsなどが更新された最新のメタデータを取得

	LogTime("    ->MipMaps Time", t);

	m_srvHandle = std::move(handle);
	m_descriptorIndex = m_srvHandle.GetIndex();

	t = Clock::now();

	ComPtr<ID3D12Resource> texture;
	hr = DirectX::CreateTexture(pDevice, metadata, &texture);
	if (FAILED(hr))
	{
		return false;
	}

	std::vector<D3D12_SUBRESOURCE_DATA> subresources;
	hr = DirectX::PrepareUpload(pDevice, image.GetImages(), image.GetImageCount(), metadata, subresources);
	if (FAILED(hr))
	{
		return false;
	}

	if (pBatch)
	{
		pBatch->Upload(texture.Get(), 0, subresources.data(), static_cast<UINT>(subresources.size()));
		pBatch->Transition(texture.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
	}
	else if(pGraphics)
	{
		pGraphics->UploadResource([&](auto& batch)
			{
				batch.Upload(texture.Get(), 0, subresources.data(), (UINT)subresources.size());
				batch.Transition(texture.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
			});
	}


	DXGI_FORMAT srvFormat = isSRGB ? ConvertToSRGB(metadata.format) : metadata.format;

	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
	srvDesc.Format					= srvFormat;
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srvDesc.ViewDimension			= D3D12_SRV_DIMENSION_TEXTURE2D;
	srvDesc.Texture2D.MipLevels		= (UINT)metadata.mipLevels;

	pDevice->CreateShaderResourceView(texture.Get(), &srvDesc, m_srvHandle.m_handleCPU);

	m_resource	= texture;
	m_isSRGB	= isSRGB;

	return true;
}
