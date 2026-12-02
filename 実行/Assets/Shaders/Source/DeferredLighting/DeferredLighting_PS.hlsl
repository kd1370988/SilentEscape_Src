#include "../BRDF.hlsli"

struct VSOutput
{
    float4 Pos : SV_POSITION;
    float2 UV : TEXCOORD0;
};

cbuffer CBCamera : register(b0)
{
    row_major float4x4 g_ViewProj;
    row_major float4x4 g_InvViewProj;
    float3 g_CameraPos;
    float _padding1;
};

cbuffer CBDirLight : register(b1)
{
    float3 g_LightDir;
    float g_LightIntensity;
    float3 g_LightColor;
    float _padding2;
};

cbuffer CBAmbient : register(b2)
{
    float3 g_AmbientColor;
    float g_IBLIntensity;
    
    float3 g_FogColor;
    float g_FogIntensity;
    float g_FogStart;
    float g_FogEnd;
};

cbuffer GBufferIndices : register(b3)
{
    uint g_AlbedoIdx;
    uint g_NormalIdx;
    uint g_EmissiveIdx;
    uint g_DepthIdx;
    uint3 g_ShadowMapIdx;
    uint g_StaticShadowMapIdx;
    uint g_RayLightingIdx;
    uint g_IBLIdx;
    uint g_RayReflectIdx;
};

cbuffer CbCascadeShadow : register(b4)
{
    row_major float4x4 g_LightViewProj[3];
    float4 LightFrustumPlanes[3][6];
}

cbuffer CbStaticShadow : register(b5)
{
    row_major float4x4 g_StaticLightViewProj;
    float4 StaticLightFrustumPlanes[6];
}

#define MAX_POINT_LIGHT 32
struct PointLight
{
    float3  Pos;
    float   Range;
    
    float3  Color;
    float   Intensity;
    
    uint Enabled;
    float3 _padding;
};
cbuffer CbPointLights : register(b6)
{
    PointLight  g_PointLights[MAX_POINT_LIGHT];
    uint        g_PointLightCount;
}

#define MAX_SPOT_LIGHT 64
struct SpotLight
{
    float3 Pos;
    float Range;
    
    float3 Dir;
    float Angle;
    
    float3 Color;
    float Intensity;
    
    uint Enabled;
    float3 _padding;
};
cbuffer CbSpotLights : register(b7)
{
    SpotLight g_SpotLights[MAX_SPOT_LIGHT];
    uint      g_SpotLightCount;
}

#define MAX_CAPSULE_LIGHT 128
struct CapsuleLight
{
    float3 Start;
    float Radius;
    
    float3 End;
    float Intensity;
    
    float3 Color;
    float Range;
    
    uint Enabled;
    float3 _padding;
};
cbuffer CbCapsuleLights : register(b8)
{
    CapsuleLight g_CapsuleLights[MAX_CAPSULE_LIGHT];
    uint         g_CapsuleLightCount;
}

SamplerState g_PointClampSampler  : register(s0);
SamplerState g_LinerClampSampler : register(s1);

// Shader内構造体
struct GBufferTextures
{
    Texture2D AlbedoTex;
    Texture2D NormalTex;
    Texture2D EmissiveTex;
    Texture2D DepthTex;
};

struct GBufferData
{
    float3 Albedo;
    float3 Normal;
    float3 Emissive;
    
