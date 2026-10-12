#pragma once
#include <cstdint>
#include <array>
#include <cstddef>
#include <cstring>
#include <type_traits>
#include <variant>
#include <NemoEngine/Graphics/Material/MaterialModes.h>
#include <NemoEngine/Graphics/Surface/SurfaceTypes.h>
#include <NemoEngine/Math/Math.h>

namespace NemoEngine {
	struct Material {
		using DrawSelection = std::variant<std::monostate, SurfaceUV, SurfaceNoUV>;
		static constexpr size_t kShaderParameterBytes = 256;

		//デフォルト(未設定)はUV有無にあうハーフランバートを利用する
		//2D描画には別の描画パイプラインを使う
		AlphaMode alphaMode = AlphaMode::kOpaque;
		BlendMode blendMode = BlendMode::kNormal;

		Vector4 color = { 1.0f,1.0f,1.0f,1.0f };
		int32_t enableLighting = true;
		Transform2D uvTransform;

		void SetSurface(SurfaceUV selected) {
			drawSelection = selected;
			alphaMode = GetDefaultAlphaMode(selected);
			blendMode = BlendMode::kNormal;
		}

		void SetSurface(SurfaceNoUV selected) {
			drawSelection = selected;
			alphaMode = GetDefaultAlphaMode(selected);
			blendMode = BlendMode::kNormal;
		}

		const DrawSelection& GetDrawSelection() const { return drawSelection; }

		//シェーダーごとの固有のパラメータを入れる
		template<class T>
		void SetShaderParameters(const T& parameters) {
			static_assert(std::is_trivially_copyable_v<T>, "Shader parameters must be trivially copyable");
			static_assert(sizeof(T) <= kShaderParameterBytes, "Shader parameters exceed the 256-byte slot");
			shaderParameters_.fill(std::byte{});
			std::memcpy(shaderParameters_.data(), &parameters, sizeof(T));
		}

		//固有パラメータの値を消す
		void ClearShaderParameters() { shaderParameters_.fill(std::byte{}); }


		const std::array<std::byte, kShaderParameterBytes>& GetShaderParameters() const { return shaderParameters_; }

	private:
		DrawSelection drawSelection;
		std::array<std::byte, kShaderParameterBytes> shaderParameters_{};
	};
}
