#include "object3d.hlsli"
#include "ConstantBuffers.hlsli"

ConstantBuffer<TransformationMatrix> gTransformationMatrix : register(b1);

struct VertexShaderInput {
    float4 position : POSITION0;
    float3 normal : NORMAL0;
};

VertexShaderOutput main(VertexShaderInput input) {
    VertexShaderOutput output;
    output.position = mul(input.position, gTransformationMatrix.WVP);
    output.texcoord = float2(0.0f, 0.0f);
    output.normal = normalize(mul(input.normal, (float3x3)gTransformationMatrix.World));
    return output;
}
