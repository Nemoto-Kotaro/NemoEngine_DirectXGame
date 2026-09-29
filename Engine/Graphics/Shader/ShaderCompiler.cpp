#include "ShaderCompiler.h"
#include <cassert>

namespace NemoEngine {

void ShaderCompiler::Initialize() {
	HRESULT hr = DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(&dxcUtils_));
	assert(SUCCEEDED(hr));
	hr = DxcCreateInstance(CLSID_DxcCompiler, IID_PPV_ARGS(&dxcCompiler_));
	assert(SUCCEEDED(hr));
	hr = dxcUtils_->CreateDefaultIncludeHandler(&includeHandler_);
	assert(SUCCEEDED(hr));
}

void ShaderCompiler::Finalize() {
	includeHandler_.Reset();
	dxcCompiler_.Reset();
	dxcUtils_.Reset();
}

} // namespace NemoEngine
