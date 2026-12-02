#pragma once

// =====================================
// Includes
// =====================================

// =================================
// Forward Declarations
// =================================
class Graphics;

// =====================================
// TextureManager class
// =====================================
class TextureManager
{
public:
	TextureManager(Graphics* pGraphics);
	~TextureManager();

	// =================================
	// 
	// CPU側でのテクスチャ管理
	//
	// =================================
	std::shared_ptr<Engine::GraphicResource::Texture> LoadTexture(
		const std::filesystem::path&	filename,
		bool							isSRGB);

	std::shared_ptr<Engine::GraphicResource::Texture> LoadTexture(
		const std::filesystem::path& filename,
		bool isSRGB,
		DirectX::ResourceUploadBatch& batch);

	void SetTexture(const std::filesystem::path& filename, std::shared_ptr<Engine::GraphicResource::Texture> tex,bool isSRGB);

	std::shared_ptr<Engine::GraphicResource::Texture> GetTexture(const std::filesystem::path& filename,bool isSRGB);

	std::shared_ptr<Engine::GraphicResource::Texture> GetDefaultWhite()
	{
		if (m_defaultWhite == nullptr)
		{
			CreateDefaultTextures();
		}

		return m_defaultWhite;
	}

	std::shared_ptr<Engine::GraphicResource::Texture> GetDefaultGray()
	{
		if (m_defaultGray == nullptr)
		{
			CreateDefaultTextures();
		}

		return m_defaultGray;
	}

	std::shared_ptr<Engine::GraphicResource::Texture> GetDefaultBlack()
	{
		if (m_defaultBlack == nullptr)
		{
			CreateDefaultTextures();
		}
		return m_defaultBlack;
	}

	std::shared_ptr<Engine::GraphicResource::Texture> GetDefaultNormal()
	{
		if (m_defaultNormal == nullptr)
		{
			CreateDefaultTextures();
		}
		return m_defaultNormal;
	}


	// =================================
	//
	// GPU側でのテクスチャ管理
	//
	// =================================
	D3D12_GPU_DESCRIPTOR_HANDLE GetBaseHandleGPU() const;

	void Term();

	size_t GetTextureSize()
	{
		return m_textureCache.size();
	}

private:

	// GPU側にテクスチャを登録
	uint32_t RegisterTexture(Engine::GraphicResource::Texture* texture);

	void CreateDefaultTextures();

	static std::filesystem::path MakeTextureKey(const std::filesystem::path& filename, bool isSRGB);

	// CPU側でのテクスチャ管理用
	std::unordered_map<std::filesystem::path, std::shared_ptr<Engine::GraphicResource::Texture>> m_textureCache;

	std::shared_ptr<Engine::GraphicResource::Texture> m_defaultWhite;
	std::shared_ptr<Engine::GraphicResource::Texture> m_defaultGray;
	std::shared_ptr<Engine::GraphicResource::Texture> m_defaultBlack;
	std::shared_ptr<Engine::GraphicResource::Texture> m_defaultNormal;

	Graphics* m_pGraphics;

	// GPU側でのテクスチャ管理用
	std::vector<Engine::GraphicResource::Texture*>					m_registeredTextures;
	std::unordered_map<Engine::GraphicResource::Texture*, uint32_t> m_indexMap;
};