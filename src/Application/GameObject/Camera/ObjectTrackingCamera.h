#pragma once
#include "../../../Framework/Renderer/Camera/Camera.h"

// ==========================
// ObjectTracingCamera Class
// ==========================
class ObjectTrackingCamera : public GameObject
{
public:

	GENERATE_CLASS_TYPE(ObjectTrackingCamera);


	ObjectTrackingCamera();
	~ObjectTrackingCamera() override = default;

	void Update() override;
	void PostUpdate() override;
	void Submit() override;

	void DrawImGui() override;

	void Deserialize(const nlohmann::json& jsonObj, Engine::Collision::CollisionManager& collisionManager) override;
	void Serialize(nlohmann::json& outJson) const override;

	void OnHearingSound(const HearingSound& sound) override;

	GameObject::ObjectType GetObjectType() const override
	{
		return GameObject::ObjectType::ObjectTrackingCamera;
	}

	void SetADSMode(bool isADS)
	{
		m_isADSMode = isADS;
	}

	void SetTargetGUID(const Engine::Util::Guid& guid)
	{
		m_targetGUID = guid;
		m_hasTarget = true;
	}
	void SetOffset(float distance, float height)
	{
		m_distance	= distance;
		m_height	= height;
	}
	void SetAngle(float pitch, float yaw)
	{
		m_pitch = pitch;
		m_yaw	= yaw;
	}

	std::shared_ptr<Camera> GetCamera() const
	{
		return m_spCamera;
	}

	void ClearTarget()
	{
		m_hasTarget = false;
	}

private:

	static constexpr float MOUSE_ROTATION_SPEED			= 0.005f;
	
	// メインカメラかどうか
	bool m_isMainCamera = true;

	Engine::Util::Guid m_targetGUID;
	bool m_hasTarget = false;

	std::shared_ptr<Camera> m_spCamera;

	float m_distance = 6.0f;
	float m_height	 = 2.5f;
	float m_pitch	 = 0.0f;
	float m_yaw		 = 0.0f;

	bool m_isADSMode = false;
	DirectX::SimpleMath::Vector3 m_cameraOffset = DirectX::SimpleMath::Vector3::Zero;

};