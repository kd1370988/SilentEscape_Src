#pragma once
#include "../Camera.h"

// ==========================
// EditorCamera Class
// ==========================
class EditorCamera : public Camera
{
public:

	EditorCamera();
	~EditorCamera() override = default;

	void Update() override;

	void SetMoveSpeed(float speed)
	{
		m_moveSpeed = speed;
	}
	void SetRotationSpeed(float speed)
	{
		m_rotationSpeed = speed;
	}

private:

	float m_moveSpeed	  = 15.0f;
	float m_rotationSpeed = 0.003f;

	float m_pitch = 0.0f;
	float m_yaw   = 0.0f;

	DirectX::SimpleMath::Vector3	m_position;
	DirectX::SimpleMath::Quaternion m_rotation;

	bool m_isFirstRelativeFrame = false;
};