#include "Player.h"

#include "State/Spawn/PlayerSpawnState.h"
#include "State/Deth/PlayerDethState.h"

#include "../../../../Framework/Renderer/Camera/Camera.h"
#include "../../Light/LightObject.h"
#include "../../UI/Sound/SoundUI.h"
#include "../../UI/Item/ItemUI.h"
#include "../../AudioObject/StunGrenade/StunGrenade.h"
#include "../../Camera/ObjectTrackingCamera.h"

REGISTER_GAMEOBJECT(Player)

Player::Player()
{
}

Player::~Player()
{
	Finalize();
}

void Player::CollectResources(ResourceCollector& collector)
{
	// モデル登録
	collector.AddModel("Assets/Models/Character/Player.glb");
}

void Player::Init()
{
	// 読み込み
	m_spModel = App::GetInstance().GetResourceManager().GetModelManager().LoadModel("Assets/Models/Character/Player.glb");

	ChangeState(std::make_unique<PlayerSpawnState>());

	m_pOwnerScene->GetInteractionManager().SetPlayer(this);
}

void Player::InitAfterLoad()
{
	auto soundUI = m_pOwnerScene->FindObjectByGuid(m_soundUIGUID);
	if (soundUI && soundUI->GetObjectType() == GameObject::ObjectType::SoundUI)
	{
		m_pSoundUI = static_cast<SoundUI*>(soundUI);
	}

	auto itemUI = m_pOwnerScene->FindObjectByGuid(m_itemUIGUID);
	if (itemUI && itemUI->GetObjectType() == GameObject::ObjectType::ItemUI)
	{
		m_pItemUI = static_cast<ItemUI*>(itemUI);
		m_pItemUI->SetGrenadeCount(m_stunGrenadeCount);
	}
}

void Player::PreUpdate()
{
	m_isFirst = true;
}

void Player::Update()
{
	if (!m_isActive) return;

	auto& inputManager	= Engine::Core::InputManager::GetInstance();
	auto& keyboardTrack = inputManager.GetKeyboardTracker();
	auto& keyboardState = inputManager.GetKeyboardState();
	auto& mouseTracker	= inputManager.GetMouseTracker();
	auto& mouseState	= inputManager.GetMouseState();

	// 移動キー
	DirectX::SimpleMath::Vector3 localInput = DirectX::SimpleMath::Vector3::Zero;
	if (keyboardState.W) localInput.z = -1.0f;
	if (keyboardState.S) localInput.z =  1.0f;
	if (keyboardState.A) localInput.x = -1.0f;
	if (keyboardState.D) localInput.x =  1.0f;

	// 移動方向
	m_moveDir = DirectX::SimpleMath::Vector3::Zero;
	if (localInput.LengthSquared() > 0.0f)
	{
		localInput.Normalize();

		auto camera = m_pOwnerScene->GetMainGameCamera();

		DirectX::SimpleMath::Vector3 forward = DirectX::SimpleMath::Vector3::Forward;
		DirectX::SimpleMath::Vector3 right	 = DirectX::SimpleMath::Vector3::Right;

		if (camera)
		{
			auto camWorld = camera->GetWorldMatrix();
			forward = DirectX::SimpleMath::Vector3::TransformNormal(DirectX::SimpleMath::Vector3::Forward, camWorld);
			right	= DirectX::SimpleMath::Vector3::TransformNormal(DirectX::SimpleMath::Vector3::Right, camWorld);
		}

		forward.y = 0.0f;
		forward.Normalize();

		right.y = 0.0f;
		right.Normalize();

		m_moveDir = (forward * localInput.z) + (right * localInput.x);
		m_moveDir.Normalize();
	}

	// ダッシュキー
	m_isDashPressed = keyboardState.LeftShift;

	// スニークキー
	m_isSneakPressed = keyboardState.LeftControl;

	// スタングレネード用 
	if(mouseState.rightButton == DirectX::Mouse::ButtonStateTracker::HELD)
	{
		// ADS状態の時は移動を制限
		m_moveDir		*= 0.7f;
		m_isDashPressed  = false;

		App::GetInstance().GetSceneManager().GetCurrentScene()->GetMainObjectTrackingCamera()->SetADSMode(true);

		DrawGrenadeTrajectory();

		auto forward = App::GetInstance().GetSceneManager().GetCurrentScene()->GetMainObjectTrackingCamera()->GetWorldMatrix().Backward();

		forward.y = 0.0f;

		if (forward.LengthSquared() > 0.001f)
		{
			forward.Normalize();
			RotateTo(forward);
		}

		if (mouseTracker.leftButton == mouseTracker.PRESSED)
		{
			ThrowStunGrenade();
		}
	}
	else
	{
		App::GetInstance().GetSceneManager().GetCurrentScene()->GetMainObjectTrackingCamera()->SetADSMode(false);
	}

	// ライトのオンオフ
	if (m_children.size() > 0)
	{
		for (auto* child : m_children)
		{
			if (child->GetObjectType() == GameObject::ObjectType::LightObject)
			{
				auto light = static_cast<LightObject*>(child);

				if (keyboardTrack.pressed.Q)
				{
					light->SetLightEnabled(!light->IsLightEnabled());
				}
			}
		}
	}

	// ステートの更新
	if (m_currentState)
	{
		m_currentState->Update(this);
	}

	// アニメーションの更新
	if(m_spModel)
	{
		m_animator.Update(m_spModel.get());
		m_animator.CalculateGlobalMatrices(m_spModel.get(), m_nodeGlobalMatrices);
	}
}

