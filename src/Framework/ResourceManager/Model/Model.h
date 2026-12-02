#pragma once
// =====================
// Includes
// =====================
#include "Mesh/ResMesh.h"
#include "Mesh/Mesh.h"

// =================================
// Forward Declarations
// =================================
class Material;
class MaterialManager;

// =====================
// Model Class
// =====================
class Model
{
public:

	struct SubMesh
	{
		Mesh*    Mesh = nullptr;
		uint32_t MaterialID = 0;
		uint32_t NodeIndex = 0;

		uint32_t PrimitiveIndex = 0;
	};

	Model();
	~Model();

	// セット
	void SetMeshes(std::vector<std::unique_ptr<Mesh>>&& meshes)
	{
		m_meshes = std::move(meshes);
	}

	void SetCollisionVertices(std::vector<DirectX::SimpleMath::Vector3>&& vertices)
	{
		m_collisionVertices = std::move(vertices);
	}

	void SetNodes(std::vector<ResNode>&& nodes)
	{
		m_nodes = std::move(nodes);
	}

	void SetSkins(std::vector<ResSkin>&& skins)
	{
		m_skins = std::move(skins);
	}

	void SetAnimations(std::vector<ResAnimationData>&& animations)
	{
		m_animations = std::move(animations);
	}

	// 取得
	const std::vector<SubMesh>& GetSubMeshes() const
	{
		return m_subMeshes;
	}

	const std::vector<ResNode>& GetNodes() const
	{
		return m_nodes;
	}

	Mesh* GetMesh(size_t index)
	{
		return m_meshes[index].get();
	}

	const std::vector<DirectX::SimpleMath::Vector3>& GetCollisionVertices() const
	{
		return m_collisionVertices;
	}

	const std::vector<ResAnimationData>& GetAnimations() const
	{
		return m_animations;
	}

	const std::vector<std::shared_ptr<Material>>& GetMaterials() const
	{
		return m_materials;
	}

	// 追加
	void AddModelData(const SubMesh& pSubMesh)
	{
		m_subMeshes.push_back(pSubMesh);
	}

	void AddMaterial(const std::shared_ptr<Material>& material)
	{
		m_materials.push_back(material);
	}

	void DrawImGui(MaterialManager& manager, const std::string& modelName);

	// オブジェクトを登録するヘルパー関数
	void SubmitModel(
		const DirectX::XMMATRIX& worldMat,
		Render::QueueType baseQueue,
		Render::Mobility mobility,
		Renderer* pRenderer,
		const Engine::Util::Guid& objectGUID,
		std::vector<DirectX::SimpleMath::Matrix>* pAnimatedNodeMatrices = nullptr);

	const DirectX::BoundingBox& GetLocalAABB() const { return m_localAABB; }
	void SetLocalAABB(const DirectX::BoundingBox& aabb) { m_localAABB = aabb; }

private:

	// 所有
	std::vector<std::unique_ptr<Mesh>> m_meshes;

	// 当たり判定用頂点データ
	std::vector<DirectX::SimpleMath::Vector3> m_collisionVertices;

	// 描画管理
	std::vector<SubMesh> m_subMeshes;
	std::vector<ResNode> m_nodes;
	std::vector<ResSkin> m_skins;

	// カリング用データ
	DirectX::BoundingBox m_localAABB;

	// このモデルが使用するマテリアルのリスト
	std::vector<std::shared_ptr<Material>> m_materials;

	// アニメーション管理
	std::vector<ResAnimationData> m_animations;

	// デバッグ用変数
	int	  m_lastSaveCount = 0;
	float m_saveMsgTimer  = 0.0f;
};