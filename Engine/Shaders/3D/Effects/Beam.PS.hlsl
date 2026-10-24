#include "../Common/Object3d.hlsli"
#include "../Common/ConstantBuffers.hlsli"

ConstantBuffer<Material> gMaterial : register(b0);
ConstantBuffer<FrameBuffer> gFrame : register(b2);

cbuffer BeamParameters : register(b3) {
    float intensity;
    float scrollSpeed;
    float beamLength;
    float endpoint;
};

float4 main(VertexShaderOutput input) : SV_TARGET0 {
    float2 uv = input.texcoord;
    float core;
    float glow;
    float fade;
    float flow = 1.0f;

    if (endpoint > 0.5f) {
        float radius = length(uv * 2.0f - 1.0f);
        core = exp2(-radius * radius * 100.0f);
        glow = exp2(-radius * radius * 7.0f) * 0.55f;
        fade = 1.0f - smoothstep(0.7f, 1.0f, radius);
    } else {
        float distance = abs(uv.y * 2.0f - 1.0f);
        core = exp2(-distance * distance * 150.0f);
        glow = exp2(-distance * distance * 6.0f) * 0.45f;
        float wave = uv.x * beamLength * 14.0f - gFrame.time * scrollSpeed * 10.0f;
        flow = 0.85f + 0.15f * sin(wave + sin(wave * 0.37f));
        fade = (1.0f - smoothstep(0.75f, 1.0f, distance))
            * smoothstep(0.0f, 0.025f, uv.x) * smoothstep(0.0f, 0.025f, 1.0f - uv.x);
    }

    float3 light = core * float3(1.0f, 1.0f, 1.0f) + glow * gMaterial.color.rgb;
    // 加算PSOはSrcAlphaを掛けるため、減衰はRGB側、全体の不透明度だけをalphaへ渡す。
    return float4(light * fade * flow * intensity, saturate(gMaterial.color.a));
}
