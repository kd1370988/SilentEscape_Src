#include "../BRDF.hlsli"

RaytracingAccelerationStructure SceneTLAS : register(t0);

cbuffer RootConstants : register(b0)
{
    uint g_MaterialBaseBufferIdx;
    uint g_GeometryDataBufferIdx;
    uint g_AlbedoTextureIdx;
    uint g_NormalTextureIdx;
    uint g_MetalicTextureIdx;
    uint g_DepthTextureIdx;
    uint g_IBLTextureIdx;
    uint g_RayReflectIdx;
    uint g_LightingOutputIdx;
}

cbuffer CBCamera : register(b1)
{
    row_major float4x4 g_ViewProj;
    row_major float4x4 g_InvViewProj;
    float3             g_CameraPos;
    float              _padding1;
};

cbuffer CBDirLight : register(b2)
{
    float3 g_LightDir;
    float  g_LightIntensity;
    float3 g_LightColor;
    float  _padding2;
};

cbuffer CBAmbient : register(b3)
{
    float3 g_AmbientColor;
    float  g_IBLIntensity;
    
    float3 g_FogColor;
    float  g_FogIntensity;
    float  g_FogStart;
    float  g_FogEnd;
};

#define MAX_POINT_LIGHT 32
struct PointLight
{
    float3 Pos;
    float  Range;
    
    float3 Color;
    float  Intensity;
    
    uint   Enabled;
    float3 _padding;
};
cbuffer CbPointLights : register(b4)
{
    PointLight g_PointLights[MAX_POINT_LIGHT];
    uint g_PointLightCount;
}

#define MAX_SPOT_LIGHT 64
struct SpotLight
{
    float3 Pos;
    float  Range;
    
    float3 Dir;
    float  Angle;
    
    float3 Color;
    float  Intensity;
    
    uint   Enabled;
    float3 _padding;
};
cbuffer CbSpotLights : register(b5)
{
    SpotLight g_SpotLights[MAX_SPOT_LIGHT];
    uint g_SpotLightCount;
}

#define MAX_CAPSULE_LIGHT 128
struct CapsuleLight
{
    float3 Start;
    float  Radius;
    
    float3 End;
    float  Intensity;
    
    float3 Color;
    float  Range;
    
    uint   Enabled;
    float3 _padding;
};
cbuffer CbCapsuleLights : register(b6)
{
    CapsuleLight g_CapsuleLights[MAX_CAPSULE_LIGHT];
    uint g_CapsuleLightCount;
}

SamplerState g_Sampler : register(s0);
SamplerState g_LinerClampSampler : register(s1);

struct GBufferTextures
{
    Texture2D AlbedoTex;
    Texture2D NormalTex;
    Texture2D MetalicTex;
    Texture2D DepthTex;
};

struct GBufferData
{
    float3 Albedo;
    float3 Normal;
    float3 Emissive;
    
    float Roughness;
    float Metallic;
    float AO;
    
    float  Depth;
    float3 WorldPos;
};

struct SurfaceData
{
    float3 N;
    float3 V;
    float3 R;
    
    float3 Ks;
    float3 Kd;
    
    float NdotV;
};

struct ShadowPayload
{
    bool    isHit;          // 当たったかどうか
    float3  Normal;
    float3  WorldPos;
    uint    MaterialIndex;
};

GBufferTextures GetGBufferTextures()
{
    GBufferTextures tex;
    tex.AlbedoTex  = ResourceDescriptorHeap[g_AlbedoTextureIdx];
    tex.NormalTex  = ResourceDescriptorHeap[g_NormalTextureIdx];
    tex.MetalicTex = ResourceDescriptorHeap[g_MetalicTextureIdx];
    tex.DepthTex   = ResourceDescriptorHeap[g_DepthTextureIdx];
    return tex;
}

