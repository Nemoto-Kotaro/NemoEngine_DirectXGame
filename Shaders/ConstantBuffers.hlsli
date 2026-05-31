

//register(b0)
struct Material {
    float4 color;
    int enableLighting;
    float4x4 uvTransform;
};

//register(b1)
struct TransformationMatrix {
    float4x4 WVP;
    float4x4 World;
};


struct DirectionalLight {
    float4 color;
    float3 direction;
    float intensity;
};


//register(b2)
struct FrameBuffer {
    DirectionalLight directionalLight;
    float time;
};

