#pragma once
#include <wrl.h>
#include <dxcapi.h>

namespace NemoEngine {

	struct ShaderCompilerContext {
		IDxcUtils* dxcUtils = nullptr;
		IDxcCompiler3* dxcCompiler = nullptr;
		IDxcIncludeHandler* includeHandler = nullptr;
	};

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
