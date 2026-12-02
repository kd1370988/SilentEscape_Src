#include "Camera.h"
#include "../../Core/EngineConfig.h"

Camera::Camera()
{
	SetProjectionMatrix(60, 2000.0f, 0.01f, Engine::Config::DefaultWidth,Engine::Config::DefaultHeight);
	SetWorldMatrix(DirectX::SimpleMath::Matrix::Identity);
}

void Camera::SetProjectionMatrix(float fov, float maxRange, float minRange, float width, float height)
{
	m_fov = DirectX::XMConvertToRadians(fov);
	m_maxRange = maxRange;
	m_minRange = minRange;

	if (height > 0.0f)
	{
		m_aspectRatio = width / height;
	}

	m_projMat		  = DirectX::XMMatrixPerspectiveFovLH(m_fov, m_aspectRatio, minRange, maxRange);
	m_isViewProjDirty = true;
}

void Camera::SetProjectionMatrix(const DirectX::SimpleMath::Matrix& rProj)
{
	m_projMat			= rProj;
	m_isViewProjDirty	= true;
}

void Camera::SetAspectRatio(float aspectRatio)
{
	if (aspectRatio <= 0.0f) return;

	m_aspectRatio = aspectRatio;

	m_projMat = DirectX::SimpleMath::Matrix::CreatePerspectiveFieldOfView(m_fov, m_aspectRatio, m_minRange, m_maxRange);

	m_isViewProjDirty = true;
}

Engine::RenderConstants::CbCamera Camera::GetCameraCBData()
{
	// カリング用フラスタム抽出
	DirectX::BoundingFrustum::CreateFromMatrix(m_camFrustum, GetProjMatrix());
	auto invView = GetViewMatrix().Invert();
	m_camFrustum.Transform(m_camFrustum, invView);

	DirectX::XMVECTOR planes[6];
	m_camFrustum.GetPlanes(&planes[0], &planes[1], &planes[2], &planes[3], &planes[4], &planes[5]);
	
	Engine::RenderConstants::CbCamera cbCamera;
	cbCamera.ViewProjMat	= GetViewProjMatrix();
	cbCamera.InvViewProjMat = GetViewProjMatrix().Invert();
	cbCamera.CamPos			= GetViewMatrix().Invert().Translation();
	for (int i = 0; i < 6; ++i)
	{
		DirectX::XMStoreFloat4((DirectX::XMFLOAT4*)&cbCamera.FrustumPlanes[i], planes[i]);
	}

	auto mat = GetWorldMatrix();

	cbCamera.CamRight = mat.Right();
	cbCamera.CamUp	  = mat.Up();

	cbCamera.CamRight.Normalize();
	cbCamera.CamUp.Normalize();;
	
	return cbCamera;
}

DirectX::SimpleMath::Ray Camera::GetRayFromScreenPos(float screenX, float screenY, float screenWidth, float screenHeight) const
{
	// ViewProjection逆行列
	GetViewProjMatrix();

	// スクリーン座標変換
	float ndcX = (screenX / screenWidth) * 2.0f - 1.0f;
	float ndcY = 1.0f - (screenY / screenHeight) * 2.0f;

	// NDC座標から-rayの始点と方向を計算
	DirectX::SimpleMath::Vector3 nearPoint = DirectX::SimpleMath::Vector3(ndcX, ndcY, 0.0f);
	DirectX::SimpleMath::Vector3 farPoint  = DirectX::SimpleMath::Vector3(ndcX, ndcY, 1.0f);

	// 逆行列を適用してワールド座標に変換
	nearPoint = DirectX::SimpleMath::Vector3::Transform(nearPoint, GetViewProjMatrix().Invert());
	farPoint  = DirectX::SimpleMath::Vector3::Transform(farPoint, GetViewProjMatrix().Invert());

	// Ray作成
	DirectX::SimpleMath::Vector3 rayDir = farPoint - nearPoint;

	// 正規化
	rayDir.Normalize();

	return DirectX::SimpleMath::Ray(nearPoint, rayDir);
}
