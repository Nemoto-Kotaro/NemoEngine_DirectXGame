#include "EnergyOrb.hlsli"
#include "../Common/ConstantBuffers.hlsli"

ConstantBuffer<TransformationMatrix> gTransform : register(b1);

struct VertexInput {
    float4 position : POSITION0;
    float2 texcoord : TEXCOORD0;
    float3 normal : NORMAL0;
};

EnergyOrbVertexOutput main(VertexInput input) {
    EnergyOrbVertexOutput output;
    output.position = mul(input.position, gTransform.WVP);
    output.worldPosition = mul(input.position, gTransform.World).xyz;
    output.normal = normalize(mul(input.normal, (float3x3)gTransform.World));
    output.texcoord = input.texcoord;
    return output;
}
