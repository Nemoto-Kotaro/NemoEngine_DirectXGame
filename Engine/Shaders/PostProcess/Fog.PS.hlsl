#include "PostEffect.hlsli"

cbuffer ShaderParameters : register(b0) {
    float3 fogColor;
    float startDistance;
    float endDistance;
    float strength;
};

float4 main(float4 position : SV_Position, float2 uv : TEXCOORD0) : SV_Target0 {
    float4 color = source.Sample(linearClamp, uv);
    float amount = saturate((GetViewDepth(uv) - startDistance) / max(endDistance - startDistance, 0.0001f)) * saturate(strength);
    return float4(lerp(color.rgb, fogColor, amount), color.a);
}
