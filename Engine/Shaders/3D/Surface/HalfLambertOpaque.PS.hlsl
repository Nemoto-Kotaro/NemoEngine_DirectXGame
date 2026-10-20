#include "../Common/Object3d.hlsli"
#include "../Common/ConstantBuffers.hlsli"

Texture2D<float4> gTexture : register(t0);
SamplerState gSampler : register(s0);

ConstantBuffer<Material> gMaterial : register(b0);
ConstantBuffer<FrameBuffer> gFrame : register(b2);

float IGN(float2 pixelPosition) {
    return frac(52.9829189f * frac(0.06711056f * pixelPosition.x + 0.00583715f * pixelPosition.y));
}

float4 main(VertexShaderOutput input) : SV_TARGET0 {
    if (gMaterial.color.a <= IGN(floor(input.position.xy))) {
        discard;
    }
    
    const float4 transformedUV = mul(float4(input.texcoord, 0.0f, 1.0f), gMaterial.uvTransform);
    const float4 textureColor = gTexture.Sample(gSampler, transformedUV.xy);
    float4 color = gMaterial.color * textureColor;
    
    clip(textureColor.a - 0.5f); // アルファ0.5未満は描画しない
    if (gMaterial.enableLighting != 0) {
        const float ndotl = dot(normalize(input.normal), -gFrame.directionalLight.direction);
        const float halfLambert = pow(ndotl * 0.5f + 0.5f, 2.0f);
        color.rgb *= gFrame.directionalLight.color.rgb * halfLambert * gFrame.directionalLight.intensity;
    }

    color.a = 1.0f;
    return color;
}
