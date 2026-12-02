#pragma once

class PlayerStateBase;
class EnemyBase;
class SoundUI;
class ItemUI;

class Player : public GameObject
{
public:

	GENERATE_CLASS_TYPE(Player);

	Player();
	~Player();

	void CollectResources(ResourceCollector& collector) override;
	void Init()			 override;
	void InitAfterLoad() override;
	void PreUpdate()	 override;
	void Update()		 override;
	void PostUpdate()	 override;
	void Submit()		 override;
	void Finalize()		 override;

	void DrawImGui() override;

	void Deserialize(const nlohmann::json& jsonObj, Engine::Collision::CollisionManager& collisionManager) override;
	void Serialize(nlohmann::json& outJson) const override;

	void OnCollision(Engine::Collision::Collider& self, Engine::Collision::Collider& other) override;
	void OnTriggerEnter(Engine::Collision::Collider& self, Engine::Collision::Collider& other) override;
	void OnTriggerExit(Engine::Collision::Collider& self, Engine::Collision::Collider& other) override;
	void OnHearingSound(const HearingSound& sound) override;

	ObjectType GetObjectType() const override { return ObjectType::Player; }

	bool HasGoalItem() const
	{
		return m_hasGoalItem;
	}
	void SetHasGoalItem(bool value)
	{
		m_hasGoalItem = value;
	}

	void GetStunGrenade();

	void Deth();

	// ========== Stateから呼び出す操作関数 ==========
	void ChangeState(std::unique_ptr<PlayerStateBase> newState);

	void PlaySoundVolume(float volume);

	// アニメーター取得
	Engine::Animation::Animator& GetAnimator()
	{
		return m_animator;
	}

	// 移動方向取得
	const DirectX::SimpleMath::Vector3& GetMoveDir() const
	{
		return m_moveDir;
	}

	// キー入力取得
	bool IsDashPressed() const
	{
		return m_isDashPressed;
	}
	bool IsSneakPressed() const
	{
		return m_isSneakPressed;
	}

	// 移動命令
	void Move(const DirectX::SimpleMath::Vector3& moveDelta);
	void RotateTo(const DirectX::SimpleMath::Vector3& moveDir);

private:

	void ThrowStunGrenade();
	void DrawGrenadeTrajectory();
	DirectX::SimpleMath::Vector3 GetGrenadeInitialVelocity();

	bool m_isFirst = true;

	// 移動方向に向けて回転する補間速度
	static constexpr float ROTATION_SPEED = 10.0f;

	// クリア用アイテムを所持しているか
	bool m_hasGoalItem = false;

	// スタングレネード所持数
	uint32_t m_stunGrenadeCount = 3;

	// 移動方向
	DirectX::SimpleMath::Vector3 m_moveDir = DirectX::SimpleMath::Vector3::Zero;

	// アクション入力
	bool m_isDashPressed  = false;
	bool m_isSneakPressed = false;

	// モデル
	std::shared_ptr<Model> m_spModel = nullptr;

	// アニメーション
	Engine::Animation::Animator				 m_animator;			// アニメーター
	std::vector<DirectX::SimpleMath::Matrix> m_nodeGlobalMatrices;	// スキニング用のノードグローバル行列

	// 現在のプレイヤーステート
	std::unique_ptr<PlayerStateBase> m_currentState;

	// バックスタブ対象
	EnemyBase* m_pBackstabTarget = nullptr;

	// サウンドUI用
	Engine::Util::Guid	m_soundUIGUID;
	SoundUI*			m_pSoundUI			 = nullptr;
	bool				m_hasSoundUIAssigned = false;

	// アイテムUI用
	Engine::Util::Guid	m_itemUIGUID;
	ItemUI*				m_pItemUI			= nullptr;
	bool				m_hasItemUIAssigned = false;
};