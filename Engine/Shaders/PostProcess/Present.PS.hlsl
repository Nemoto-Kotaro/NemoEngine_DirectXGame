Texture2D<float4> sourceImage : register(t0);
SamplerState linearClamp : register(s0);

float4 main(float4 position : SV_Position, float2 uv : TEXCOORD0) : SV_Target0 {
    return sourceImage.Sample(linearClamp, uv);
}
