struct VSInput
{
    float2 Pos   : POSITION;
    float2 UV    : TEXCOORED0;
    float4 Color : COLOR;
};

struct PSInput
{
    float4 Position : SV_POSITION;
    float2 UV       : TEXCOORD0;
    float4 Color    : COLOR;
};

cbuffer CbUIConfig : register(b0)
{
    float4x4 Projection;
}

PSInput main( VSInput input )
{
    PSInput output;
    
    output.Position = mul(float4(input.Pos, 0.0f, 1.0f), Projection);
    output.UV       = input.UV;
    output.Color    = input.Color;

	return output;
}