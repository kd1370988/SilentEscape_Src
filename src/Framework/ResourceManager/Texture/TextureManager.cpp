// ==========================
// Includes
// ==========================
#include "../../Utility/FileUtil.h"
#include "TextureManager.h"
#include "Texture.h"
#include "../../Graphics/Graphics.h"

TextureManager::TextureManager(Graphics* pGraphics)
	:m_pGraphics(pGraphics)
{
}

TextureManager::~TextureManager()
{
}

std::shared_ptr<Engine::GraphicResource::Texture> TextureManager::LoadTexture(const std::filesystem::path& filename, bool isSRGB)
{
	// 同じファイルのテクスチャがすでに存在するか確認
	const auto key = MakeTextureKey(filename, isSRGB);
	
	// キャッシュ
	auto it = m_textureCache.find(key);
	if (it != m_textureCache.end())
		return it->second;

	// ハンドル獲得
	auto handle = m_pGraphics->GetDescriptorPool(m_pGraphics->POOL_TYPE_RES)->AllocHandle();

	auto pTexture = std::make_shared<Engine::GraphicResource::Texture>();
	if (!pTexture->LoadFromFile(
		m_pGraphics->GetDevice(),
		std::move(handle),
		std::filesystem::path(Engine::Util::Normalize(filename.string())),
		isSRGB,
		*m_pGraphics))
	{
		Engine::Core::DebugUIManager::GetInstance().AddLog(
			std::format(
				"[WARNING] [Texture] Load failed: {}",
				filename.string()));

		assert(false && "テクスチャロード失敗");
		return nullptr;
	}

	// キャッシュに保存
	m_textureCache[key] = pTexture;
	RegisterTexture(pTexture.get());

	// テクスチャを返す
	return pTexture;
}

std::shared_ptr<Engine::GraphicResource::Texture> TextureManager::LoadTexture(const std::filesystem::path& filename, bool isSRGB, DirectX::ResourceUploadBatch& batch)
{
	// キャッシュキー
	const auto key = MakeTextureKey(filename, isSRGB);

	// キャッシュに存在する場合は再利用
	auto it = m_textureCache.find(key);
	if (it != m_textureCache.end())
	{
		return it->second;
	}

	// Descriptor確保
	auto handle = m_pGraphics->GetDescriptorPool(Graphics::POOL_TYPE_RES)->AllocHandle();

	// テクスチャ生成
	auto pTexture = std::make_shared<Engine::GraphicResource::Texture>();

	const auto normalizedPath = std::filesystem::path(Engine::Util::Normalize(filename.string()));

	if (!pTexture->LoadFromFile(
		m_pGraphics->GetDevice(),
		std::move(handle),
		normalizedPath,
		isSRGB,
		batch))
	{
		Engine::Core::DebugUIManager::GetInstance().AddLog(
			std::format(
				"[WARNING] [Texture] Batch load failed: {}",
				normalizedPath.string()));

		assert(false && "テクスチャロード失敗");
		return nullptr;
	}

	// キャッシュ登録
	m_textureCache.emplace(key, pTexture);

	// GPU側のテクスチャ管理へ登録
	RegisterTexture(pTexture.get());

	return pTexture;
}

void TextureManager::SetTexture(const std::filesystem::path& filename, std::shared_ptr<Engine::GraphicResource::Texture> tex, bool isSRGB)
{
	const auto key = MakeTextureKey(filename, isSRGB);

	auto [it,inserted] = m_textureCache.emplace(key,tex);
	if (!inserted)
	{
		return;
	}

	RegisterTexture(tex.get());
}

std::shared_ptr<Engine::GraphicResource::Texture> TextureManager::GetTexture(const std::filesystem::path& filename,bool isSRGB)
{
	const auto key = MakeTextureKey(filename, isSRGB);

	auto it = m_textureCache.find(key);
	if (it != m_textureCache.end())
	{
		return it->second;
	}

	return nullptr;
}

