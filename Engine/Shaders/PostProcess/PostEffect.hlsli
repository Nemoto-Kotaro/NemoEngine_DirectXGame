Texture2D<float4> source : register(t0);
Texture2D<float> sceneDepth : register(t1);
SamplerState linearClamp : register(s0);

cbuffer Camera : register(b1) {
    row_major float4x4 inverseProjection;
};

// 深度バッファの0～1を、カメラ前方の距離へ戻す。
float GetViewDepth(float2 uv) {
    uint width, height;
    sceneDepth.GetDimensions(width, height);
    int2 pixel = min(int2(saturate(uv) * float2(width, height)), int2(width, height) - 1);
    float depth = sceneDepth.Load(int3(pixel, 0));
    float4 viewPosition = mul(float4(uv.x * 2.0f - 1.0f, 1.0f - uv.y * 2.0f, depth, 1.0f), inverseProjection);
    return viewPosition.z / max(viewPosition.w, 0.000001f);
}
