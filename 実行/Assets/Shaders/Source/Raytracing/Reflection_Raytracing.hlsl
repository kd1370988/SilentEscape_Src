#include "../BRDF.hlsli"

struct ReflectionPayload
{
    float3 Color;
};

RaytracingAccelerationStructure SceneTLAS : register(t0);

cbuffer RootConstants : register(b0)
{
    uint g_MaterialBaseBufferIdx;
    uint g_GeometryDataBufferIdx;
    uint g_AlbedoTextureIdx;
    uint g_NormalTextureIdx;
    uint g_DepthTextureIdx;
    uint g_IBLTextureIdx;
    uint g_ReflectionOutputIdx;
}

cbuffer CbTransform : register(b1)
{
    row_major float4x4 ViewProj;
    row_major float4x4 InvViewProj;
    float3 CameraPos;
    float padding;
    float4 FrustumPlanes[6];
}

cbuffer CbDirLight : register(b2)
{
    float3 g_LightDir;
    float g_LightIntensity;
    float3 g_LightColor;
    float _padding2;
}

SamplerState g_Sampler : register(s0);

struct RaytracingGeometryData
{
    uint vertexBufferIndex;
    uint indexBufferIndex;
    uint materialIndex;
    uint indexStart;
    uint vertexOffset;
};

struct MeshVertex
{
    float3 Position;
    float3 Normal;
    float2 TexCoord;
    float4 Tangent;
    uint4  BoneIndices;
    float4 BoneWeights;
};

struct MaterialData
{
    float4 baseColor;
    float  metallic;
    float roughness;
    
    uint baseColorIndex;
    uint normalIndex;
    uint metallicRoughnessIndex;
    
    float reflectivity;
    float absorption;
    
    float _padding;
};

[shader("raygeneration")]
void ReflectionRayGen()
{
    uint2  pixelCoord = DispatchRaysIndex().xy;
    float2 resolution = DispatchRaysDimensions().xy;
    
    Texture2D<float>    depthTex         = ResourceDescriptorHeap[g_DepthTextureIdx];
    Texture2D<float4>   normalTex        = ResourceDescriptorHeap[g_NormalTextureIdx];
    Texture2D<float4>   albedoTex        = ResourceDescriptorHeap[g_AlbedoTextureIdx];
    RWTexture2D<float4> reflectionOutput = ResourceDescriptorHeap[g_ReflectionOutputIdx];
    
    // 深度による足切り
    float depth = depthTex[pixelCoord];
    if (depth >= 1.0f)
    {
        reflectionOutput[pixelCoord] = float4(0.0f, 0.0f, 0.0f, 0.0f);
        return;
    }
    
    // ラフネスによる足切り
    float roughness = albedoTex[pixelCoord].a;
    
    if(roughness > 0.4f)
    {
        reflectionOutput[pixelCoord] = float4(0.0f, 0.0f, 0.0f, 0.0f);
        return;
    }
    
    // ワールド座標復元
    float2 uv      = (pixelCoord + 0.5f) / resolution;
    float4 clipPos = float4(uv * 2.0f - 1.0f, depth, 1.0f);
    clipPos.y      = -clipPos.y;
    
    float4 worldPos = mul(clipPos, InvViewProj);
    worldPos.xyz    = worldPos.xyz / worldPos.w;
    
    // カメラからの距離による足切り
    float distToCam = length(CameraPos - worldPos.xyz);
    if (distToCam > 200.0f)
    {
        reflectionOutput[pixelCoord] = float4(0.0f, 0.0f, 0.0f, 0.0f);
        return;
    }
    
    // ここから先はレイトレで表現する
    float3 normal = normalize(normalTex[pixelCoord].xyz);
    float3 V      = normalize(CameraPos - worldPos.xyz);
    float3 R      = reflect(-V, normal);
    
    RayDesc ray;
    ray.Origin    = worldPos.xyz + normal * 0.05f;
    ray.Direction = R;
    ray.TMin      = 0.01f;
    ray.TMax      = 1000.0f;

    ReflectionPayload payload;
    payload.Color = float3(0, 0, 0);
    
    uint rayFlags = RAY_FLAG_NONE;
    
    TraceRay(SceneTLAS, rayFlags, 0xFF, 0, 1, 0, ray, payload);
    
    reflectionOutput[pixelCoord] = float4(payload.Color, 1.0f);
}

[shader("closesthit")]
void ReflectionClosestHit(inout ReflectionPayload payload, in BuiltInTriangleIntersectionAttributes attribs)
{
    // インスタンス番号
    uint instanceID = InstanceID();
    
    // インスタンス番号からデータ取得
    StructuredBuffer<RaytracingGeometryData> geoDataBuffer = ResourceDescriptorHeap[g_GeometryDataBufferIdx];
    RaytracingGeometryData                   geo           = geoDataBuffer[instanceID];
    
    // インデックスバッファと頂点バッファから３頂点を取得
    StructuredBuffer<uint>       indexBuffer  = ResourceDescriptorHeap[geo.indexBufferIndex];
    StructuredBuffer<MeshVertex> vertexBuffer = ResourceDescriptorHeap[geo.vertexBufferIndex];
    
    // プリミティブからインデックスを取得
    uint indexOffset =geo.indexStart + PrimitiveIndex() * 3;
    uint i0 = indexBuffer[indexOffset + 0] + geo.vertexOffset;
    uint i1 = indexBuffer[indexOffset + 1] + geo.vertexOffset;
    uint i2 = indexBuffer[indexOffset + 2] + geo.vertexOffset;
    
    MeshVertex v0 = vertexBuffer[i0];
    MeshVertex v1 = vertexBuffer[i1];
    MeshVertex v2 = vertexBuffer[i2];
    
    // 重心座標を使って頂点情報を補間
    float3 barycentrics = float3(1.0f - attribs.barycentrics.x - attribs.barycentrics.y, attribs.barycentrics.x, attribs.barycentrics.y);
    
    // UV座標の補間
    float2 hitUV = v0.TexCoord * barycentrics.x + v1.TexCoord * barycentrics.y + v2.TexCoord * barycentrics.z;
    
    // 法線ベクトルの補間とワールド変換
    float3 hitNormal = v0.Normal * barycentrics.x + v1.Normal * barycentrics.y + v2.Normal * barycentrics.z;
    hitNormal        = normalize(mul((float3x3) ObjectToWorld3x4(), hitNormal));
    
    // マテリアルデータの取得
    StructuredBuffer<MaterialData> matBuffer = ResourceDescriptorHeap[g_MaterialBaseBufferIdx];
    MaterialData                   mat       = matBuffer[geo.materialIndex];
    
    // baseカラーの決定
    float4            baseColor    = mat.baseColor;
    Texture2D<float4> baseColorTex = ResourceDescriptorHeap[mat.baseColorIndex];
    baseColor *= baseColorTex.SampleLevel(g_Sampler, hitUV, 0);
    
    payload.Color = baseColor.rgb;
}

[shader("miss")]
void ReflectionMiss(inout ReflectionPayload payload)
{
    float3 rayDir = WorldRayDirection();
    
    TextureCube envTex = ResourceDescriptorHeap[g_IBLTextureIdx];
    
    payload.Color = envTex.SampleLevel(g_Sampler, rayDir, 0).rgb;
}