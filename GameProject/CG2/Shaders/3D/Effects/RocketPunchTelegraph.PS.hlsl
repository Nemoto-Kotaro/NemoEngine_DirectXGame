#include "../Common/Object3d.hlsli"
#include "../Common/ConstantBuffers.hlsli"

ConstantBuffer<Material> gMaterial : register(b0);
ConstantBuffer<TransformationMatrix> gTransformationMatrix : register(b1);

struct PixelShaderOutput {
	float4 color : SV_TARGET0;
};

float SignedDistanceToRectangle(float2 position, float2 halfSize) {
	float2 distance = abs(position) - halfSize;
	return length(max(distance, 0.0f)) + min(max(distance.x, distance.y), 0.0f);
}

PixelShaderOutput main(VertexShaderOutput input) {
	// Quadのワールド寸法から距離を計算するため、長方形にしても線幅は一定になる。
	const float2 outerSize = float2(
		length(gTransformationMatrix.World[0].xyz),
		length(gTransformationMatrix.World[1].xyz));
	const float borderWidth = 0.12f;
	const float outerFadeWidth = 0.24f;
	const float2 innerHalfSize = max(outerSize * 0.5f - (borderWidth + outerFadeWidth), 0.001f);
	const float2 position = (input.texcoord - 0.5f) * outerSize;
	const float signedDistance = SignedDistanceToRectangle(position, innerHalfSize);

	const float outerFade = 1.0f - smoothstep(0.0f, outerFadeWidth, signedDistance);
	const float border = 1.0f - smoothstep(borderWidth, borderWidth + 0.03f, abs(signedDistance));
	const float fill = 1.0f - smoothstep(-0.18f, 0.0f, signedDistance);
	const float alpha = max(fill * 0.18f, border) * outerFade * gMaterial.color.a;

	PixelShaderOutput output;
	output.color = float4(gMaterial.color.rgb, alpha);
	return output;
}
