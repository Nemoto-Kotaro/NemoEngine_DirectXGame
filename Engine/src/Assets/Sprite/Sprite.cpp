#include <NemoEngine/Assets/Sprite/Sprite.h>
#include <NemoEngine/NemoEngine.h>
#include <cmath>
#include <stdexcept>

namespace NemoEngine {

Sprite::Sprite() {
	material_.enableLighting = false;
}

void Sprite::SetTexture(Texture texture) {
	if (texture.handle.ptr == 0 || texture.metadata.width == 0 || texture.metadata.height == 0) {
		throw std::invalid_argument("Sprite texture needs a valid handle and image size");
	}
	texture_ = texture;
	textureRect_.reset();
}

void Sprite::LoadTexture(const std::string& filePath) {
	SetTexture(TextureLoad(filePath));
}

void Sprite::ClearVisual() {
	texture_.reset();
	textureRect_.reset();
}

std::optional<TextureMetadata> Sprite::GetTextureMetadata() const {
	if (!texture_) return std::nullopt;
	return texture_->GetMetadata();
}

bool Sprite::SetSizeToTexture() {
	if (!texture_) return false;
	const TextureMetadata& metadata = texture_->GetMetadata();
	transform_.scale = textureRect_
		? textureRect_->size
		: Vector2{ static_cast<float>(metadata.width), static_cast<float>(metadata.height) };
	return true;
}

void Sprite::SetTextureRect(Vector2 topLeft, Vector2 size) {
	if (!texture_) throw std::logic_error("SetTextureRect requires a texture");
	const TextureMetadata& metadata = texture_->GetMetadata();
	if (!std::isfinite(topLeft.x) || !std::isfinite(topLeft.y) ||
		!std::isfinite(size.x) || !std::isfinite(size.y) ||
		topLeft.x < 0.0f || topLeft.y < 0.0f || size.x <= 0.0f || size.y <= 0.0f ||
		topLeft.x + size.x > static_cast<float>(metadata.width) ||
		topLeft.y + size.y > static_cast<float>(metadata.height)) {
		throw std::invalid_argument("Sprite texture rectangle is outside the texture");
	}
	textureRect_ = SpriteTextureRect{ topLeft, size };
}

Matrix4x4 Sprite::MakeTextureUVTransform() const {
	const TextureMetadata& metadata = texture_->GetMetadata();
	const Vector2 topLeft = textureRect_ ? textureRect_->topLeft : Vector2{};
	const Vector2 size = textureRect_ ? textureRect_->size
		: Vector2{ static_cast<float>(metadata.width), static_cast<float>(metadata.height) };
	Transform2D uv;
	uv.scale = {
		(flipHorizontal_ ? -size.x : size.x) / static_cast<float>(metadata.width),
		(flipVertical_ ? -size.y : size.y) / static_cast<float>(metadata.height)
	};
	uv.position = {
		(topLeft.x + (flipHorizontal_ ? size.x : 0.0f)) / static_cast<float>(metadata.width),
		(topLeft.y + (flipVertical_ ? size.y : 0.0f)) / static_cast<float>(metadata.height)
	};
	return Make2DAffineMatrix(uv);
}

void Sprite::Draw() {
	if (!HasVisual()) return;
	NemoEngine::DrawSprite(*this, transform_);
}

} // namespace NemoEngine
