struct PSInput
{
    float4 Position : SV_POSITION;
};

cbuffer OutlineConfig : register(b4)
{
    uint OutlineMaskIndex;
}

float4 main(PSInput input) : SV_TARGET
{
    uint2 pixelPos = uint2(input.Position.xy);

    Texture2D mask = ResourceDescriptorHeap[OutlineMaskIndex];
   
    float maskValue = mask.Load(int3(pixelPos, 0)).r;
    
    if(maskValue > 0.5f)
    {
        discard;
    }

	return float4(1.0f, 1.0f, 1.0f, 1.0f);
}