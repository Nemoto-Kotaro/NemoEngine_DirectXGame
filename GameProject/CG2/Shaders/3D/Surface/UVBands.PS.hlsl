#include "../Common/Object3d.hlsli"
#include "../Common/ConstantBuffers.hlsli"

ConstantBuffer<Material> gMaterial : register(b0);

float4 main(VertexShaderOutput input) : SV_TARGET0 {
    const float2 uv = mul(float4(input.texcoord, 0.0f, 1.0f), gMaterial.uvTransform).xy;
    const float band = step(0.5f, frac(uv.x * 8.0f));
    const float3 color = lerp(float3(0.08f, 0.16f, 0.35f), float3(0.2f, 0.8f, 1.0f), band);
    return float4(color * gMaterial.color.rgb, 1.0f);
}
