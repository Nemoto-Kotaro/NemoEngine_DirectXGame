#include "ConstantBuffers.hlsli"

Texture2D<float4> gTexture : register(t0);
SamplerState gSampler : register(s0);
ConstantBuffer<Material2D> gMaterial : register(b0);

float4 main(SpriteVertexOutput input) : SV_TARGET0 {
    float4 transformedUV = mul(float4(input.texcoord, 0.0f, 1.0f), gMaterial.uvTransform);
    return gMaterial.color * gTexture.Sample(gSampler, transformedUV.xy);
}
