#include "../Common/Object3d.hlsli"
#include "../Common/ConstantBuffers.hlsli"

ConstantBuffer<Material> gMaterial : register(b0);
ConstantBuffer<FrameBuffer> gFrame : register(b2);

struct PixelShaderOutput {
    float4 color : SV_TARGET0;
};

PixelShaderOutput main(VertexShaderOutput input) {
    PixelShaderOutput output;
    if (gMaterial.enableLighting != 0) {
        float NdotL = dot(normalize(input.normal), -gFrame.directionalLight.direction);
        float cosine = pow(NdotL * 0.5f + 0.5f, 2.0f);
        output.color = gMaterial.color * gFrame.directionalLight.color * cosine * gFrame.directionalLight.intensity;
    } else {
        output.color = gMaterial.color;
    }
    output.color.a = 1.0f;
    return output;
}
