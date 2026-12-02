struct VSInput
{
    float3  Position    : POSITION;
    float2  Size        : SIZE;
    float4  Color       : COLOR;
    uint    TextureIdx  : TEXINDEX;
};

struct VSOutput
{
    float4 Position : SV_POSITION;
    float2 UV       : TEXCOORD0;
    float4 Color    : COLOR;
    nointerpolation uint TextureIdx : TEXINDEX;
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

// 1スプライトにつき6頂点
static const float2 Corners[6] =
{
    float2(-0.5f, -0.5f),
    float2(0.5f, -0.5f),
    float2(0.5f, 0.5f),

    float2(-0.5f, -0.5f),
    float2(0.5f, 0.5f),
    float2(-0.5f, 0.5f)
};

static const float2 UVs[6] =
{
    float2(0.0f, 1.0f),
    float2(1.0f, 1.0f),
    float2(1.0f, 0.0f),

    float2(0.0f, 1.0f),
    float2(1.0f, 0.0f),
    float2(0.0f, 0.0f)
};

VSOutput main( VSInput input ,uint vertexID : SV_VertexID)
{
    VSOutput output;
    
    // スプライト内の頂点番号
    uint localVertexID = vertexID % 6;
    
    float2 corner = Corners[localVertexID];
    
    // 中心位置から四隅のワールド座標を計算
    float2 offset = corner * input.Size;
    
    float3 worldPosition = input.Position 
                         + CameraRight * (corner.x * input.Size.x)
                         + CameraUp    * (corner.y * input.Size.y);
    
    output.Position     = mul(float4(worldPosition, 1.0f), ViewProj);
    output.UV           = UVs[localVertexID];
    output.Color        = input.Color;
    output.TextureIdx   = input.TextureIdx;
    
    return output;
}
