#pragma once

// ====================================
// Includes
// ====================================
#include <ResourceUploadBatch.h>
#include "../../Graphics/DescriptorPool/DescriptorPool.h"

// ====================================
// Forward Declarations.
// ====================================

// ====================================
// Texture class
// ====================================
namespace Engine::GraphicResource
{
	class Texture
	{
	public:

		Texture();
		~Texture();

		// 初期化処理
		bool LoadFromFile(
			ID3D12Device*					pDevice,
			DescriptorHandle				Handle,
			const std::filesystem::path&	filename,
			bool							isSRGB,
			Graphics&						graphics);

		bool LoadFromFile(
			ID3D12Device* pDevice,
			DescriptorHandle handle,
			const std::filesystem::path& filename,
			bool isSRGB,
			DirectX::ResourceUploadBatch& batch);

		// 初期化処理
		bool CreateFromDesc(
			ID3D12Device*				pDevice,
			DescriptorHandle			Handle,
			const D3D12_RESOURCE_DESC&	Desc,
			D3D12_RESOURCE_STATES		initState,
			bool						isCube,
			bool						isSRGB);

		// 初期化処理
		bool CreateFromMemory(
			ID3D12Device*		pDevice,
			DescriptorHandle	handle,
			uint32_t			width,
			uint32_t			height,
			DXGI_FORMAT			format,
			const void*			data,
			Graphics&			graphics);

		// GLBで使用
		bool CreateFromEncodedMemory(
			ID3D12Device* pDevice,
			DescriptorHandle handle,
			const void* data,
			size_t dataSize,
			bool isSRGB,
			Graphics& graphics);

		bool CreateFromEncodedMemory(
			ID3D12Device* pDevice,
			DescriptorHandle handle,
			const void* data,
			size_t dataSize,
			bool isSRGB,
			DirectX::ResourceUploadBatch& batch);

		// 更新
		bool UpdateFromMemory(
			uint32_t width,
			uint32_t height,
			const void* data,
			Graphics& graphics);


		// GPUディスクリプタハンドル取得
		D3D12_GPU_DESCRIPTOR_HANDLE GetHandleGPU() const;

		// リソースを取得
		ID3D12Resource* GetResource() const;

		void SetIndex(uint32_t index)
		{
			m_descriptorIndex = index;
		}

		uint32_t GetDescriptorIndex() const
		{
			return m_descriptorIndex;
		}

		void SubmitTexture(Renderer* pRenderer, float x, float y, float width, float height, const DirectX::SimpleMath::Color& color = { 1,1,1,1 });

	private:

		bool LoadFromFileInternal(
			ID3D12Device* pDevice,
			DescriptorHandle handle,
			const std::filesystem::path& filename,
			bool isSRGB,
			Graphics* pGraphics,
			DirectX::ResourceUploadBatch* pBatch);

		bool CreateFromEncodedMemoryInternal(
			ID3D12Device* pDevice,
			DescriptorHandle handle,
			const void* data,
			size_t dataSize,
			bool isSRGB,
			Graphics* pGraphics,
			DirectX::ResourceUploadBatch* pBatch);

		ComPtr<ID3D12Resource>	m_resource;
		DescriptorHandle		m_srvHandle;
		uint32_t				m_descriptorIndex = 0;
		bool					m_isSRGB = false;


	private:
		Texture		    (const Texture&) = delete;	// アクセス禁止
		void operator = (const Texture&) = delete;	// アクセス禁止
	};
}