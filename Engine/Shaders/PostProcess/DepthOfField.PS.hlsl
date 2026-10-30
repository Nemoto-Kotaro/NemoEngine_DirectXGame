#include "PostEffect.hlsli"

cbuffer ShaderParameters : register(b0) {
    float focusDistance;
    float focusRange;
    float blurDistance;
    float maxBlurRadius;
};

float4 main(float4 position : SV_Position, float2 uv : TEXCOORD0) : SV_Target0 {
    float blur = saturate((abs(GetViewDepth(uv) - focusDistance) - max(focusRange, 0.0f)) / max(blurDistance, 0.0001f));
    float radius = blur * max(maxBlurRadius, 0.0f);
    if (radius < 0.01f) {
        return source.Sample(linearClamp, uv);
    }

    uint width, height;
    source.GetDimensions(width, height);
    float2 stepSize = radius / float2(width, height) * 0.5f;
    float4 color = 0.0f;
    float sampleCount = 0.0f;
    // shortcut: 単一画像の13点ぼかし。輪郭のにじみが問題になったら近景・遠景を分ける。
    [unroll]
    for (int y = -2; y <= 2; ++y) {
        [unroll]
        for (int x = -2; x <= 2; ++x) {
            if (x * x + y * y <= 4) {
                color += source.Sample(linearClamp, uv + float2(x, y) * stepSize);
                sampleCount += 1.0f;
            }
        }
    }

    return color / sampleCount;
}
