#pragma once

// ==========================
// Camera class
// ==========================
class Camera
{
public:

	Camera();
	virtual ~Camera() = default;

	virtual void Update() {}

	void SetWorldMatrix(const DirectX::SimpleMath::Matrix& camMat)
	{
		m_worldMat		  = camMat;
		m_isViewDirty	  = true;
		m_isViewProjDirty = true;
	}

	void SetProjectionMatrix(float fov, float maxRange = 2000, float minRange = 0.01f,float width = 0, float height = 0);
	void SetProjectionMatrix(const DirectX::SimpleMath::Matrix& rProj);

	inline const DirectX::SimpleMath::Matrix& GetWorldMatrix() const
	{
		return m_worldMat;
	}

	inline const DirectX::SimpleMath::Matrix& GetViewMatrix() const
	{
		if (m_isViewDirty)
		{
			m_viewMat	  = m_worldMat.Invert();
			m_isViewDirty = false;
		}
		return m_viewMat;
	}

	inline const DirectX::SimpleMath::Matrix& GetProjMatrix() const 
	{
		return m_projMat;
	}

	inline const DirectX::SimpleMath::Matrix& GetViewProjMatrix() const
	{
		if (m_isViewProjDirty)
		{
			m_viewProjMat	  = GetViewMatrix() * GetProjMatrix();
			m_invViewProjMat  = m_viewProjMat.Invert();
			m_isViewProjDirty = false;
		}
		return m_viewProjMat;
	}

	void SetPos(const DirectX::SimpleMath::Vector3& pos)
	{
		m_worldMat._41		= pos.x;
		m_worldMat._42		= pos.y;
		m_worldMat._43		= pos.z;
		m_isViewDirty		= true;
		m_isViewProjDirty	= true;
	}

	void SetAspectRatio(float aspectRatio);

	Engine::RenderConstants::CbCamera GetCameraCBData();
	DirectX::BoundingFrustum& GetFrustum()
	{
		return m_camFrustum;
	}

	DirectX::SimpleMath::Ray GetRayFromScreenPos(float screenX, float screenY, float screenWidth, float screenHeight) const;

protected:

	// ワールド行列
	DirectX::SimpleMath::Matrix			m_worldMat;
	// 逆行列
	mutable DirectX::SimpleMath::Matrix m_viewMat;
	mutable bool						m_isViewDirty = true;
	// 投射行列
	DirectX::SimpleMath::Matrix			m_projMat;
	// 正射影
	mutable DirectX::SimpleMath::Matrix m_viewProjMat;
	mutable bool						m_isViewProjDirty = true;
	mutable DirectX::SimpleMath::Matrix m_invViewProjMat;

	// アスペクト比
	float m_fov = 60.0f;
	float m_aspectRatio = 16.0f / 9.0f;
	float m_maxRange = 2000.0f;
	float m_minRange = 0.01f;

	// フラスタム
	DirectX::BoundingFrustum			m_camFrustum;
};