void Player::PostUpdate()
{
	if (!m_isActive) return;

	// 行列更新
	UpdateMatrix();
}

void Player::Submit()
{
	if (!m_isActive || !m_spModel) return;

	GameObject::Submit();
	auto& renderer = App::GetInstance().GetRenderer();
	m_spModel->SubmitModel(m_worldMatrix,m_queueType,m_mobility, &renderer,m_guid,&m_nodeGlobalMatrices);
}

void Player::Finalize()
{
	m_spModel = nullptr;
}

void Player::DrawImGui()
{
	GameObject::DrawImGui();

	auto scene = App::GetInstance().GetSceneManager().GetCurrentScene();

	// SoundUI接続用
	{
		// 重複しないように設定
		ImGui::PushID("SoundUI");

		ImGui::Text("SoundUI : ");
		ImGui::SameLine();

		// 現在接続されているSoundUIの名前を取得
		std::string currentTargetName = "None";
		if (m_hasSoundUIAssigned)
		{
			auto target = scene->FindObjectByGuid(m_soundUIGUID);
			if (target)
			{
				currentTargetName = target->GetName();
			}
			else
			{
				// 接続先が見つからない場合は接続状態を解除
				m_hasSoundUIAssigned = false;
			}
		}

		// 接続先の名前を表示
		ImGui::Button(currentTargetName.c_str(), ImVec2(-FLT_MIN, 0));

		if (ImGui::BeginDragDropTarget())
		{
			if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("GAMEOBJECT_GUID"))
			{
				IM_ASSERT(payload->DataSize == sizeof(Engine::Util::Guid));

				// ドロップされたオブジェクトのGUIDを取得
				Engine::Util::Guid droppedGuid = *(const Engine::Util::Guid*)payload->Data;
				m_soundUIGUID = droppedGuid;

				// オブジェクトを探して型があっているか確認
				auto soundUI = scene->FindObjectByGuid(m_soundUIGUID);
				if (soundUI && soundUI->GetObjectType() == GameObject::ObjectType::SoundUI)
				{
					m_pSoundUI = static_cast<SoundUI*>(soundUI);
					m_hasSoundUIAssigned = true;
				}
			}
			ImGui::EndDragDropTarget();
		}

		if (m_hasSoundUIAssigned)
		{
			if (ImGui::Button("Clear SoundUI"))
			{
				m_hasSoundUIAssigned = false;
			}
		}

		ImGui::PopID();
	}

	// ItemUI接続用
	{
		// 重複しないように設定
		ImGui::PushID("ItemUI");

		ImGui::Text("ItemUI : ");
		ImGui::SameLine();

		// 現在接続されているItemUIの名前を取得
		std::string currentTargetName = "None";
		if (m_hasItemUIAssigned)
		{
			auto target = scene->FindObjectByGuid(m_itemUIGUID);
			if (target)
			{
				currentTargetName = target->GetName();
			}
			else
			{
				// 接続先が見つからない場合は接続状態を解除
				m_hasItemUIAssigned = false;
			}
		}

		// 接続先の名前を表示
		ImGui::Button(currentTargetName.c_str(), ImVec2(-FLT_MIN, 0));

		if (ImGui::BeginDragDropTarget())
		{
			if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("GAMEOBJECT_GUID"))
			{
				IM_ASSERT(payload->DataSize == sizeof(Engine::Util::Guid));

				// ドロップされたオブジェクトのGUIDを取得
				Engine::Util::Guid droppedGuid = *(const Engine::Util::Guid*)payload->Data;
				m_itemUIGUID = droppedGuid;

				// オブジェクトを探して型があっているか確認
				auto itemUI = scene->FindObjectByGuid(m_itemUIGUID);
				if (itemUI && itemUI->GetObjectType() == GameObject::ObjectType::ItemUI)
				{
					m_pItemUI = static_cast<ItemUI*>(itemUI);
					m_hasItemUIAssigned = true;
				}
			}
			ImGui::EndDragDropTarget();
		}

		if (m_hasItemUIAssigned)
		{
			if (ImGui::Button("Clear ItemUI"))
			{
				m_hasItemUIAssigned = false;
			}
		}

		ImGui::PopID();
	}

	// モデル情報
	if(m_spModel)
	{
		auto* pMatManager = App::GetInstance().GetRenderer().GetMaterialManager();
		if(pMatManager)
		{
			ImGui::Spacing();

			m_spModel->DrawImGui(*pMatManager,"Player_Model");
		}
	}
}

