cbuffer CbUIConfig : register(b0)
{
    row_major matrix g_OrthoMatrix;
}

struct VSInput
{
    float2 pos          : POSITION;
    float2 uv           : TEXCOORD;
    float4 color        : COLOR;
    uint   textureIndex : TEXINDEX;
};

struct VSOutput
{
    float4 pos      : SV_POSITION;
    float2 uv       : TEXCOORD;
    float4 color    : COLOR;
    nointerpolation uint textureIndex : TEXINDEX;
};

VSOutput main(VSInput input)
{
    VSOutput output = (VSOutput) 0;
    
    float4 localPos = float4(input.pos, 0.0f, 1.0f);
    
    output.pos = mul(localPos,g_OrthoMatrix);
    
    output.uv           = input.uv;
    output.color        = input.color;
    output.textureIndex = input.textureIndex;

    return output;
}