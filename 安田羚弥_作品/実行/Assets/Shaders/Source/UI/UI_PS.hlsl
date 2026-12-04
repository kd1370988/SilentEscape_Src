SamplerState g_Sampler : register(s0);

struct PSInput
{
    float4 pos : SV_POSITION;
    float2 uv : TEXCOORD;
    float4 color : COLOR;
    nointerpolation uint textureIndex : TEXINDEX;
};

float4 main(PSInput input) : SV_TARGET
{
    Texture2D tex = ResourceDescriptorHeap[input.textureIndex];
    
    float4 texColor = tex.Sample(g_Sampler, input.uv);
    
    float4 finalColor = texColor * input.color;
    
    clip(finalColor.a - 0.001f);
    
    return finalColor;
}