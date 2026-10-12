#pragma once
#include <optional>
#include <string>
#include <NemoEngine/Assets/AssetsHandle/AssetsHandle.h>
#include <NemoEngine/Math/Math.h>


namespace NemoEngine {

struct SpriteTextureRect {
	Vector2 topLeft; // テクスチャ左上からのピクセル座標
	Vector2 size;    // 切り出す幅・高さ（ピクセル）
};

class Sprite {
friend class Renderer;
public:
	Sprite();
	void SetTexture(Texture texture);
	void LoadTexture(const std::string& filePath);
	void ClearVisual();
	bool HasVisual() const { return texture_.has_value(); }
	std::optional<TextureMetadata> GetTextureMetadata() const;
	// 切り出し中は切り出し範囲、それ以外は画像全体のピクセルサイズに合わせる。
	bool SetSizeToTexture();
	void SetTextureRect(Vector2 topLeft, Vector2 size);
	void ClearTextureRect() { textureRect_.reset(); }
	const std::optional<SpriteTextureRect>& GetTextureRect() const { return textureRect_; }
	void SetAnchorPoint(Vector2 anchor) { anchorPoint_ = anchor; }
	Vector2 GetAnchorPoint() const { return anchorPoint_; }
	void SetFlipHorizontal(bool enabled) { flipHorizontal_ = enabled; }
	void SetFlipVertical(bool enabled) { flipVertical_ = enabled; }
	bool IsFlipHorizontal() const { return flipHorizontal_; }
	bool IsFlipVertical() const { return flipVertical_; }
	Transform2D& GetTransform() { return transform_; }
	const Transform2D& GetTransform() const { return transform_; }
	void Draw();

	Material material_;

private:
	Matrix4x4 MakeTextureUVTransform() const;
	std::optional<Texture> texture_;
	std::optional<SpriteTextureRect> textureRect_;
	Vector2 anchorPoint_ = { 0.5f, 0.5f };
	bool flipHorizontal_ = false;
	bool flipVertical_ = false;
	Transform2D transform_;
};




} // namespace NemoEngine
