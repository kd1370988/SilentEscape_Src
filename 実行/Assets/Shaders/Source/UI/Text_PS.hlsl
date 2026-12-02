SamplerState g_Sampler : register(s0);

struct PSInput
{
    float4 Position : SV_POSITION;
    float2 UV : TEXCOORD0;
    float4 Color : COLOR;
    nointerpolation uint textureIndex : TEXINDEX;
};

float4 main(PSInput input) : SV_TARGET
{
    Texture2D tex = ResourceDescriptorHeap[input.textureIndex];
    
    float4 texColor = tex.Sample(g_Sampler, input.UV);
    
    float4 finalColor = texColor * input.Color;
    
    clip(finalColor.a - 0.001f);
    
	return finalColor;
}