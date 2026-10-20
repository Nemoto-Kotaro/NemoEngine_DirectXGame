#include "../Common/Object3d.hlsli"
#include "../Common/ConstantBuffers.hlsli"

Texture2D<float4> gTexture : register(t0);
SamplerState gSampler : register(s0);

ConstantBuffer<Material> gMaterial : register(b0);
ConstantBuffer<FrameBuffer> gFrame : register(b2);

struct PixelShaderOutput {
    float4 color : SV_TARGET0;
};


float IGN(float2 pixelPosition) {
    return frac(52.9829189f * frac(0.06711056f * pixelPosition.x + 0.00583715f * pixelPosition.y));
}

PixelShaderOutput main(VertexShaderOutput input) {
    if (gMaterial.color.a <= IGN(floor(input.position.xy))) {
        discard;
    }
    
    PixelShaderOutput output;
    float4 transformedUV = mul(float4(input.texcoord.xy, 0.0f, 1.0f), gMaterial.uvTransform);
    float4 textureColor = gTexture.Sample(gSampler, transformedUV.xy);
    
    clip(textureColor.a - 0.5f); // アルファ0.5未満は描画しない
    if (gMaterial.enableLighting != 0) {
        float NdotL = dot(normalize(input.normal), -gFrame.directionalLight.direction);
        float cos = pow(NdotL * 0.5f + 0.5f, 2.0f);
        output.color = gMaterial.color * textureColor * gFrame.directionalLight.color * cos * gFrame.directionalLight.intensity;
    } else {
        output.color = gMaterial.color * textureColor;
    }
    
    output.color.a = 1.0f;
    return output;
}
