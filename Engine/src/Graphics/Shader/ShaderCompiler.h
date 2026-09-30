#pragma once
#include <wrl.h>
#include <dxcapi.h>
#include <NemoEngine/Graphics/GraphicsComponent/GraphicsComponent.h>

namespace NemoEngine {

class ShaderCompiler {
public:
	void Initialize();
	void Finalize();
	ShaderCompilerContext GetContext() const {
		return { dxcUtils_.Get(), dxcCompiler_.Get(), includeHandler_.Get() };
	}

private:
	Microsoft::WRL::ComPtr<IDxcUtils> dxcUtils_;
	Microsoft::WRL::ComPtr<IDxcCompiler3> dxcCompiler_;
	Microsoft::WRL::ComPtr<IDxcIncludeHandler> includeHandler_;
};

} // namespace NemoEngine
