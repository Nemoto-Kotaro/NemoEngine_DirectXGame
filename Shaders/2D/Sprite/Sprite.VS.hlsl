#include "ConstantBuffers.hlsli"

ConstantBuffer<TransformationMatrix2D> gTransform : register(b1);

struct SpriteVertexInput {
    float4 position : POSITION0;
    float2 texcoord : TEXCOORD0;
    float3 normal : NORMAL0;
};

SpriteVertexOutput main(SpriteVertexInput input) {
    SpriteVertexOutput output;
    output.position = mul(input.position, gTransform.WVP);
    output.texcoord = input.texcoord;
    return output;
}
