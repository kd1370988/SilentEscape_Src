struct VSOutPut
{
    float4 Pos : SV_POSITION;
    float2 UV : TEXCOORD0;
};

cbuffer BloomData : register(b0)
{
    float TexelX;
    float TexelY;
    float Horizontal;
    float Vertical;
}

cbuffer TextureIndices : register(b1)
{
    uint BloomBrightIndex;
    uint Padding0;
}

SamplerState g_LinearClamp : register(s0);

static const float Weights[5] =
{
    0.18f,
    0.15f,
    0.12f,
    0.09f,
    0.05f
};

float4 main(VSOutPut input) : SV_TARGET
{
    Texture2D texture = ResourceDescriptorHeap[BloomBrightIndex];
    
    float3 color = 0.0f;
    
    for (int i = -4; i <= 4; ++i)
    {
        float weight = Weights[abs(i)];
        
        float2 offset = float2(i * TexelX * Horizontal, i * TexelY * Vertical);
        
        color += texture.Sample(g_LinearClamp, input.UV + offset).rgb * weight;
    }
    
    return float4(color, 1.0f);
}