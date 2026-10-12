struct Material2D {
    float4 color;
    float4x4 uvTransform;
};

struct TransformationMatrix2D {
    float4x4 WVP;
};

struct SpriteVertexOutput {
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD0;
};
