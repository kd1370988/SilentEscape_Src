#include "GameObject.h"

GameObject::~GameObject()
{
	for (auto& collider : m_colliders)
	{
		App::GetInstance().GetSceneManager().GetCollisionManager().Remove(collider.get());
	}

	if (m_pParent)
	{
		m_pParent->RemoveChild(this);
	}

	// 子も解除
	for (auto* child : m_children)
	{
		if (child)
		{
			child->m_pParent = nullptr;
		}
	}

	m_colliders.clear();
	m_children.clear();
}

void GameObject::Submit()
{
	// コライダー描画
	for (auto& collider : m_colliders)
	{
		if (collider->IsDebugDraw())
		{
			collider->DebugDraw();
		}
	}
}

void GameObject::DrawImGui()
{
	ImGui::Text("GUID : %s", m_guid.ToString().c_str());

	char nameBuffer[256];
	strcpy_s(nameBuffer, m_name.c_str());
	if (ImGui::InputText("Name", nameBuffer, sizeof(nameBuffer)))
	{
		m_name = nameBuffer;
	}
	ImGui::Separator();

	bool isChanged = false;

	const char* mobilityNames[] = { "Static","Dynamic" };
	int currentMobility = static_cast<int>(m_mobility);
	if (ImGui::Combo("Mobility", &currentMobility, mobilityNames, IM_ARRAYSIZE(mobilityNames)))
	{
		m_mobility = static_cast<Render::Mobility>(currentMobility);
		isChanged  = true;
	}

	const char* queueTypeNames[] = { "Opaque","Unlit","Transparent","StaticShadow","DynamicCSM","DynamicRaytracing","AudioRaytracing","Lighting","UI"};
	int currentQueueType = static_cast<int>(m_queueType);
	if (ImGui::Combo("QueueType", &currentQueueType, queueTypeNames, IM_ARRAYSIZE(queueTypeNames)))
	{
		m_queueType = static_cast<Render::QueueType>(currentQueueType);
		isChanged	= true;
	}

	if (ImGui::DragFloat3("Position", &m_transform.Pos.x, 0.1f))	{ isChanged = true; }

	DirectX::SimpleMath::Vector3 eulerAngles = m_transform.Rotate.ToEuler();
	eulerAngles.x = DirectX::XMConvertToDegrees(eulerAngles.x);
	eulerAngles.y = DirectX::XMConvertToDegrees(eulerAngles.y);
	eulerAngles.z = DirectX::XMConvertToDegrees(eulerAngles.z);

	if (ImGui::DragFloat3("Rotation", &eulerAngles.x, 0.5f)) 
	{
		eulerAngles.x = DirectX::XMConvertToRadians(eulerAngles.x);
		eulerAngles.y = DirectX::XMConvertToRadians(eulerAngles.y);
		eulerAngles.z = DirectX::XMConvertToRadians(eulerAngles.z);

		m_transform.Rotate = DirectX::SimpleMath::Quaternion::CreateFromYawPitchRoll(eulerAngles.y, eulerAngles.x, eulerAngles.z);
		isChanged = true; 
	}
	if (ImGui::DragFloat3("Scale",	  &m_transform.Scale.x, 0.1f))	{ isChanged = true; }

	if (isChanged)
	{
		UpdateMatrix();

		// 静的オブジェクトが動いた時イベントを呼ぶ
		if(m_mobility == Render::Mobility::Static)
		{
			App::GetInstance().GetSceneManager().GetCurrentScene()->GetEventManager().Publish(Engine::Core::Event::EventType::StaticMeshUpdated);
		}
	}

	ImGui::Checkbox("Is Active", &m_isActive);

	ImGui::Separator();
	ImGui::Text("====== Colliders ======");

	for (size_t i = 0; i < m_colliders.size(); ++i)
	{
		auto& collider = m_colliders[i];

		// コライダーごとに折りたたみヘッダー(TreeNode)を作成
		std::string treeLabel = "Collider [" + std::to_string(i) + "] ";
		switch (collider->GetType()) {
		case Engine::Collision::ColliderType::AABB:   treeLabel += "AABB"; break;
		case Engine::Collision::ColliderType::OBB:    treeLabel += "OBB"; break;
		case Engine::Collision::ColliderType::Sphere: treeLabel += "Sphere"; break;
		case Engine::Collision::ColliderType::Capsule:treeLabel += "Capsule"; break;
		case Engine::Collision::ColliderType::Mesh:   treeLabel += "Mesh"; break;
		}

		if (ImGui::TreeNode(treeLabel.c_str()))
		{
			collider->DrawImGui();

			// 削除ボタン
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.6f, 0.1f, 0.1f, 1.0f));
			if (ImGui::Button("Remove Collider"))
			{
				// コライダーを登録解除
				App::GetInstance().GetSceneManager().GetCollisionManager().Remove(collider.get());
				m_colliders.erase(m_colliders.begin() + i);
				--i;
				ImGui::PopStyleColor();
				ImGui::TreePop();
				continue;
			}
			ImGui::PopStyleColor();

			ImGui::TreePop();
		}
	}

	ImGui::Separator();

	static int  selectedType	= 0;
	const char* colliderNames[] = { "AABB", "OBB", "Sphere", "Capsule","Mesh"};
	ImGui::Combo("Type", &selectedType, colliderNames, IM_ARRAYSIZE(colliderNames));

	if (ImGui::Button("Add New Collider"))
	{
		using namespace Engine::Collision;
		// 初期値（真ん中にサイズ1のコライダー）で生成して追加
		if (selectedType == 0) {
			auto newCollider = std::make_unique<AABBCollider>(*this, CollisionState::Static, Layer::Ground, DirectX::SimpleMath::Vector3::Zero, DirectX::SimpleMath::Vector3::One);
			App::GetInstance().GetSceneManager().GetCollisionManager().Add(newCollider.get());
			AddCollider(std::move(newCollider));
		}
		else if (selectedType == 1) {
			auto newCollider = std::make_unique<OBBCollider>(*this, CollisionState::Static, Layer::Ground, DirectX::SimpleMath::Vector3::Zero, DirectX::SimpleMath::Vector3::One);
			App::GetInstance().GetSceneManager().GetCollisionManager().Add(newCollider.get());
			AddCollider(std::move(newCollider));
		}
		else if (selectedType == 2) {
			auto newCollider = std::make_unique<SphereCollider>(*this, CollisionState::Static, Layer::Ground, 1.0f);
			App::GetInstance().GetSceneManager().GetCollisionManager().Add(newCollider.get());
			AddCollider(std::move(newCollider));
		}
		else if (selectedType == 3) {
			auto newCollider = std::make_unique<CapsuleCollider>(*this, CollisionState::Static, Layer::Ground, 0.5f, 2.0f);
			App::GetInstance().GetSceneManager().GetCollisionManager().Add(newCollider.get());
			AddCollider(std::move(newCollider));
		}
		else if (selectedType == 4) {
			std::vector<DirectX::SimpleMath::Vector3> dummyVertices = {
			{ 0.0f,  1.0f, 0.0f },
			{ 1.0f, -1.0f, 0.0f },
			{-1.0f, -1.0f, 0.0f }
			};
			auto newCollider = std::make_unique<MeshCollider>(*this, CollisionState::Static, Layer::Ground, dummyVertices);
			App::GetInstance().GetSceneManager().GetCollisionManager().Add(newCollider.get());
			AddCollider(std::move(newCollider));
		}
	}

	ImGui::Spacing();
	ImGui::Separator();
	ImGui::Spacing();
}

