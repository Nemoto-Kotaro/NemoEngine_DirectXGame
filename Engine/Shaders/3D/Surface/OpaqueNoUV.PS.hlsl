#include "../Common/Object3d.hlsli"
#include "../Common/ConstantBuffers.hlsli"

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
