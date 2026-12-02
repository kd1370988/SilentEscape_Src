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
    float2 TexCoord : TEXCOORD0;
    float3 T : TEXCOORD1;
    float3 B : TEXCOORD2;
    float3 N : TEXCOORD3;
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
    
    uint IsOutlineTarget;
};

#define MAX_VERTICES 64
#define MAX_PRIMITIVES 128

#define AS_GROUP_SIZE 32
struct AmplicationPayload
{
    uint MeshletIndices[AS_GROUP_SIZE];
};

[outputtopology("triangle")]
[numthreads(MAX_VERTICES,1,1)]
void main(
    uint gtid : SV_GroupThreadID,
    uint gid : SV_GroupID,
    in payload AmplicationPayload p,
    out indices uint3 triangles[MAX_PRIMITIVES],
    out vertices PSInput verts[MAX_VERTICES]
)
{
    StructuredBuffer<Meshlet>    g_Meshlets         = ResourceDescriptorHeap[MeshletIndex];
    StructuredBuffer<uint>       g_UniqueVertIdxs   = ResourceDescriptorHeap[UniqueIndex];
    StructuredBuffer<uint>       g_PackedTriangles  = ResourceDescriptorHeap[PrimitiveIndex];
    
    uint actualMehletIndex = p.MeshletIndices[gid];
    
    Meshlet meshlet = g_Meshlets[actualMehletIndex];
    
    SetMeshOutputCounts(meshlet.VertexCount, meshlet.PrimitiveCount);
    
    if (gtid < meshlet.VertexCount)
    {
        uint vIndex = g_UniqueVertIdxs[meshlet.VertexOffset + gtid];
        
        float3 localPos     = float3(0.0f,0.0f,0.0f);
        float3 localNormal  = float3(0.0f, 0.0f, 0.0f);
        float3 localTangent = float3(0.0f, 0.0f, 0.0f);
        float2 texCoord     = float2(0.0f, 0.0f);
        
        // スキニング
        if (IsSkinned == 1)
        {
            StructuredBuffer<SkinnedVertex> g_SkinnedVertices = ResourceDescriptorHeap[VertexIndex];
            SkinnedVertex                   v                 = g_SkinnedVertices[vIndex];
            
            localPos        = v.Position;
            localNormal     = v.Normal;
            localTangent    = v.Tangent.xyz;
            texCoord        = v.TexCoord;
        }
        else
        {
            StructuredBuffer<MeshVertex> g_StaticVertices = ResourceDescriptorHeap[VertexIndex];
            MeshVertex                   v                = g_StaticVertices[vIndex];
            
            localPos        = v.Position;
            localNormal     = v.Normal;
            localTangent    = v.Tangent.xyz;
            texCoord        = v.TexCoord;
        }

        PSInput output   = (PSInput) 0;
        float4  worldPos = mul(float4(localPos, 1.0f), World);
        
        output.Position = mul(worldPos, ViewProj);
        output.TexCoord = float2(texCoord.x, 1.0f - texCoord.y);
        
        float3 N = normalize(mul(localNormal,(float3x3)World));
        float3 T = normalize(mul(localTangent,(float3x3)World));
        float3 B = normalize(cross(N, T));
        
        output.T = T;
        output.B = B;
        output.N = N;
        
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