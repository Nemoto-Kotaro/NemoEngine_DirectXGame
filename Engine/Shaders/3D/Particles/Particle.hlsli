//register(b0)
struct Material {
    float4 color;
    int enableLighting;
    float4x4 uvTransform;
};

//register(t1)
struct ParticleForGPU {
    float4x4 WVP;
    float4x4 World;
    float4 color;
};


struct VertexShaderOutput {
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD0;
    float4 color : COLOR0;
};
