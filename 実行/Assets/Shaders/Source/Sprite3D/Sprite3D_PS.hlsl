struct PSInput
{
    float4 Position : SV_POSITION;
    float2 UV       : TEXCOORD0;
    float4 Color    : COLOR;
    nointerpolation uint TextureIdx : TEXINDEX;
};

SamplerState g_Sampler : register(s0);

float4 main(PSInput input) : SV_TARGET
{
    Texture2D texture  = ResourceDescriptorHeap[input.TextureIdx];
    float4    texColor = texture.Sample(g_Sampler, input.UV);
    
    return texColor * input.Color;
}