void GameObject::AddChild(GameObject* child)
{
	if (child == nullptr || child == this)return;

	child->SetParent(this);
}

void GameObject::RemoveChild(GameObject* child)
{
	if (child == nullptr) return;

	auto it = std::find(m_children.begin(), m_children.end(), child);
	if (it != m_children.end())
	{
		// 親関係を消す
		(*it)->m_pParent = nullptr;
		m_children.erase(it);

		// 行列再計算
		child->UpdateMatrix();
	}
}

void GameObject::SetParent(GameObject* parent)
{
	// 自分自身を親にしない
	if (parent == this) return;

	// 自分の子を親にしない
	if (parent && parent->IsChildOf(this)) return;

	// 現在のワールド行列を保存
	UpdateMatrix();
	DirectX::SimpleMath::Matrix worldMatrix = GetWorldMatrix();

	if (m_pParent)
	{
		// 自身の親から自身を削除
		m_pParent->RemoveChild(this);
	}

	// 親なし
	if (parent == nullptr)
	{
		m_pParent	  = nullptr;
		m_localMatrix = worldMatrix;
		m_localMatrix.Decompose(m_transform.Scale, m_transform.Rotate, m_transform.Pos);

		UpdateMatrix();
		return;
	}

	// 新しい親
	m_pParent = parent;
	parent->m_children.push_back(this);

	// ワールド ー＞ ローカル
	m_localMatrix = worldMatrix * parent->GetWorldMatrix().Invert();

	m_localMatrix.Decompose(m_transform.Scale, m_transform.Rotate, m_transform.Pos);

	UpdateMatrix();
}

