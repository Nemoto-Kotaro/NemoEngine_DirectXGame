#include "EnergyOrb.hlsli"
#include "../Common/ConstantBuffers.hlsli"

ConstantBuffer<Material> gMaterial : register(b0);
ConstantBuffer<FrameBuffer> gFrame : register(b2);

cbuffer EnergyOrbParameters : register(b3) {
    float3 cameraPosition;
    float intensity;
    float3 energyColor;
    float flowSpeed;
    float rimPower;
    float shellPass;
    float2 padding;
};

float4 main(EnergyOrbVertexOutput input) : SV_TARGET0 {
    float3 normal = normalize(input.normal);
    float3 viewDirection = normalize(cameraPosition - input.worldPosition);
    float facing = saturate(dot(normal, viewDirection));
    float rim = pow(1.0f - facing, rimPower);

    if (shellPass > 0.5f) {
        // 輪郭端は透明へ落とし、拡大した殻を薄く重ねる。
        float fade = pow(facing, 0.7f) * rim * 0.7f;
        return float4(energyColor * intensity, fade * gMaterial.color.a);
    }

    float core = pow(facing, 4.0f);
    float3 color = lerp(energyColor * 0.55f, float3(0.95f, 1.0f, 1.0f), core);
    color += energyColor * rim * 0.45f * (1.0f - core);
    return float4(color * intensity * gMaterial.color.rgb, 1.0f);
}