    float  Roughness;
    float  Metallic;
    float  AO;
    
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

GBufferTextures GetGBufferTextures()
{
    GBufferTextures tex;
    tex.AlbedoTex   = ResourceDescriptorHeap[g_AlbedoIdx];
    tex.NormalTex   = ResourceDescriptorHeap[g_NormalIdx];
    tex.EmissiveTex = ResourceDescriptorHeap[g_EmissiveIdx];
    tex.DepthTex    = ResourceDescriptorHeap[g_DepthIdx];
    return tex;
}

GBufferData LoadGBuffer
(
    GBufferTextures gbufferTextures,
    int3 screenPos,
    float2 uv
)
{
    GBufferData data = (GBufferData)0;
    
    float4 g0 = gbufferTextures.AlbedoTex.Load(screenPos);
    float4 g1 = gbufferTextures.NormalTex.Load(screenPos);
    float4 g2 = gbufferTextures.EmissiveTex.Load(screenPos);
    
    data.Albedo     = g0.rgb;
    data.Roughness  = max(g0.a, 0.05f);

    data.Normal     = g1.rgb;
    data.Metallic   = g1.a;
    
    data.Emissive   = g2.rgb;
    data.AO         = g2.a;
    
    data.Depth      = gbufferTextures.DepthTex.Load(screenPos).r;
    
    // ワールド座標の復元
    float4 clipPos  = float4(uv.x * 2.0f - 1.0f, -(uv.y * 2.0f - 1.0f), data.Depth, 1.0f);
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

float CalculateShadow(float3 worldPos)
{
    // 動的シャドウ
    float   dynamicShadow   = 1.0f;
    uint    cascadeIdx      = 0;
    float2  shadowUV        = float2(0, 0);
    float   currentDepth    = 0.0f;
    bool    isInsideCascade = false;
    
    // 距離からカスケードを決める
    for (uint i = 0; i < 3; ++i)
    {
        float4 shadowClipPos = mul(float4(worldPos, 1.0f), g_LightViewProj[i]);
        float3 shadowNDC     = shadowClipPos.xyz / shadowClipPos.w;
        float2 uv            = shadowNDC.xy * float2(0.5f, -0.5f) + 0.5f;

        if (uv.x >= 0.0f && uv.x <= 1.0f && uv.y >= 0.0f && uv.y <= 1.0f)
        {
            cascadeIdx      = i;
            shadowUV        = uv;
            currentDepth    = shadowNDC.z;
            isInsideCascade = true;
            break;
        }
    }
    
    if (isInsideCascade)
    {
        Texture2D texShadowMap   = ResourceDescriptorHeap[g_ShadowMapIdx[cascadeIdx]];
        float     shadowMapDepth = texShadowMap.SampleLevel(g_LinerClampSampler, shadowUV, 0).r;
        float     bias           = 0.0001f;

        dynamicShadow = (currentDepth - bias > shadowMapDepth) ? 0.2f : 1.0f;
    }
    
    // 静的シャドウ
    float staticShadow = 1.0f;
    
    // 座標変換
    float4 staticClipPos = mul(float4(worldPos, 1.0f), g_StaticLightViewProj);
    float3 staticNDC     = staticClipPos.xyz / staticClipPos.w;
    float2 staticUV      = staticNDC.xy * float2(0.5f, -0.5f) + 0.5f;
    
    // シャドウの範囲内か
    if (staticUV.x >= 0.0f && staticUV.x <= 1.0f && staticUV.y >= 0.0f && staticUV.y <= 1.0f && staticNDC.z > 0.0f)
    {
        Texture2D texStaticShadowMap = ResourceDescriptorHeap[g_StaticShadowMapIdx];
        float     staticMapDepth     = texStaticShadowMap.SampleLevel(g_LinerClampSampler, staticUV, 0).r;
        float     staticBias         = 0.0005f;

        staticShadow = (staticNDC.z - staticBias > staticMapDepth) ? 0.2f : 1.0f;
    }
        
    return min(dynamicShadow, staticShadow);
}

float3 CalcDirectionalLight
(
    GBufferData gbuffer,
    SurfaceData surface,
    float shadowFactor
)
{
    float3 L  = normalize(-g_LightDir);
    float3 LV = L + surface.V;
    float3 H  = (length(LV) > 0.0001f) ? normalize(LV) : float3(0.0f, 1.0f, 0.0f);
    
    // 内積
    float actualNdotL = saturate(dot(surface.N, L));
    
    float NdotL = max(actualNdotL, 0.001f);
    float NdotH = max(dot(surface.N, H), 0.001f);
    
    // ライティング計算
    float3  diffuse     = ComputeLambert(surface.Kd);
    
    float3  specular    = ComputeGGX(surface.Ks, gbuffer.Roughness, NdotH, max(surface.NdotV,0.05f), NdotL);
    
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
    TextureCube texIBL = ResourceDescriptorHeap[g_IBLIdx];
    
    // ラフネスに応じたミップレベルを計算
    const float MAX_REFLECTION_LOD = 9.0f;
    float mipLevel = gbuffer.Roughness * MAX_REFLECTION_LOD;
    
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

float  CalcPointAttenuation(float distance,float range)
{
    float att = saturate(1.0f - distance / range);
    return att * att;
}

float3 CalcPointLight
(
    PointLight light,
    GBufferData gbuffer,
    SurfaceData surface
)
{
    float3 toLight = light.Pos - gbuffer.WorldPos;
    
    float dist = length(toLight);
    
    if(dist >= light.Range)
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
    
    return (diffuse + specular) * light.Color * light.Intensity * attenuation * actualNdotL;

}

float3 CalcSpotLight
(
    SpotLight light,
    GBufferData gbuffer,
    SurfaceData surface
)
{
    float3 toLight = light.Pos - gbuffer.WorldPos;
    
    float dist = length(toLight);
    if(dist >= light.Range)
        return 0;
    
    float3 L = toLight / dist;
    
    // スポットライトの方向判定
    float spot = dot(-L, normalize(light.Dir));
    
    if(spot < cos(light.Angle))
        return 0;
    
    float3 H = normalize(L + surface.V);
    
    float actualNdotL = saturate(dot(surface.N, L));
    
    if(actualNdotL <= 0)
        return 0;
    
    float NdotL = max(actualNdotL, 0.001f);
    float NdotH = max(dot(surface.N, H), 0.001f);
    
    float3 diffuse = ComputeLambert(surface.Kd);
    
    float3 specular = ComputeGGX(surface.Ks, gbuffer.Roughness, NdotH, max(surface.NdotV, 0.05f), NdotL);
    
    float attenuation = CalcPointAttenuation(dist, light.Range);

    // 中央ほど明るく
    attenuation *= spot;
    
    return (diffuse + specular) * light.Color * light.Intensity * attenuation * actualNdotL;
}

float3 CalcCapsuleLight
(
    CapsuleLight light,
    GBufferData gbuffer,
    SurfaceData surface
)
{
    float3 AB = light.End - light.Start;
    
    float t = dot(gbuffer.WorldPos - light.Start, AB) / dot(AB, AB);
    
    t = saturate(t);
    
    float3 closest = light.Start + AB * t;
    
    float3 toLight = closest - gbuffer.WorldPos;
    
    float dist = length(toLight);
    
    if(dist >= light.Range)
        return 0;
    
    float3 L = toLight / dist;
    
    float3 H = normalize(L + surface.V);
    
    float actualNdotL = saturate(dot(surface.N, L));
    
    if(actualNdotL <= 0)
        return 0;
    
    float NdotL = max(actualNdotL, 0.001f);
    float NdotH = max(dot(surface.N, H), 0.001f);
    
    float3 diffuse = ComputeLambert(surface.Kd);
    
    float3 specular = ComputeGGX(surface.Ks, gbuffer.Roughness, NdotH, max(surface.NdotV, 0.05f), NdotL);
    
    float attecuation = CalcPointAttenuation(dist, light.Range);
    
    return (diffuse + specular) * light.Color * light.Intensity * attecuation * actualNdotL;

}

float4 main(VSOutput input) : SV_TARGET
{
    GBufferTextures gbufferTextures = GetGBufferTextures();
    Texture2D       texRayLighting  = ResourceDescriptorHeap[g_RayLightingIdx];
    
    int3 screenPos = int3(input.Pos.xy, 0);
    
    // GBufferData読み込み
    GBufferData gbufferData = LoadGBuffer(gbufferTextures,screenPos, input.UV);
    
    // レイトレの値を読み込み
    float4 rayLightingValue = texRayLighting.Load(screenPos);
    
    // Surfaceを計算
    SurfaceData surfaceData = BuildSurfaceData(gbufferData);
    
    float3 lighting = float3(0.0f, 0.0f, 0.0f);
    
    if (rayLightingValue.a >= 0)
    {
        lighting = rayLightingValue.rgb;
    }
    else
    {
        float shadowFactor = CalculateShadow(gbufferData.WorldPos);
        lighting = CalcDirectionalLight(gbufferData, surfaceData, shadowFactor);
        
        for (uint pointCount = 0; pointCount < g_PointLightCount; pointCount++)
        {
            if (g_PointLights[pointCount].Enabled == 0)
                continue;
            
            lighting += CalcPointLight(g_PointLights[pointCount], gbufferData, surfaceData);
        }
        
        for (uint spotCount = 0; spotCount < g_SpotLightCount; spotCount++)
        {
            if (g_SpotLights[spotCount].Enabled == 0)
                continue;
            
            lighting += CalcSpotLight(g_SpotLights[spotCount], gbufferData, surfaceData);
        }
        
        for (uint capsuleCount = 0; capsuleCount < g_CapsuleLightCount; capsuleCount++)
        {
            if (g_CapsuleLights[capsuleCount].Enabled == 0)
                continue;
            
            lighting += CalcCapsuleLight(g_CapsuleLights[capsuleCount], gbufferData, surfaceData);
        }
        
        // IBLの計算
        lighting += CalcIBL(gbufferData, surfaceData, screenPos);
    }
    
    // 最終色
    float3 finalColor = lighting + gbufferData.Emissive;
    
    float distanceToCamera = length(gbufferData.WorldPos - g_CameraPos);
    
    float fogFactor = saturate((distanceToCamera - g_FogStart) / (g_FogEnd - g_FogStart));
    
    finalColor = lerp(finalColor, g_FogColor, fogFactor);
    
    return float4(finalColor, 1.0f);
}