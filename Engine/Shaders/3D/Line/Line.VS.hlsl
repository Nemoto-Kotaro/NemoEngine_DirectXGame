#include "../Common/ConstantBuffers.hlsli"
#include "Line.hlsli"

ConstantBuffer<TransformationMatrix> gTransformationMatrix : register(b1);


struct LineVSInput {
    float3 position : POSITION;
    float4 color : COLOR;
};

LineVSOutput main(LineVSInput input) {
    LineVSOutput output;

    float4 worldPos = mul(float4(input.position, 1.0f), gTransformationMatrix.World);
    output.position = mul(worldPos, gTransformationMatrix.WVP);

    output.color = input.color;

    return output;
}
