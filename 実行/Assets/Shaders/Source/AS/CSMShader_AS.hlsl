#define AS_GROUP_SIZE 32

struct MeshletBounds
{
    float3 Center;
    float  Radius;
    float3 ConeApex;
    float  ConeCutoff;
    float3 ConeAxis;
    float  padding;
};

cbuffer CbCascadeShadow : register(b0)
{
    row_major float4x4 LightViewProj[3];
    float4 LightFrustumPlanes[3][6];
};

cbuffer CbMesh : register(b1)
{
    row_major float4x4 World;
    
    uint MeshletIndex;
    uint VertexIndex;
    uint UniqueIndex;
    uint PrimitiveIndex;
    uint IsSkinned;
    
    uint BoundsIndex; 
    uint MeshletCount_SubMesh; 
};

cbuffer CbShadowConfig : register(b2)
{
    uint g_CascadeIndex;
}

cbuffer CbSubMeshConfig : register(b3)
{
    uint g_StartMeshletIndex;
}

struct AmplicationPayload
{
    uint MeshletIndices[AS_GROUP_SIZE];
};

groupshared uint s_VisibleCount;
groupshared AmplicationPayload s_Payload;

bool IsSphereInFrustum(float3 center,float radius,float4 planes[6])
{
    for (int i = 0; i < 6; ++i)
    {
        if(dot(planes[i].xyz,center) + planes[i].w < -radius)
        {
            return false;
        }
    }
    return true;
}

[numthreads(AS_GROUP_SIZE, 1, 1)]
void main( uint gtid : SV_GroupThreadID,uint gid : SV_GroupID)
{
    if (gtid == 0)
    {
        s_VisibleCount = 0;
    }
    GroupMemoryBarrierWithGroupSync();
    
    // このグループが担当する全体のメッシュレットインデックス
    uint localMeshletIdx = (gid * AS_GROUP_SIZE) + gtid;
    
    // メッシュレットを超えていないかチェック
    bool isVisible          = false;
    uint actualMeshletIdx   = 0;
    
    if(localMeshletIdx < MeshletCount_SubMesh)
    {
        actualMeshletIdx = g_StartMeshletIndex + localMeshletIdx;
        
        if(IsSkinned == 1)
        {
            isVisible = true;
        }
        else
        {
            StructuredBuffer<MeshletBounds> g_Bounds = ResourceDescriptorHeap[BoundsIndex];
            MeshletBounds bounds = g_Bounds[actualMeshletIdx];
        
            float3 worldCenter = mul(float4(bounds.Center, 1.0f), World).xyz;
        
            float scaleX        = length(World[0].xyz);
            float scaleY        = length(World[1].xyz);
            float scaleZ        = length(World[2].xyz);
            float maxScale      = max(scaleX, max(scaleY, scaleZ));
            float worldRadius   = bounds.Radius * maxScale;
        
            isVisible = IsSphereInFrustum(worldCenter, worldRadius, LightFrustumPlanes[g_CascadeIndex]);
        }
    }
   
    if(isVisible)
    {
        uint appendIdx;
        InterlockedAdd(s_VisibleCount, 1, appendIdx);
        s_Payload.MeshletIndices[appendIdx] = actualMeshletIdx;
    }
    
    GroupMemoryBarrierWithGroupSync();
    
    DispatchMesh(s_VisibleCount, 1, 1, s_Payload);
}