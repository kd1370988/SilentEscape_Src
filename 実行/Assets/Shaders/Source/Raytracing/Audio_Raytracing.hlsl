#include "../BRDF.hlsli"

struct AudioRayResult
{
    float3 hitPosition[8];  // 反射座標
    float  hitVolume[8];    // 到達時の音量
    float  hitDistance;
    float3 hitNormal;
    uint   isHit;
};

RaytracingAccelerationStructure SceneTLAS : register(t0);
RWStructuredBuffer<AudioRayResult> g_debugOutput : register(u0);

cbuffer RootConstants : register(b0)
{
    uint g_MaterialBaseBufferIdx;
    uint g_GeometryDataBufferIdx;
    uint g_AudioSourceBufferIdx;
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

struct AudioSourceData
{
    float3 position;
    float  volume;
    float3 direction;
    float  cosConeAngle;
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
    float  roughness;
    
    uint baseColorIndex;
    uint normalIndex;
    uint metallicRoughnessIndex;
    
    float reflectivity;
    float absorption;
    
    float _padding;
};

struct AudioPayload
{
    float   hitDistance;
    float3  hitNormal;      // 反射計算用
    float3  hitPosition[8]; // 起点用
    float   hitVolume[8];   // 音量 
    bool    isHit;          // 当たったかどうか
    
    float reflectivity;     // 反射率
    float absorption;       // 吸収率
    
    uint rayDepth;          // 現在の反射回数
    float volume;
};

[shader("raygeneration")]
void MiniRayGen()
{
    uint3 launchIndex = DispatchRaysIndex();
    uint3 launchDim   = DispatchRaysDimensions();

    // 出力バッファ用のインデックス
    uint globalIndex = launchIndex.y * launchDim.x + launchIndex.x;
    
    // 1音源のレイ計算用
    uint rayIndex       = launchIndex.x;    // この音源の中で何本目のレイか
    uint raysPerSource  = launchDim.x;      // 1音源当たりのレイの本数
    
    // 音源データの取得
    StructuredBuffer<AudioSourceData> audioSources = ResourceDescriptorHeap[g_AudioSourceBufferIdx];
    AudioSourceData                   source       = audioSources[launchIndex.y];
    
    // 音源データ
    float  cosMax       = source.cosConeAngle;
    float3 coneForward  = source.direction;
    float3 rayOrigin    = source.position;
    
    // 球面フィボナッチによるコーン内均等サンプリング
    float cosTheta  = 1.0f - ((float) rayIndex + 0.5f) / (float) raysPerSource * (1.0f - cosMax);
    float sinTheta  = sqrt(1.0f - cosTheta * cosTheta);
    float phi       = F_PI * (1.0f + sqrt(5.0f)) * (float) rayIndex;
    
    // ローカル方向
    float3 localDir = float3(sinTheta * cos(phi), cosTheta, sinTheta * sin(phi));
    
    // Y軸からconeForwardへの回転計算
    float3 up = float3(0.0f, 1.0f, 0.0f);
    float3 rayDir;
    
    if (abs(coneForward.y) > 0.999f)
    {
        rayDir = localDir * sign(coneForward.y);
    }
    else
    {
        float3 rAxis  = normalize(cross(up, coneForward));
        float  rAngle = acos(dot(up, coneForward));

        float  qSin = sin(rAngle * 0.5f);
        float  qCos = cos(rAngle * 0.5f);
        float4 q    = float4(rAxis * qSin, qCos);
        
        rayDir = localDir + 2.0f * cross(q.xyz, cross(q.xyz, localDir) + q.w * localDir);
    }
    rayDir = normalize(rayDir);
    
    // レイの設定
    RayDesc ray;
    ray.Origin      = rayOrigin;
    ray.Direction   = rayDir;
    ray.TMin        = 0.1f;
    ray.TMax        = source.volume;
    
    // 出力先初期化
    AudioPayload payload;
    payload.hitDistance     = -1;
    payload.hitNormal       = float3(0.0f, 0.0f, 0.0f);
    payload.isHit           = false;
    payload.reflectivity    = 0.0f;
    payload.absorption      = 0.0f;
    payload.rayDepth        = 0;
    payload.volume          = source.volume;
    
    [unroll]
    for (int i = 0; i < 8;++i)
    {
        payload.hitPosition[i] = float3(0.0f, 0.0f, 0.0f);
        payload.hitVolume[i]   = 0.0f;
    }
    
    // レイを射出
    TraceRay(SceneTLAS, RAY_FLAG_NONE, 0xFF, 0, 1, 0, ray, payload);
    
    // リザルトにレイの結果を保存
    AudioRayResult result;
    result.hitPosition  = payload.hitPosition;
    result.hitDistance  = payload.hitDistance;
    result.hitNormal    = payload.hitNormal;
    result.isHit        = payload.isHit;
    result.hitVolume    = payload.hitVolume;
    
    // バッファに転送
    g_debugOutput[globalIndex] = result;
}

[shader("closesthit")]
void MiniClosestHit(inout AudioPayload payload, in BuiltInTriangleIntersectionAttributes attribs)
{
    payload.hitDistance = RayTCurrent();
    payload.isHit       = true;
    
    // ヒット場所
    float3 currentHitPos = WorldRayOrigin() + WorldRayDirection() * RayTCurrent();
    
    // ヒットした場所を記録
    uint myLocalDepth                 = payload.rayDepth;
    payload.hitPosition[myLocalDepth] = currentHitPos;
    
    // ヒットしたときの音量を記録
    payload.hitVolume[myLocalDepth] = payload.volume;
    
    // インスタンス番号
    uint instanceID = InstanceID();

    // ジオメトリデータ取得
    StructuredBuffer<RaytracingGeometryData> geoDataBuffer  = ResourceDescriptorHeap[g_GeometryDataBufferIdx];
    RaytracingGeometryData                   geoData        = geoDataBuffer[instanceID];
    
    // マテリアルデータ取得
    StructuredBuffer<MaterialData>  materials = ResourceDescriptorHeap[g_MaterialBaseBufferIdx];
    MaterialData                    mat       = materials[geoData.materialIndex];
    
    // 反射率・吸収率
    payload.reflectivity = mat.reflectivity;
    payload.absorption   = mat.absorption;
    
    // マテリアルの反射率を使って音量を減衰させる
    payload.volume *= mat.reflectivity;
    
    // 頂点バッファ・インデックスバッファ
    StructuredBuffer<MeshVertex> vertices = ResourceDescriptorHeap[geoData.vertexBufferIndex];
    StructuredBuffer<uint>       indices  = ResourceDescriptorHeap[geoData.indexBufferIndex];
    
    // インデックスのオフセットを計算
    uint indexOffset = geoData.indexStart + PrimitiveIndex() * 3;
    
    // 3つの頂点のインデックスバッファを取得
    uint i0 = indices[indexOffset + 0] + geoData.vertexOffset;
    uint i1 = indices[indexOffset + 1] + geoData.vertexOffset;
    uint i2 = indices[indexOffset + 2] + geoData.vertexOffset;
    
    // ３つの頂点の頂点バッファを取得
    MeshVertex v0 = vertices[i0];
    MeshVertex v1 = vertices[i1];
    MeshVertex v2 = vertices[i2];
    
    float3 e0              = v1.Position - v0.Position;
    float3 e1              = v2.Position - v0.Position;
    float3 faceLocalNormal = normalize(cross(e0, e1)); // 面の向き
    
    // ワールド空間の法線に変換
    float3 worldN = normalize(mul(faceLocalNormal,(float3x3)ObjectToWorld3x4()));
    
    if (dot(worldN, WorldRayDirection()) > 0.0f)
    {
        worldN = -worldN;
    }
    
    float2 uv0 = v0.TexCoord;
    float2 uv1 = v1.TexCoord;
    float2 uv2 = v2.TexCoord;
    
    // 重心座標系の計算
    float3 barycentrics = float3(
        1.0f - attribs.barycentrics.x - attribs.barycentrics.y,
        attribs.barycentrics.x,
        attribs.barycentrics.y);
   
    // 三頂点法線をブレンドして、衝突地点のローカル法線を計算
    float2 UV           = uv0 * barycentrics.x + uv1 * barycentrics.y + uv2 * barycentrics.z;
    float3 localNormal  = v0.Normal * barycentrics.x + v1.Normal * barycentrics.y + v2.Normal * barycentrics.z;
    float4 localTangent = v0.Tangent * barycentrics.x + v1.Tangent * barycentrics.y + v2.Tangent * barycentrics.z;
    
    float3 worldT;
    if (length(localTangent.xyz) < 0.001f)
    {
        float3 up = abs(worldN.z) < 0.999f ? float3(0.0f, 0.0f, 1.0f) : float3(1.0f, 0.0f, 0.0f);
        worldT = normalize(cross(up, worldN));
    }
    else
    {
        worldT = normalize(mul(ObjectToWorld3x4(), float4(localTangent.xyz, 0.0f)));
    }

    // 従接線を計算してTBN行列作成
    float    tangentW = abs(localTangent.w) < 0.001f ? 1.0f : localTangent.w;
    float3   worldB   = normalize(cross(worldN, worldT)) * tangentW;
    float3x3 TBN      = float3x3(worldT, worldB, worldN);

    // ノーマルマップから法線をサンプリング
    Texture2D normalMap     = ResourceDescriptorHeap[mat.normalIndex];
    float3    tangentNormal = normalMap.SampleLevel(g_Sampler, UV, 0.0f).rgb;

    float3 worldNormal;
    if (length(tangentNormal) < 0.01f)
    {
        worldNormal = worldN;
    }
    else
    {
        // ノーマルをワールド変換
        tangentNormal = tangentNormal * 2.0f - 1.0f;
        worldNormal   = normalize(mul(tangentNormal, TBN));
        
        if (dot(worldNormal, worldN)<0.0f)
        {
            worldNormal = worldN;
        }
    }
   
    payload.hitNormal = worldNormal;
    
    // 反射処理
    const uint  MAX_REFLECT_COUNT  = 7;
    const float MIN_REFLECT_VOLUME = 0.01f;
    
    // 距離による減衰の強さ
    const float DISTANCE_ATTENUATION = 0.08f;
    
    if (myLocalDepth < MAX_REFLECT_COUNT && payload.volume >= MIN_REFLECT_VOLUME)
    {
        // 入射ベクトルと法線から反射ベクトル計算
        float3 reflectDir = reflect(WorldRayDirection(), worldN);
        
        // 壁から離す
        float3 rayOrigin = currentHitPos + worldN * 0.001f;
        
        // 今回のレイが進んだ距離
        float distance = RayTCurrent();
        
        // 距離に応じた減衰
        float distanceAtten = exp(-DISTANCE_ATTENUATION * distance);
        
        // 素材の吸音率を０～１に制限
        float absorption = saturate(mat.absorption);
        
        // 反射音の音量を減衰
        payload.volume *= distanceAtten;
        payload.volume *= (1.0f - absorption);
        
        payload.rayDepth = myLocalDepth + 1;
        
        if(payload.volume >= MIN_REFLECT_VOLUME)
        {
            // 次のレイを定義
            RayDesc nextRay;
            nextRay.Origin      = rayOrigin; // シャドウアクネ対策
            nextRay.Direction   = reflectDir;
            nextRay.TMin        = 0.0001f;
            nextRay.TMax        = payload.volume;
        
            TraceRay(SceneTLAS, RAY_FLAG_NONE, 0xFF, 0, 1, 0, nextRay, payload);
        }
    }
}

[shader("miss")]
void MiniMiss(inout AudioPayload payload)
{
    payload.hitPosition[payload.rayDepth] = WorldRayOrigin() + WorldRayDirection() * RayTCurrent();
    payload.hitVolume[payload.rayDepth]   = payload.volume;
}