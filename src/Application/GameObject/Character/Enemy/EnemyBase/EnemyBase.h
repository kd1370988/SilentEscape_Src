#pragma once
 
// =================================
// Forward Declarations
// =================================
class EnemyStateBase;
class PatrolRoute;
class NavigationManager;
class NavigationNode;

// ==========================
// EnemyBase Class
// ==========================
class EnemyBase : public GameObject
{
public:

	enum class AnimationType
	{
		Idle,
		Walk,
		Run,
		Attack,
		Alert,
		Stun
	};

	EnemyBase();
	virtual ~EnemyBase();

	virtual void Init() override;
	virtual void InitAfterLoad() override;
	virtual void PreUpdate() override;
	virtual void Update() override;
	virtual void PostUpdate() override;
	virtual void Submit()override;
	virtual void Finalize() override {}
	virtual void DrawImGui()override;

	virtual void OnCollision(Engine::Collision::Collider& self, Engine::Collision::Collider& other) override {}
	virtual void OnTriggerEnter(Engine::Collision::Collider& self, Engine::Collision::Collider& other) override {}
	virtual void OnTriggerExit(Engine::Collision::Collider& self, Engine::Collision::Collider& other) override {}

	virtual void OnHearingSound(const HearingSound& sound);

	virtual std::string GetType() const override = 0;
	ObjectType GetObjectType() const override { return ObjectType::Enemy; }

	void Deserialize(const nlohmann::json& jsonObj, Engine::Collision::CollisionManager& collisionManager) override;
	void Serialize(nlohmann::json& outJson) const override;

	void Stun(float stunTime);

	// State用構造体
	struct PlayerLastKnownInfo
	{
		GameObject* pPlayer = nullptr;
		DirectX::SimpleMath::Vector3 Position;
		DirectX::SimpleMath::Vector3 Direction;
		bool IsVisible = false;
	};

	// ========== State用呼び出し書き込み関数 ==========
	void ChangeState(std::unique_ptr<EnemyStateBase> newState);

	virtual void ChangeAnimation(AnimationType type) = 0;

	DirectX::SimpleMath::Vector3& GetAlertPos()
	{
		return m_alertPos;
	}
	void SetAlertPos(const DirectX::SimpleMath::Vector3& pos)
	{
		m_alertPos.x = pos.x;
		m_alertPos.y = 0.0f;
		m_alertPos.z = pos.z;
	}

	PlayerLastKnownInfo GetPlayerLastKnownInfo() const
	{
		return m_playerLastKnownInfo;
	}

	PatrolRoute* GetPatrolRoute() const
	{
		return m_pPatrolRoute;
	}

	size_t& GetCurrentPatrolPointIndex()
	{
		return m_currentPatrolPoint;
	}

	bool& GetPatrolReverse()
	{
		return m_isPatrolReverse;
	}

	NavigationManager* GetNavigationManager() const
	{
		return m_pNavigationManager;
	}

	bool GetIsDebug() const
	{
		return m_isDebug;
	}

	bool CheckHearingStimulus();

	void Move(const DirectX::SimpleMath::Vector3& moveDelta);
	void RotateTo(const DirectX::SimpleMath::Vector3& moveDir);

protected:

	static constexpr float ROTATION_SPEED = 10.0f;
	static constexpr float HEARING_RADIUS = 10.0f;
	
	PlayerLastKnownInfo m_playerLastKnownInfo;

	std::shared_ptr<Model>					 m_spModel = nullptr;
	Engine::Animation::Animator				 m_animator;
	std::vector<DirectX::SimpleMath::Matrix> m_nodeGlobalMatrices;

	// 巡回用
	Engine::Util::Guid 	m_patrolRouteGUID;
	PatrolRoute*		m_pPatrolRoute		 = nullptr;
	size_t				m_currentPatrolPoint = 0;
	bool				m_isPatrolReverse	 = false;
	bool				m_hasPatrolRoute	 = false;

	// A*用
	NavigationManager*			 m_pNavigationManager = nullptr;
	std::vector<NavigationNode*> m_currentPath;
	size_t						 m_currentPathIndex = 0;
	DirectX::SimpleMath::Vector3 m_alertPos;

	std::unique_ptr<EnemyStateBase> m_currentState;

	AnimationType m_currentAnimationType = AnimationType::Idle;

	float m_hearingRadius = 0.0f;

	bool m_isHeard = false;

	bool m_isDefeated = false;

	bool m_isDebug = false;

	HearingSound m_lastHearingSound{};
	bool m_hasHearingSound = false;
};