#include "ConstantBuffers.hlsli"

ConstantBuffer<TransformationMatrix2D> gTransform : register(b1);

struct ModelNoUVVertexInput {
    float4 position : POSITION0;
    float3 normal : NORMAL0;
};

SpriteVertexOutput main(ModelNoUVVertexInput input) {
    SpriteVertexOutput output;
    output.position = mul(input.position, gTransform.WVP);
    output.texcoord = float2(0.0f, 0.0f);
    return output;
}
