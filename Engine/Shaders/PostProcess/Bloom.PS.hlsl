#include "PostEffect.hlsli"

cbuffer ShaderParameters : register(b0) {
    float threshold;
    float intensity;
    float radius;
    float padding;
};

float3 SampleBright(float2 uv) {
    float3 color = source.Sample(linearClamp, uv).rgb;
    float brightness = max(color.r, max(color.g, color.b));
    float weight = saturate((brightness - threshold) / max(1.0f - threshold, 0.001f));
    return color * weight;
}

float4 main(float4 position : SV_Position, float2 uv : TEXCOORD0) : SV_Target0 {
    uint width, height;
    source.GetDimensions(width, height);
    float2 offset = radius / float2(width, height);
    float3 glow = SampleBright(uv) * 0.20f;

    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            if (x != 0 || y != 0) {
                float2 direction = float2(x, y);
                glow += SampleBright(uv + offset * direction) * 0.065f;
                glow += SampleBright(uv + offset * direction * 2.0f) * 0.035f;
            }
        }
    }

    float4 color = source.Sample(linearClamp, uv);
    return float4(color.rgb + glow * intensity, color.a);
}
