#pragma once

class Mesh;
class Material;
struct ResBoneInfo;

namespace Render
{
	enum class ItemType
	{
		Mesh,
		UI,
		Fullscreen
	};

	enum class Mobility
	{
		Static,
		Dynamic
	};

	struct Item
	{
		ItemType Type	  = ItemType::Mesh;
		Mobility Mobility = Mobility::Static;

		DirectX::SimpleMath::Matrix WorldMat;

		const Mesh* Mesh		= nullptr;
		uint32_t	MaterialID	= 0;

		Engine::Util::Guid ObjectGUID;

		uint32_t MeshletCount		= 0;
		uint32_t StartMeshletIndex	= 0;

		uint32_t IndexCount = 0;
		uint32_t StartIndex = 0;
		int32_t  BaseVertex = 0;


		std::vector<DirectX::SimpleMath::Matrix>* pCurrentMatrices = nullptr;
		std::vector<ResBoneInfo>*				  pModelBones	   = nullptr;

		// スキニング後頂点バッファ
		std::shared_ptr<Buffer> pSkinnedVertexBuffer = nullptr;

		bool IsOutlineTarget = false;

		PipelineManager::PipelineKey		  PipelineKey;

		// ソート用
		uint64_t SortKey = 0;
	};
}