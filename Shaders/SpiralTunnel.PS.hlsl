#include "object3d.hlsli"
#include "ConstantBuffers.hlsli"

ConstantBuffer<FrameBuffer> gFrame : register(b2);

struct PixelShaderOutput {
    float4 color : SV_TARGET0;
};

PixelShaderOutput main(VertexShaderOutput input) {

    PixelShaderOutput output;

    float2 uv = input.texcoord;
    
    //指定速度でループ
    float speed = 0.65f;
    float t = frac(gFrame.time * speed);
    
    //奥から
    //ピークの調整
    float wave = lerp(1.2, -0.5, t);
    
    //光の中心からの距離
    float dist = abs(uv.y - wave);
    
    //光の影響の幅,時間で変化
    float width = lerp(0.12f, 0.008f, t);
    
    
    //メインの光
    float core = smoothstep(width, 0.0f, dist);
    core = pow(core, 3.0f);
    
    //色,白
    float3 coreColor = float3(1.0f, 1.0f, 1.0f);
    
    //メインではない光
    float glow = smoothstep(width * 3.0f, 0.0f, dist);
    glow = pow(glow, 1.5f);

    //色,ほんのり青
    float3 glowColor = float3(0.8f, 0.90f, 1.0f);
    
    //明るさの倍率,手前ほど強い
    float intensity = lerp(0.4f, 2.5f, t);
    intensity *= (1.0f - t * 0.3f);
    
    float3 color = (core * coreColor) + (glow * glowColor * 0.6f);
    
    color *= intensity;
    
    //expを通すといいらしい。これに関しては理解があまりできてない
    color = 1.0f - exp(-color);

    output.color = float4(color, 1.0f);

    return output;
}