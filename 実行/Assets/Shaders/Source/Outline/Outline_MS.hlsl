struct Meshlet
{
    uint VertexOffset;
    uint VertexCount;
    uint PrimitiveOffset;
    uint PrimitiveCount;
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

struct SkinnedVertex
{
    float3 Position;
    float3 Normal;
    float2 TexCoord;
    float4 Tangent;
};

struct PSInput
{
    float4 Position : SV_POSITION;
};

cbuffer CbTransform : register(b0)
{
    row_major float4x4 ViewProj;
    row_major float4x4 InvViewProjMat;

    float3 CameraPos;
    float padding;

    float4 FrustumPlanes[6];

    float3 CameraRight;
    float padding2;

    float3 CameraUp;
    float padding3;
}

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

cbuffer CbOutline : register(b2)
{
    float OutlineWidth;
}

cbuffer CbSubMeshConfig : register(b3)
{
    uint g_StartMeshletIndex;
}

#define MAX_VERTICES 64
#define MAX_PRIMITIVES 128

[outputtopology("triangle")]
[numthreads(MAX_VERTICES,1,1)]
void main(
    uint gtid : SV_GroupThreadID,
    uint gid : SV_GroupID,
    out indices uint3 triangles[MAX_PRIMITIVES],
    out vertices PSInput verts[MAX_VERTICES]
)
{
    StructuredBuffer<Meshlet>    g_Meshlets         = ResourceDescriptorHeap[MeshletIndex];
    StructuredBuffer<uint>       g_UniqueVertIdxs   = ResourceDescriptorHeap[UniqueIndex];
    StructuredBuffer<uint>       g_PackedTriangles  = ResourceDescriptorHeap[PrimitiveIndex];
    
    uint actualMeshletIndex = g_StartMeshletIndex + gid;
    
    Meshlet meshlet = g_Meshlets[actualMeshletIndex];
    
    SetMeshOutputCounts(meshlet.VertexCount, meshlet.PrimitiveCount);
    
    if (gtid < meshlet.VertexCount)
    {
        uint vIndex = g_UniqueVertIdxs[meshlet.VertexOffset + gtid];
        
        float3 localPos     = float3(0.0f,0.0f,0.0f);
        float3 localNormal  = float3(0.0f, 0.0f, 0.0f);
        
        // スキニング
        if (IsSkinned == 1)
        {
            StructuredBuffer<SkinnedVertex> g_SkinnedVertices = ResourceDescriptorHeap[VertexIndex];
            SkinnedVertex                   v                 = g_SkinnedVertices[vIndex];
            
            localPos        = v.Position;
            localNormal     = v.Normal;
        }
        else
        {
            StructuredBuffer<MeshVertex> g_StaticVertices = ResourceDescriptorHeap[VertexIndex];
            MeshVertex                   v                = g_StaticVertices[vIndex];
            
            localPos        = v.Position;
            localNormal     = v.Normal;
        }

        float4 worldPos     = mul(float4(localPos, 1.0f), World);
        float3 worldNormal  = normalize(mul(localNormal, (float3x3) World));

        // アウトライン用に膨らませる
        worldPos.xyz += worldNormal * OutlineWidth;

        PSInput output = (PSInput) 0;
        
        output.Position = mul(worldPos, ViewProj);
        
        verts[gtid] = output;
    }

    for (uint i = gtid; i < meshlet.PrimitiveCount;i+= MAX_VERTICES)
    {
        uint packedIndices = g_PackedTriangles[meshlet.PrimitiveOffset + i];
        
        uint3 primIndices;
        primIndices.x = packedIndices & 0x3FF;
        primIndices.y = (packedIndices >> 10) & 0x3FF;
        primIndices.z = (packedIndices >> 20) & 0x3FF;
        
        triangles[i] = primIndices;
    }
}