GBufferData LoadGBuffer
(
    GBufferTextures gbufferTextures,
    int3 screenPos,
    float2 uv
)
{
    GBufferData data = (GBufferData) 0;
    
    float4 g0 = gbufferTextures.AlbedoTex.Load(screenPos);
    float4 g1 = gbufferTextures.NormalTex.Load(screenPos);
    float4 g2 = gbufferTextures.MetalicTex.Load(screenPos);
    
    data.Albedo     = g0.rgb;
    data.Roughness  = max(g0.a, 0.05f);

    data.Normal     = g1.rgb;
    data.Metallic   = g1.a;
    
    data.Emissive   = g2.rgb;
    data.AO         = g2.a;
    
    data.Depth      = gbufferTextures.DepthTex.Load(screenPos).r;
    
    // ワールド座標の復元
    float4 clipPos = float4(uv.x * 2.0f - 1.0f, -(uv.y * 2.0f - 1.0f), data.Depth, 1.0f);
    float4 worldPos = mul(clipPos, g_InvViewProj);
    worldPos.xyz /= worldPos.w;
    
    data.WorldPos = worldPos.xyz;
    
    return data;
}

SurfaceData BuildSurfaceData(GBufferData gbuffer)
{
    SurfaceData surface = (SurfaceData) 0;
    
    surface.N = normalize(gbuffer.Normal);
    surface.V = normalize(g_CameraPos - gbuffer.WorldPos);
    surface.R = reflect(-surface.V, surface.N);
    
    float3 f0 = float3(0.04f, 0.04f, 0.04f);
    
    surface.Ks = lerp(f0, gbuffer.Albedo, gbuffer.Metallic);
    surface.Kd = gbuffer.Albedo * (1.0f - gbuffer.Metallic);
    
    surface.NdotV = saturate(dot(surface.N, surface.V));
    
    return surface;
}

float3 CalcDirectionalLight
(
    GBufferData gbuffer,
    SurfaceData surface,
    float shadowFactor
)
{
    float3 L = normalize(-g_LightDir);
    float3 LV = L + surface.V;
    float3 H = (length(LV) > 0.0001f) ? normalize(LV) : float3(0.0f, 1.0f, 0.0f);
    
    // 内積
    float actualNdotL = saturate(dot(surface.N, L));
    
    float NdotL = max(actualNdotL, 0.001f);
    float NdotH = max(dot(surface.N, H), 0.001f);
    
    // ライティング計算
    float3 diffuse = ComputeLambert(surface.Kd);
    
    float3 specular = ComputeGGX(surface.Ks, gbuffer.Roughness, NdotH, max(surface.NdotV, 0.05f), NdotL);
    
    specular = min(specular, 0.5f);
    
    // 平行光
    float3 directLighting = (diffuse + specular) * g_LightColor * g_LightIntensity * actualNdotL * shadowFactor;
    
    if (any(isnan(directLighting)))
    {
        directLighting = float3(0.0f, 0.0f, 0.0f);
    }
    
    return directLighting;
}

float3 CalcIBL
(
    GBufferData gbuffer,
    SurfaceData surface,
    int3 screenPos
)
{
     // IBLテクスチャを取り出す
    TextureCube texIBL = ResourceDescriptorHeap[g_IBLTextureIdx];
    
    // ラフネスに応じたミップレベルを計算
    const float MAX_REFLECTION_LOD = 9.0f;
    float       mipLevel = gbuffer.Roughness * MAX_REFLECTION_LOD;
    
    // IBLをサンプリング
    float3 prefilteredColor = texIBL.SampleLevel(g_LinerClampSampler, surface.R, mipLevel).rgb;
    prefilteredColor *= g_IBLIntensity;
    
    // レイトレ反射のブレンド
    Texture2D texRayReflect   = ResourceDescriptorHeap[g_RayReflectIdx];
    float3    rayReflectColor = texRayReflect.Load(screenPos).rgb;
    float     distToCam       = length(g_CameraPos - gbuffer.WorldPos);
    float     distanceMask    = 1.0f - saturate((distToCam - 200.0f) / (250.0f - 200.0f));
    
    // 粗さによるスムーズフェードマスク
    float roughnessMask = 1.0f - saturate((gbuffer.Roughness - 0.2f) / (0.4f - 0.2f));
    
    // 最終的なブレンド率
    float rtBlendRate = distanceMask * roughnessMask;
    
    prefilteredColor = lerp(prefilteredColor, rayReflectColor, rtBlendRate);
    
    // 間接光のフレネル計算
    float  maxReflectance = 1.0f - gbuffer.Roughness;
    float3 F_indirect     = surface.Ks + (max(float3(maxReflectance, maxReflectance, maxReflectance), surface.Ks) - surface.Ks) * pow(1.0f - saturate(surface.NdotV), 5.0f);
    
    // IBLによる反射成分の決定
    float3 indirectSpecular = prefilteredColor * F_indirect * gbuffer.AO;
    float3 kD_indirect      = (float3(1.0f, 1.0f, 1.0f) - F_indirect) * (1.0f - gbuffer.Metallic);
    
    // 間接光成分
    float3 indirectDiffuse = kD_indirect * gbuffer.Albedo * g_AmbientColor * gbuffer.AO;

    return indirectDiffuse + indirectSpecular;
}