uint32_t TextureManager::RegisterTexture(Engine::GraphicResource::Texture* texture)
{
	auto it = m_indexMap.find(texture);
	if (it != m_indexMap.end())
	{
		return it->second;
	}

	uint32_t heapIndex = texture->GetDescriptorIndex();
	m_registeredTextures.push_back(texture);

	m_indexMap[texture] = heapIndex;
	texture->SetIndex(heapIndex);

	return heapIndex;
}

D3D12_GPU_DESCRIPTOR_HANDLE TextureManager::GetBaseHandleGPU() const
{
	if (!m_registeredTextures.empty())
	{
		return m_registeredTextures[0]->GetHandleGPU();
	}

	if (m_defaultWhite)
	{
		return m_defaultWhite->GetHandleGPU();
	}
	return D3D12_GPU_DESCRIPTOR_HANDLE{0};
}

void TextureManager::Term()
{

	m_textureCache.clear();
	m_registeredTextures.clear();
	m_indexMap.clear();

	m_defaultWhite  = nullptr;
	m_defaultNormal = nullptr;
	m_defaultGray   = nullptr;
	m_defaultBlack  = nullptr;

	m_pGraphics = nullptr;
}

void TextureManager::CreateDefaultTextures()
{
	// White
	{
		uint8_t pixel[4] = 
		{
			255,
			255,
			255,
			255
		};

		m_defaultWhite = std::make_shared<Engine::GraphicResource::Texture>();

		auto handle = m_pGraphics->GetDescriptorPool(Graphics::POOL_TYPE_RES)->AllocHandle();

		m_defaultWhite->CreateFromMemory(
			m_pGraphics->GetDevice(),
			std::move(handle),
			1,
			1,
			DXGI_FORMAT_R8G8B8A8_UNORM,
			pixel,
			*m_pGraphics);

		SetTexture("DefaultWhite", m_defaultWhite,true);
	}

	// Black
	{
		uint8_t pixel[4] =
		{
			0,
			0,
			0,
			255
		};

		m_defaultBlack = std::make_shared<Engine::GraphicResource::Texture>();

		auto handle = m_pGraphics->GetDescriptorPool(m_pGraphics->POOL_TYPE_RES)->AllocHandle();

		m_defaultBlack->CreateFromMemory(
			m_pGraphics->GetDevice(),
			std::move(handle),
			1,
			1,
			DXGI_FORMAT_R8G8B8A8_UNORM,
			pixel,
			*m_pGraphics);
		SetTexture("DefaultBlack", m_defaultBlack,true);
	}

	// Gray
	{
		uint8_t pixel[4] =
		{
			128,
			128,
			128,
			255
		};

		m_defaultGray = std::make_shared<Engine::GraphicResource::Texture>();

		auto handle = m_pGraphics->GetDescriptorPool(m_pGraphics->POOL_TYPE_RES)->AllocHandle();

		m_defaultGray->CreateFromMemory(
			m_pGraphics->GetDevice(),
			std::move(handle),
			1,
			1,
			DXGI_FORMAT_R8G8B8A8_UNORM,
			pixel,
			*m_pGraphics);
		SetTexture("DefaultGray", m_defaultGray,true);
	}

	// Normal
	{
		uint8_t pixel[4] =
		{
			128,
			128,
			255,
			255
		};

		m_defaultNormal = std::make_shared<Engine::GraphicResource::Texture>();

		auto handle = m_pGraphics->GetDescriptorPool(m_pGraphics->POOL_TYPE_RES)->AllocHandle();

		m_defaultNormal->CreateFromMemory(
			m_pGraphics->GetDevice(),
			std::move(handle),
			1,
			1,
			DXGI_FORMAT_R8G8B8A8_UNORM,
			pixel,
			*m_pGraphics);
		SetTexture("DefaultNormal", m_defaultNormal,false);
	}
}

std::filesystem::path TextureManager::MakeTextureKey(const std::filesystem::path& filename, bool isSRGB)
{
	const auto normalized = Engine::Util::Normalize(filename.string());
	return normalized + (isSRGB ?  "_srgb" : "_linear");
}