void Player::Deserialize(const nlohmann::json& jsonObj, Engine::Collision::CollisionManager& collisionManager)
{
	GameObject::Deserialize(jsonObj,collisionManager);

	if (jsonObj.contains("SoundUIGUID"))
	{
		std::string soundUIGUID = jsonObj["SoundUIGUID"].get<std::string>();
		m_soundUIGUID.FromString(soundUIGUID);
	}

	if (jsonObj.contains("ItemUIGUID"))
	{
		std::string itemUIGUID = jsonObj["ItemUIGUID"].get<std::string>();
		m_itemUIGUID.FromString(itemUIGUID);
	}
}

void Player::Serialize(nlohmann::json & outJson) const
{
	GameObject::Serialize(outJson);

	outJson["SoundUIGUID"] = m_soundUIGUID.ToString();
	outJson["ItemUIGUID"]  = m_itemUIGUID.ToString();
}

void Player::OnCollision(Engine::Collision::Collider& self, Engine::Collision::Collider& other)
{}

void Player::OnTriggerEnter(Engine::Collision::Collider & self, Engine::Collision::Collider & other)
{
	auto& interactionMng = App::GetInstance().GetSceneManager().GetCurrentScene()->GetInteractionManager();

	// アイテムを拾える範囲に入ったら
	if (other.GetTag() == Engine::Collision::ColliderTag::Pickup)
	{
		// コライダーの所有者が取得可能なアイテムかどうか確認
		if (other.GetOwner().GetObjectType() == GameObject::ObjectType::PickupItem)
		{
			interactionMng.SetCurrentTarget(&other.GetOwner());
		}
	}
}

void Player::OnTriggerExit(Engine::Collision::Collider & self, Engine::Collision::Collider & other)
{
	auto& interactionMng = App::GetInstance().GetSceneManager().GetCurrentScene()->GetInteractionManager();

	if (other.GetTag() == Engine::Collision::ColliderTag::Pickup)
	{
		// コライダーのオーナが拾えるアイテムかどうか確認
		if (other.GetOwner().GetObjectType() == GameObject::ObjectType::PickupItem)
		{
			interactionMng.ClearCurrentTarget(&other.GetOwner());
		}
	}
}

void Player::OnHearingSound(const HearingSound& sound)
{
	// 音声が聞こえたときの処理
	float pathLength = 0.0f;

	// 音源から聞こえた位置までの距離を計算
	DirectX::SimpleMath::Vector3 lastPos = sound.SoundPos;

	for (uint32_t i = 0; i < sound.PathCount; ++i)
	{
		const DirectX::SimpleMath::Vector3& pos = sound.SoundPath[i];

		pathLength += (pos - lastPos).Length();
		lastPos		= pos;
	}

	pathLength += (sound.HeardPos - lastPos).Length();
	pathLength += (GetPos() - sound.HeardPos).Length();

	// 音速(m/s)を使って遅延時間を計算
	constexpr float SOUND_SPEED = 363.0f;
	float delay = pathLength / SOUND_SPEED;

	// 音源の位置に反射音を再生
	App::GetInstance().GetAudioEngine().PlayerReflectionSound(sound.SourceSound, sound.PerceivedVolume, delay, sound.HeardPos);
}

void Player::GetStunGrenade()
{
	m_stunGrenadeCount++;

	if (m_pItemUI)
	{
		m_pItemUI->SetGrenadeCount(m_stunGrenadeCount);
	}
}

void Player::Deth()
{
	ChangeState(std::make_unique<PlayerDethState>());
}

void Player::ChangeState(std::unique_ptr<PlayerStateBase> newState)
{
	if (m_currentState)
	{
		m_currentState->Exit(this);
	}

	m_currentState = std::move(newState);

	if (m_currentState)
	{
		m_currentState->Enter(this);
	}
}

void Player::PlaySoundVolume(float volume)
{
	if (!m_pSoundUI) return;

	m_pSoundUI->SetSoundVolume(volume);
}