float CalcPointAttenuation(float distance, float range)
{
    float att = saturate(1.0f - distance / range);
    return att * att;
}
float3 CalcPointLight
(
    PointLight light,
    GBufferData gbuffer,
    SurfaceData surface,
    float shadow
)
{
    float3 toLight = light.Pos - gbuffer.WorldPos;
    
    float dist = length(toLight);
    
    if (dist >= light.Range)
        return 0;
    
    float3 L = toLight / dist;
    
    float3 LV = L + surface.V;
    float3 H = normalize(LV);
    
    float actualNdotL = saturate(dot(surface.N, L));
    
    if (actualNdotL <= 0)
        return 0;

    float NdotL = max(actualNdotL, 0.001f);
    float NdotH = max(dot(surface.N, H), 0.001f);
    
    float3 diffuse = ComputeLambert(surface.Kd);
    
    float3 specular = ComputeGGX(surface.Ks, gbuffer.Roughness, NdotH, max(surface.NdotV, 0.05f), NdotL);
    
    float attenuation = CalcPointAttenuation(dist, light.Range);
    
    return (diffuse + specular) * light.Color * light.Intensity * attenuation * actualNdotL * shadow;
}

float3 CalcSpotLight
(
    SpotLight light,
    GBufferData gbuffer,
    SurfaceData surface,
    float shadow
)
{
    float3 toLight = light.Pos - gbuffer.WorldPos;
    
    float dist = length(toLight);
    if (dist >= light.Range)
        return 0;
    
    float3 L = toLight / dist;
    
    // スポットライトの方向判定
    float spot = dot(-L, normalize(light.Dir));
    
    if (spot < cos(light.Angle))
        return 0.0f;
    
    float outerCos = cos(light.Angle);
    float innerCos = cos(light.Angle * 0.8f);
    
    if(spot < outerCos)
        return 0.0f;
    
    float spotFactor = smoothstep(outerCos, innerCos, spot);
    
    float3 H = normalize(L + surface.V);
    
    float actualNdotL = saturate(dot(surface.N, L));
    
    if (actualNdotL <= 0)
        return 0;
    
    float NdotL = max(actualNdotL, 0.001f);
    float NdotH = max(dot(surface.N, H), 0.001f);
    
    float3 diffuse = ComputeLambert(surface.Kd);
    
    float3 specular = ComputeGGX(surface.Ks, gbuffer.Roughness, NdotH, max(surface.NdotV, 0.05f), NdotL);
    
    float attenuation = CalcPointAttenuation(dist, light.Range);

    // 中央ほど明るく
    attenuation *= spotFactor;
    
    return (diffuse + specular) * light.Color * light.Intensity * attenuation * actualNdotL * shadow;
}

float3 CalcCapsuleLight
(
    CapsuleLight light,
    GBufferData gbuffer,
    SurfaceData surface,
    float shadow
)
{
    float3 AB = light.End - light.Start;
    
    float t = dot(gbuffer.WorldPos - light.Start, AB) / dot(AB, AB);
    
    t = saturate(t);
    
    float3 closest = light.Start + AB * t;
    
    float3 dir = normalize(gbuffer.WorldPos - closest);
    float3 lightSurface = closest + dir * light.Radius;
    
    float3 toLight = lightSurface - gbuffer.WorldPos;
    
    float dist = length(toLight);
    
    if (dist >= light.Range)
        return 0.0f;
    
    float3 L = toLight / dist;
    
    float3 H = normalize(L + surface.V);
    
    float actualNdotL = saturate(dot(surface.N, L));
    
    if (actualNdotL <= 0)
        return 0;
    
    float NdotL = max(actualNdotL, 0.001f);
    float NdotH = max(dot(surface.N, H), 0.001f);
    
    float3 diffuse = ComputeLambert(surface.Kd);
    
    float3 specular = ComputeGGX(surface.Ks, gbuffer.Roughness, NdotH, max(surface.NdotV, 0.05f), NdotL);
    
    float attecuation = CalcPointAttenuation(dist, light.Range);
    
    return (diffuse + specular) * light.Color * light.Intensity * attecuation * actualNdotL * shadow;
}

