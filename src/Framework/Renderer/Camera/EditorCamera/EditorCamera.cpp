#include "EditorCamera.h"

EditorCamera::EditorCamera()
	: m_position(0.0f,5.0f,-10.0f)
	, m_rotation(DirectX::SimpleMath::Quaternion::Identity)
{
}

void EditorCamera::Update()
{
	float deltaTime = Engine::Core::Time::GetInstance().GetDeltaTime();

	auto& input			= Engine::Core::InputManager::GetInstance();
	auto& mouse		    = input.GetMouse();
	auto& mouseState	= input.GetMouseState();
	auto& mouseTrack	= input.GetMouseTracker();
	auto& keyboardState = input.GetKeyboardState();

	m_isFirstRelativeFrame = false;

	if (mouseTrack.rightButton == DirectX::Mouse::ButtonStateTracker::PRESSED)
	{
		mouse.SetMode(DirectX::Mouse::MODE_RELATIVE);
		m_isFirstRelativeFrame = true;
	}
	else if (mouseTrack.rightButton == DirectX::Mouse::ButtonStateTracker::RELEASED)
	{
		mouse.SetMode(DirectX::Mouse::MODE_ABSOLUTE);
	}

	if(mouseState.rightButton)
	{
		if (m_isFirstRelativeFrame)
		{
			m_isFirstRelativeFrame = false;
		}
		else
		{
			m_yaw   += mouseState.x * m_rotationSpeed;
			m_pitch += mouseState.y * m_rotationSpeed;

			float limit = DirectX::XM_PI / 2.0f - 0.01f;
			m_pitch = std::clamp(m_pitch, -limit, limit);

			m_rotation = DirectX::SimpleMath::Quaternion::CreateFromYawPitchRoll(m_yaw, m_pitch, 0.0f);
		}

		DirectX::SimpleMath::Vector3 moveDir = DirectX::SimpleMath::Vector3::Zero;

		if (keyboardState.W) moveDir.z += 1.0f;
		if (keyboardState.S) moveDir.z -= 1.0f;
		if (keyboardState.D) moveDir.x += 1.0f;
		if (keyboardState.A) moveDir.x -= 1.0f;
		if (keyboardState.E) moveDir.y += 1.0f;
		if (keyboardState.Q) moveDir.y -= 1.0f;

		if (moveDir.LengthSquared() > 0.0f)
		{
			moveDir.Normalize();

			DirectX::SimpleMath::Vector3 forward = DirectX::SimpleMath::Vector3::Transform(DirectX::SimpleMath::Vector3::Backward, m_rotation);
			DirectX::SimpleMath::Vector3 right	 = DirectX::SimpleMath::Vector3::Transform(DirectX::SimpleMath::Vector3::Right, m_rotation);
			DirectX::SimpleMath::Vector3 up		 = DirectX::SimpleMath::Vector3::Transform(DirectX::SimpleMath::Vector3::Up, m_rotation);

			m_position += (forward * moveDir.z + right * moveDir.x + up * moveDir.y) * m_moveSpeed * deltaTime;
		}
	}

	DirectX::SimpleMath::Vector3 forward = DirectX::SimpleMath::Vector3::Transform(DirectX::SimpleMath::Vector3::Backward, m_rotation);
	DirectX::SimpleMath::Vector3 target  = m_position + forward;
	DirectX::SimpleMath::Matrix  view	 = DirectX::XMMatrixLookAtLH(m_position, target, DirectX::SimpleMath::Vector3::Up);

	SetWorldMatrix(view.Invert());
}