void Player::Move(const DirectX::SimpleMath::Vector3& moveDelta)
{
	m_transform.Pos += moveDelta;
}

void Player::RotateTo(const DirectX::SimpleMath::Vector3& moveDir)
{
	if (moveDir.LengthSquared() < 0.001f) return;
	if (!m_isFirst) return;

	float targetYaw = std::atan2(moveDir.x, moveDir.z);

	DirectX::SimpleMath::Quaternion targetRot = DirectX::SimpleMath::Quaternion::CreateFromAxisAngle(DirectX::SimpleMath::Vector3::Up, targetYaw);

	m_transform.Rotate = DirectX::SimpleMath::Quaternion::Slerp(m_transform.Rotate, targetRot, ROTATION_SPEED * Engine::Core::Time::GetInstance().GetDeltaTime());

	m_isFirst = false;
}

void Player::ThrowStunGrenade()
{
	// グレネードの所持数が０以下なら投げない
	if (m_stunGrenadeCount <= 0)return;

	// プレイヤーの回転を考慮して、投擲位置のオフセットを計算
	DirectX::SimpleMath::Vector3 offset = DirectX::SimpleMath::Vector3::Transform(DirectX::SimpleMath::Vector3(0.5f, 2.0f, 0.0f), m_transform.Rotate);
	const auto throwPos = m_transform.Pos + offset;

	// 投擲時の角度を取得
	auto velocity = GetGrenadeInitialVelocity();
	
	// グレネードを生成
	auto grenade = std::make_unique<StunGrenade>();
	grenade->Init();
	grenade->SetPos(throwPos);
	grenade->Throw(velocity);
	App::GetInstance().GetSceneManager().GetCurrentScene()->AddObject(std::move(grenade));

	// 所持数を減らす
	m_stunGrenadeCount--;

	// UIを更新
	if (m_pItemUI)
	{
		m_pItemUI->SetGrenadeCount(m_stunGrenadeCount);
	}
}

void Player::DrawGrenadeTrajectory()
{
	// プレイヤーの回転を考慮して、投擲位置のオフセットを計算
	DirectX::SimpleMath::Vector3 offset = DirectX::SimpleMath::Vector3::Transform(DirectX::SimpleMath::Vector3(0.5f, 2.0f, 0.0f), m_transform.Rotate);
	const auto startPos = m_transform.Pos + offset;

	// 投擲時の角度を取得
	auto velocity = GetGrenadeInitialVelocity();

	// 重力加速度
	const float gravity = 9.8f;

	// 軌道計算の時間間隔と描画区間数
	constexpr float TIME_STEP	  = 0.05f;
	constexpr int	SEGMENT_COUNT = 30;

	// 現在の計算位置を初期位置に設定
	auto previousPos = startPos;

	// 時間を少しずつ進めながら、放物線状の軌道を計算
	for (int i = 1; i <= SEGMENT_COUNT; ++i)
	{
		// 重力によってY方向の速度を減少
		velocity.y -= gravity * TIME_STEP;

		// 次ステップの位置を計算
		const auto currentPos = previousPos + velocity * TIME_STEP;

		// 壁に当たったら描画を中止
		const auto  move		 = previousPos - currentPos;
		const float moveDistance = move.Length();

		if (moveDistance > 0.001f)
		{
			const auto rayDir = move / moveDistance;

			const auto hit = App::GetInstance().GetSceneManager().GetCollisionManager().Raycast(
				currentPos,
				rayDir,
				moveDistance,
				Engine::Collision::Layer::Ground
			);

			// 衝突したら終了
			if (hit.IsHit) break;
		}

		// ２区間ごとに線を描画
		if (i % 2 == 0)
		{
			App::GetInstance().GetRenderer().AddLine(previousPos, currentPos, DirectX::SimpleMath::Vector4(0.0f, 1.0f, 0.0f, 1.0f));
		}

		// 次の区間の開始位置を更新
		previousPos = currentPos;
	}
}

DirectX::SimpleMath::Vector3 Player::GetGrenadeInitialVelocity()
{
	auto* scene = App::GetInstance().GetSceneManager().GetCurrentScene();
	if (!scene) return DirectX::SimpleMath::Vector3::Zero;

	std::shared_ptr<Camera> camera = scene->GetMainGameCamera();
	if(!camera) return DirectX::SimpleMath::Vector3::Zero;

	auto direction = camera->GetWorldMatrix().Backward();
	direction.Normalize();

	// 初速
	const float THROW_SPEED		= 10.0f;
	const float THROW_UP_SPEED	= 4.0f;

	auto velocity  = direction * THROW_SPEED;
	velocity.y    += THROW_UP_SPEED;

	return velocity;
}