float TraceShadow
(
    float3 origin,
    float3 direction,
    float  maxDistance
)
{
    RayDesc ray;
    ray.Origin      = origin;
    ray.Direction   = normalize(direction);
    ray.TMin        = 0.01f;
    ray.TMax        = maxDistance;
    
    ShadowPayload payload;
    payload.isHit = false;
    
    uint rayFlags = RAY_FLAG_ACCEPT_FIRST_HIT_AND_END_SEARCH;
    
    TraceRay(SceneTLAS, rayFlags, 0xFF, 0, 1, 0, ray, payload);
    
    return payload.isHit ? 0.0f : 1.0f;
}

float TraceDirectionalShadow(float3 worldPos,float3 normal)
{
    return TraceShadow(worldPos + normal * 0.2f, -g_LightDir, 1000.0f);
}

float TracePointLightShadow(PointLight light,float3 worldPos,float3 normal)
{
    float3 toLight = light.Pos - worldPos;

    float dist = length(toLight);
    
    // ライト範囲外なら無視
    if(dist > light.Range)
        return 1.0f;
    
    return TraceShadow(worldPos + normal * 0.2f, toLight, dist);
}

float TraceSpotLightShadow(SpotLight light,float3 worldPos,float3 normal)
{
    float3 toLight = light.Pos - worldPos;
    
    float3 L = normalize(toLight);
    
    float spot = dot(-L, normalize(light.Dir));
    
    // ライト範囲外なら無視
    if(spot < cos(light.Angle))
        return 0.0f;
    
    return TraceShadow(worldPos + normal * 0.2f, toLight, length(toLight));
}

// ライト線分上の一番近い点を求める
float3 ClosestPointOnSegment(float3 pos,float3 start,float3 end)
{
    float3 ab = end - start;
    
    float len2 = dot(ab, ab);
    if(len2 < 1e-6f)
        return start;
    
    float  t  = saturate(dot(pos - start, ab) / len2);
    
    return start + ab * t;
}

float TraceCapsuleLightShadow(CapsuleLight light,float3 worldPos,float3 normal)
{
    float3 closest = ClosestPointOnSegment(worldPos, light.Start, light.End);
    float3 dir = normalize(worldPos - closest);
    
    float3 lightSurface = closest + dir * light.Radius;
    
    float3 toLight = lightSurface - worldPos;
    
    float dist = length(toLight);
    
    if (dist > light.Range)
        return 1.0f;
    
    return TraceShadow(worldPos + normal * 0.2f, toLight, length(toLight));
}