void GameObject::SetParentKeepLocal(GameObject* parent)
{
	// 自分自身を親にしない
	if (parent == this) return;

	// 自分の子を親にしない
	if (parent && parent->IsChildOf(this)) return;

	// 同じ親なら何もしない
	if (m_pParent == parent) return;

	if (m_pParent)
	{
		auto it = std::find(m_pParent->m_children.begin(), m_pParent->m_children.end(), this);

		if (it != m_pParent->m_children.end())
		{
			m_pParent->m_children.erase(it);
		}
	}

	// 新しい親を設定
	m_pParent = parent;

	if (m_pParent)
	{
		m_pParent->m_children.push_back(this);
	}

	UpdateMatrix();
}

void GameObject::Deserialize(const nlohmann::json& jsonObj, Engine::Collision::CollisionManager& collisionManager)
{
	if (jsonObj.contains("Name"))		m_name		 = jsonObj["Name"];
	if (jsonObj.contains("IsActive"))	m_isActive	 = jsonObj["IsActive"];
	if (jsonObj.contains("QueueType"))  m_queueType  = static_cast<Render::QueueType>(jsonObj["QueueType"]);
	if (jsonObj.contains("GUID"))
	{
		std::string strGuid = jsonObj["GUID"].get<std::string>();
		m_guid.FromString(strGuid);
	}

	if (jsonObj.contains("Mobility")) m_mobility = jsonObj["Mobility"];

	if (jsonObj.contains("Transform"))
	{
		const auto& tf = jsonObj["Transform"];
		if (tf.contains("Pos"))	  m_transform.Pos    = { tf["Pos"][0],   tf["Pos"][1],    tf["Pos"][2] };
		if (tf.contains("Rotate"))m_transform.Rotate = { tf["Rotate"][0],tf["Rotate"][1], tf["Rotate"][2],tf["Rotate"][3]};	
		if (tf.contains("Scale")) m_transform.Scale  = { tf["Scale"][0], tf["Scale"][1],  tf["Scale"][2] };
	}

	// コライダーの読み込み
	if (jsonObj.contains("Colliders") && jsonObj["Colliders"].is_array())
	{
		for (auto& oldCollider : m_colliders)
		{
			collisionManager.Remove(oldCollider.get());
		}
		m_colliders.clear();

		using namespace Engine::Collision;

		for (const auto& colJson : jsonObj["Colliders"])
		{
			if (!colJson.contains("Type")) continue;

			ColliderType type = static_cast<ColliderType>(colJson["Type"]);

			std::unique_ptr<Collider> newCollider = nullptr;

			switch (type)
			{
			case ColliderType::AABB:
				newCollider = std::make_unique<AABBCollider>(*this, CollisionState::Static, Layer::Ground, DirectX::SimpleMath::Vector3::Zero, DirectX::SimpleMath::Vector3::One);
				break;
			case ColliderType::OBB:
				newCollider = std::make_unique<OBBCollider>(*this, CollisionState::Static, Layer::None, DirectX::SimpleMath::Vector3::Zero, DirectX::SimpleMath::Vector3::One);
				break;
			case ColliderType::Sphere:
				newCollider = std::make_unique<SphereCollider>(*this, CollisionState::Static, Layer::None, 1.0f);
				break;
			case ColliderType::Capsule:
				newCollider = std::make_unique<CapsuleCollider>(*this, CollisionState::Static, Layer::None, 0.5f, 2.0f);
				break;
			case ColliderType::Mesh:
				{
					// Mesh用の仮のダミー三角形
					std::vector<DirectX::SimpleMath::Vector3> dummy = { {0,1,0}, {1,-1,0}, {-1,-1,0} };
					newCollider = std::make_unique<MeshCollider>(*this, CollisionState::Static, Layer::None, dummy);
				}
				break;
			default:
				break;
			}

			if (newCollider)
			{
				newCollider->Deserialize(colJson);

				collisionManager.Add(newCollider.get());
				AddCollider(std::move(newCollider));
			}
		}
	}

	UpdateMatrix();
}

