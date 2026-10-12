Texture2D<float4> scene3D : register(t0);
Texture2D<float4> scene2D : register(t1);
SamplerState linearClamp : register(s0);

float4 main(float4 position : SV_Position, float2 uv : TEXCOORD0) : SV_Target0 {
    float4 baseColor = scene3D.Sample(linearClamp, uv);
    float4 overlay = scene2D.Sample(linearClamp, uv);
    return float4(overlay.rgb + baseColor.rgb * (1.0f - overlay.a), 1.0f);
}
