struct VSInput
{
    float4 color    : COLOR;
    float3 position : POSITION;
};

struct VSOutput
{
    float4 position : SV_POSITION;
    float3 color    : COLOR;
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

VSOutput main(VSInput input)
{
    VSOutput output;
    
    output.position = mul(float4(input.position, 1.0f), ViewProj);
    
    output.color = input.color.rgb;
    
    return output;
}