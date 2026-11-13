#pragma once
#include <cstdint>
#include <array>
#include <cstddef>
#include <cstring>
#include <type_traits>
#include <optional>
#include <string>
#include <NemoEngine/Graphics/Material/MaterialModes.h>
#include <NemoEngine/Math/Math.h>

namespace NemoEngine {
	struct Material {
		static constexpr size_t kShaderParameterBytes = 256;

		// 未指定時はSurface定義の既定値を使う。
		std::optional<AlphaMode> alphaMode;
		BlendMode blendMode = BlendMode::kNormal;

		Vector4 color = { 1.0f,1.0f,1.0f,1.0f };
		int32_t enableLighting = true;
		Transform2D uvTransform;

		void SetSurface(const std::string& id) {
			surfaceId_ = id;
			alphaMode.reset();
			blendMode = BlendMode::kNormal;
		}

		const std::string& GetSurfaceId() const { return surfaceId_; }

		//シェーダーごとの固有のパラメータを入れる
		template<class T>
		void SetShaderParameters(const T& parameters) {
			// memcpyで安全に扱える型か、コンパイル時に確認する。
			static_assert(std::is_trivially_copyable_v<T>, "Shader parameters must be trivially copyable");
			static_assert(sizeof(T) <= kShaderParameterBytes, "Shader parameters exceed the 256-byte slot");
			shaderParameters_.fill(std::byte{});
			std::memcpy(shaderParameters_.data(), &parameters, sizeof(T));
		}

		//固有パラメータの値を消す
		void ClearShaderParameters() { shaderParameters_.fill(std::byte{}); }


		const std::array<std::byte, kShaderParameterBytes>& GetShaderParameters() const { return shaderParameters_; }

	private:
		std::string surfaceId_ = "half_lambert";
		std::array<std::byte, kShaderParameterBytes> shaderParameters_{};
	};
}
