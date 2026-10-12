#include "../Common/Object3d.hlsli"
#include "../Common/ConstantBuffers.hlsli"

ConstantBuffer<Material> gMaterial : register(b0);
ConstantBuffer<FrameBuffer> gFrame : register(b2);

float4 main(VertexShaderOutput input) : SV_TARGET0 {
    float4 color = gMaterial.color;
    if (gMaterial.enableLighting != 0) {
        const float ndotl = dot(normalize(input.normal), -gFrame.directionalLight.direction);
        const float halfLambert = pow(ndotl * 0.5f + 0.5f, 2.0f);
        color.rgb *= gFrame.directionalLight.color.rgb * halfLambert * gFrame.directionalLight.intensity;
    }
    return color;
}