void GameObject::Serialize(nlohmann::json& outJson) const
{
	outJson["Type"]			= GetType();

	outJson["Name"]			= m_name;
	outJson["IsActive"]		= m_isActive;
	outJson["QueueType"]	= static_cast<int>(m_queueType);
	outJson["GUID"]			= m_guid.ToString();

	outJson["Mobility"]		= m_mobility;

	outJson["Transform"]["Pos"]		= { m_transform.Pos.x,   m_transform.Pos.y,    m_transform.Pos.z };
	outJson["Transform"]["Rotate"]	= { m_transform.Rotate.x,m_transform.Rotate.y, m_transform.Rotate.z ,m_transform.Rotate.w};
	outJson["Transform"]["Scale"]	= { m_transform.Scale.x, m_transform.Scale.y,  m_transform.Scale.z };

	// コライダーの保存
	nlohmann::json collidersJson = nlohmann::json::array();
	for (const auto& collider : m_colliders)
	{
		nlohmann::json colJson;
		collider->Serialize(colJson);
		collidersJson.push_back(colJson);
	}
	outJson["Colliders"] = collidersJson;

	// 子の保存
	nlohmann::json childrenJson = nlohmann::json::array();
	for (const auto* child : m_children)
	{
		nlohmann::json childJson;
		child->Serialize(childJson);
		childrenJson.push_back(childJson);
	}
	outJson["Children"] = childrenJson;
}

void GameObject::UpdateMatrix()
{
	DirectX::SimpleMath::Matrix translation = DirectX::SimpleMath::Matrix::CreateTranslation(m_transform.Pos);
	DirectX::SimpleMath::Matrix rotation	= DirectX::SimpleMath::Matrix::CreateFromQuaternion(m_transform.Rotate);
	DirectX::SimpleMath::Matrix scale		= DirectX::SimpleMath::Matrix::CreateScale(m_transform.Scale);

	// SRTの順で掛け算して更新
	m_localMatrix = scale * rotation * translation;

	// 親がいるかの確認
	if(m_pParent != nullptr)
	{
		// いた場合ローカルに親の行列を掛ける
		m_worldMatrix = m_localMatrix * m_pParent->GetWorldMatrix();
	}
	else
	{
		// いない場合ローカルをそのままワールドにする
		m_worldMatrix = m_localMatrix;
	}

	// 子がいる場合、自身の子を全ての行列を更新する
	for (auto* child : m_children)
	{
		child->UpdateMatrix();
	}
}

bool GameObject::IsChildOf(const GameObject* object) const
{
	const GameObject* current = m_pParent;

	while (current)
	{
		if (current == object)
		{
			return true;
		}

		current = current->m_pParent;
	}

	return false;
}
