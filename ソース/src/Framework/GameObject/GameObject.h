#pragma once
#include <Framework/Core/json.hpp>
// =================================
// Forward Declarations
// =================================
#include "../Renderer/Renderer.h"

#define GENERATE_CLASS_TYPE(ClassName) virtual std::string GetType() const override { return #ClassName; }

// =================================
// Forward Declarations
// =================================
namespace Engine::Collision
{
	class Collider;
	class CollisionManager;
}

struct HearingSound;

class BaseScene;
class ResourceCollector;

// ==========================
// GameObject
// ==========================
class GameObject
{
public:

	enum class RenderType
	{
		Opaque,
		Transparent,
		UI
	};

	enum class ObjectType
	{
		None,
		Player,
		Enemy,
		PatrolRoute,
		PickupItem,
		NavigationManager,
		NavigationNode,
		LightObject,
		Text,
		InteractionUI,
		ObjectTrackingCamera,
		SoundUI,
		ItemUI
	};

	virtual ~GameObject();

	virtual void CollectResources(ResourceCollector& collector) {}
	virtual void Init() {}
	virtual void InitAfterLoad() {}
	virtual void PreUpdate() {}
	virtual void Update() {}
	virtual void PostUpdate() {}
	virtual void Submit();
	virtual void Finalize() {}
	virtual void DrawImGui();

	virtual void OnCollision(Engine::Collision::Collider& self, Engine::Collision::Collider& other) {}

	virtual void OnTriggerEnter(Engine::Collision::Collider& selt, Engine::Collision::Collider& other) {}
	virtual void OnTriggerStay(Engine::Collision::Collider& selt, Engine::Collision::Collider& other) {}
	virtual void OnTriggerExit(Engine::Collision::Collider& selt, Engine::Collision::Collider& other) {}

	virtual void OnHearingSound(const HearingSound& sound) {}

	virtual std::string GetType()		const { return "GameObject"; }
	virtual ObjectType  GetObjectType() const { return ObjectType::None; }

	// 親子関係管理
	void AddChild(GameObject* child);
	void RemoveChild(GameObject* child);
	void SetParent(GameObject* parent);
	void SetParentKeepLocal(GameObject* parent);

	GameObject* GetParent() const
	{
		return m_pParent;
	}
	const std::vector<GameObject*>& GetChildren() const
	{
		return m_children;
	}

	bool IsActive() const
	{
		return m_isActive;
	}
	void SetActive(bool active)
	{
		m_isActive = active;

		// 子がいる場合は子にも適用
		for (const auto& child : m_children)
		{
			child->SetActive(active);
		}
	}

	void Destroy() 
	{
		m_isDead = true; 

		// 子がいる場合は子にも適用
		for (const auto& child : m_children)
		{
			child->Destroy();
		}
	}
	bool IsDead() const
	{
		return m_isDead;
	}

	DirectX::SimpleMath::Matrix GetWorldMatrix() const
	{
		return m_worldMatrix;
	}
	DirectX::SimpleMath::Matrix GetLoaclMatrix() const
	{
		return m_localMatrix;
	}

	Render::QueueType GetQueueType() const
	{
		return m_queueType;
	}

	void SetTransform(const DirectX::SimpleMath::Vector3& pos, const DirectX::SimpleMath::Quaternion& rotate, const DirectX::SimpleMath::Vector3 scale)
	{
		m_transform.Pos		= pos;
		m_transform.Rotate	= rotate;
		m_transform.Scale	= scale;
		UpdateMatrix();
	}

	void SetPos(const DirectX::SimpleMath::Vector3& pos)
	{
		m_transform.Pos = pos;
		UpdateMatrix();
	}
	DirectX::SimpleMath::Vector3 GetPos() const
	{
		return m_transform.Pos;
	}

	void SetRotate(const DirectX::SimpleMath::Quaternion& rotate)
	{
		m_transform.Rotate = rotate;
		UpdateMatrix();
	}
	DirectX::SimpleMath::Quaternion GetRotate() const
	{
		return m_transform.Rotate;
	}

	void SetScale(const DirectX::SimpleMath::Vector3& scale)
	{
		m_transform.Scale = scale;
		UpdateMatrix();
	}
	DirectX::SimpleMath::Vector3 GetScale() const
	{
		return m_transform.Scale;
	}

	void SetMobility(Render::Mobility mobility)
	{
		m_mobility = mobility;
	}
	Render::Mobility GetMobility() const
	{
		return m_mobility;
	}

	void SetOwnerScene(BaseScene* scene)
	{
		m_pOwnerScene = scene;
	}

	// JSON
	virtual void Deserialize(const nlohmann::json& jsonObj,Engine::Collision::CollisionManager& collisionManager);
	virtual void Serialize(nlohmann::json& outJson) const;

	// GUID取得
	const Engine::Util::Guid& GetGuid() const
	{
		return m_guid;
	}

	// 名前取得
	const void SetName(const std::string& name)
	{
		m_name = name;
	}
	const std::string& GetName() const
	{
		return m_name;
	}

protected:

	void UpdateMatrix();

	void AddCollider(std::unique_ptr<Engine::Collision::Collider>&& collider)
	{
		m_colliders.push_back(std::move(collider));
	}

	struct Transform
	{
		DirectX::SimpleMath::Vector3	Pos		= DirectX::SimpleMath::Vector3::Zero;
		DirectX::SimpleMath::Quaternion Rotate	= DirectX::SimpleMath::Quaternion::Identity;
		DirectX::SimpleMath::Vector3	Scale	= { 1,1,1 };
	};

	Transform m_transform;
	DirectX::SimpleMath::Matrix m_localMatrix = DirectX::XMMatrixIdentity();
	DirectX::SimpleMath::Matrix m_worldMatrix = DirectX::XMMatrixIdentity();
	bool m_isActive = true;
	bool m_isDead	= false;

	Render::Mobility  m_mobility  = Render::Mobility::Dynamic;
	Render::QueueType m_queueType = Render::QueueType::Opaque;
	
	// 固有GUID
	Engine::Util::Guid m_guid;

	// 名前
	std::string m_name = "GameObject";

	// 親子ポインタ
	GameObject*				 m_pParent = nullptr;
	std::vector<GameObject*> m_children;

	// 自身が所属するシーン
	BaseScene* m_pOwnerScene = nullptr;

	// オブジェクトが持つコライダー
	std::vector<std::unique_ptr<Engine::Collision::Collider>> m_colliders;

private:
	bool IsChildOf(const GameObject* object) const;

};