[shader("raygeneration")]
void MiniRayGen()
{
    // ピクセル座標取得
    uint2  pixelCoord = DispatchRaysIndex().xy;
    float2 resolution = DispatchRaysDimensions().xy;
    
    // テクスチャを取得
    Texture2D<float>    depthTex       = ResourceDescriptorHeap[g_DepthTextureIdx];
    Texture2D<float4>   normalTex      = ResourceDescriptorHeap[g_NormalTextureIdx];
    RWTexture2D<float4> lightingOutput = ResourceDescriptorHeap[g_LightingOutputIdx];

    // 深度値取得
    float depth = depthTex[pixelCoord];
    if(depth >= 1.0f)
    {
        lightingOutput[pixelCoord] = float4(0.0f, 0.0f, 0.0f, 1.0f);
        return;
    }
    
    // ワールド座標復元
    float2 uv = (pixelCoord + 0.5f) / resolution;
    float4 clipPos = float4(uv * 2.0f - 1.0f, depth, 1.0f);
    clipPos.y = -clipPos.y;
    
    float4 worldPos = mul(clipPos, g_InvViewProj);
    worldPos.xyz = worldPos.xyz / worldPos.w;
    
    // カメラから遠ければリターン
    float distanceToCamera = length(worldPos.xyz - g_CameraPos);
    
    if(distanceToCamera > 50.0f)
    {
        lightingOutput[pixelCoord] = float4(-1.0f,-1.0f,-1.0f,-1.0f);
        return;
    }
    
    GBufferTextures gbufferTextures = GetGBufferTextures();
    
    GBufferData gbuffer = LoadGBuffer(gbufferTextures, int3(pixelCoord, 0), uv);
    
    SurfaceData surface = BuildSurfaceData(gbuffer);
    
    // 法線を取得
    float3 normal = normalTex[pixelCoord].xyz;
    
    RayDesc ray;
    ray.Origin = worldPos.xyz + normal * 0.05f;
    ray.Direction = normalize(-g_LightDir);
    ray.TMin = 0.01f;
    ray.TMax = 1000.0f;
    
    ShadowPayload payload;
    payload.isHit = true;
    
    uint rayFlags = RAY_FLAG_ACCEPT_FIRST_HIT_AND_END_SEARCH | RAY_FLAG_SKIP_CLOSEST_HIT_SHADER;
    
    // レイ発射
    TraceRay(SceneTLAS, rayFlags, 0xFF, 0, 1, 0, ray, payload);
    
    float shadow = payload.isHit ? 0.0f : 1.0f;

    float3 lighting = 0;
    
    // Directional
    lighting += CalcDirectionalLight(gbuffer, surface, shadow);
    
    // IBL
    lighting += CalcIBL(gbuffer, surface, int3(pixelCoord, 0));
    
    // Point
    for (uint pointCount = 0; pointCount < g_PointLightCount; pointCount++)
    {
        if (g_PointLights[pointCount].Enabled == 0)
            continue;
        
        float3 toLight = g_PointLights[pointCount].Pos - worldPos.xyz;
        float dist = length(toLight);
        
        if (dist >= g_PointLights[pointCount].Range)
            continue;
        
        float3 L = toLight / dist;
        
        float NdotL = dot(normal, L);
        
        if (NdotL <= 0)
            continue;
        
        shadow = TracePointLightShadow(g_PointLights[pointCount], worldPos.xyz, normal);
        
        lighting += CalcPointLight(g_PointLights[pointCount], gbuffer, surface, shadow);
    }
    
    // Spot
    for (uint spotCount = 0; spotCount < g_SpotLightCount; spotCount++)
    {
        if (g_SpotLights[spotCount].Enabled == 0)
            continue;
        
        shadow = TraceSpotLightShadow(g_SpotLights[spotCount], worldPos.xyz, normal);
        
        lighting += CalcSpotLight(g_SpotLights[spotCount], gbuffer, surface, shadow);
    }
    
    // Capsule
    for (uint capsuleCount = 0; capsuleCount < g_CapsuleLightCount; capsuleCount++)
    {
        if (g_CapsuleLights[capsuleCount].Enabled == 0)
            continue;
        
        float3 closest = ClosestPointOnSegment(worldPos.xyz, g_CapsuleLights[capsuleCount].Start, g_CapsuleLights[capsuleCount].End);
        
        float3 dir = normalize(worldPos.xyz - closest);
        float3 lightSurface = closest + dir * g_CapsuleLights[capsuleCount].Radius;
        
        float3 toLight = lightSurface - worldPos.xyz;
        float dist = length(toLight);
        
        if (dist >= g_CapsuleLights[capsuleCount].Range)
            continue;
        
        float3 L = toLight / dist;
        
        if (dot(normal, L) <= 0.0f)
            continue;
        
        shadow = TraceCapsuleLightShadow(g_CapsuleLights[capsuleCount], worldPos.xyz, normal);
        
        lighting += CalcCapsuleLight(g_CapsuleLights[capsuleCount], gbuffer, surface, shadow);
    }
    
    lightingOutput[pixelCoord] = float4(lighting, 1);
}

[shader("closesthit")]
void MiniClosestHit(inout ShadowPayload payload, in BuiltInTriangleIntersectionAttributes attribs)
{
    payload.isHit = true;
}

[shader("miss")]
void MiniMiss(inout ShadowPayload payload)
{
    payload.isHit = false;
}