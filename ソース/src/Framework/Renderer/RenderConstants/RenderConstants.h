#pragma once

namespace Engine::RenderConstants
{
	// =================================
	//  カメラ
	// =================================
	struct alignas(256) CbCamera
	{
		DirectX::SimpleMath::Matrix ViewProjMat;
		DirectX::SimpleMath::Matrix InvViewProjMat;

		DirectX::SimpleMath::Vector3 CamPos;
		float _Padding;

		DirectX::SimpleMath::Vector4 FrustumPlanes[6];

		DirectX::SimpleMath::Vector3 CamRight;
		float _Padding2;

		DirectX::SimpleMath::Vector3 CamUp;
		float _Padding3;
	};

	// =================================
	//  影関係
	// =================================
	// カスケード数
	constexpr uint32_t		NUM_CASCADES				= 3;
	inline constexpr float	CASCADE_SIZES[NUM_CASCADES] = { 20.0f,80.0f,200.0f };
	struct alignas(256) CbCascadeShadow
	{
		DirectX::SimpleMath::Matrix  LightViewProj[NUM_CASCADES];
		DirectX::SimpleMath::Vector4 FrustumPlanes[NUM_CASCADES][6];
	};

	struct alignas(256) CbStaticShadow
	{
		DirectX::SimpleMath::Matrix  StaticLightViewProj;
		DirectX::SimpleMath::Vector4 FrustumPlanes[6];
	};

	// =================================
	//  ライト関係
	// =================================
	struct alignas(256) CbDirLight
	{
		DirectX::SimpleMath::Vector3 LightDir;	// ライト方向
		float						 Intensity;	// 光の強さ

		DirectX::SimpleMath::Vector3 LightColor;// 光の色
		float						 _Padding;	// パディング
	};

	struct alignas(256) CbAmbient
	{
		DirectX::SimpleMath::Vector3 AmbientColor;
		float						 IBLIntensity;
		
		DirectX::SimpleMath::Vector3 FogColor;
		float						 FogIntensity;
		
		float						 FogStart;
		float						 FogEnd;
		float						 _Padding[2];
	};

	constexpr uint32_t MAX_POINT_LIGHT = 32;
	struct PointLight
	{
		DirectX::SimpleMath::Vector3 Pos;
		float						 Range;

		DirectX::SimpleMath::Vector3 Color;
		float						 Intensity;

		uint32_t					 Enabled = 1; // 有効フラグ
		float						 _Padding[3]; // パディング
	};
	struct alignas(256) CbPointLights
	{
		PointLight	Lights[MAX_POINT_LIGHT];
		uint32_t	Count;
		uint32_t	_Padding[3];
	};

	constexpr uint32_t MAX_SPOT_LIGHT = 64;
	struct SpotLight
	{
		DirectX::SimpleMath::Vector3 Pos;
		float						 Range;

		DirectX::SimpleMath::Vector3 Dir;
		float						 Angle;

		DirectX::SimpleMath::Vector3 Color;
		float						 Intensity;

		uint32_t					 Enabled = 1; // 有効フラグ
		float						 _Padding[3]; // パディング
	};
	struct alignas(256) CbSpotLights
	{
		SpotLight Lights[MAX_SPOT_LIGHT];
		uint32_t  Count;
		uint32_t  _Padding[3];
	};

	constexpr uint32_t MAX_CAPSULE_LIGHT = 128;
	struct CapsuleLight
	{
		DirectX::SimpleMath::Vector3 Start;
		float						 Radius;

		DirectX::SimpleMath::Vector3 End;
		float						 Intensity;

		DirectX::SimpleMath::Vector3 Color;
		float						 Range;

		uint32_t					 Enabled = 1; // 有効フラグ
		float						 _Padding[3]; // パディング
	};
	struct alignas(256) CbCapsuleLights
	{
		CapsuleLight Lights[MAX_CAPSULE_LIGHT];
		uint32_t	 Count;
		uint32_t	 _Padding[3];
	};

	// =================================
	//  モデル関係
	// =================================
	struct alignas(256) CbMaterial
	{
		DirectX::SimpleMath::Vector3 BaseColor;
		float						 Alpha;
		float						 Roughness;
		float						 Metallic;
	};

	struct alignas(256) CbMesh
	{
		DirectX::SimpleMath::Matrix WorldMat;

		uint32_t MeshletIndex;
		uint32_t VertexIndex;
		uint32_t UniqueIndex;
		uint32_t PrimitiveIndex;

		uint32_t IsSkinned;

		uint32_t BoundsIndex;
		uint32_t MeshletCount_SubMesh;

		uint32_t IsOutlineTarget;
	};

	struct alignas(256) CbSkinning
	{
		DirectX::SimpleMath::Matrix BoneMatrices[256];
	};
}