#pragma once
#include <wrl.h>
#include <d3d12.h>
#include <dxcapi.h>
#include <string>
#include "Engine/Graphics/GraphicsCommon/GraphicsCommon.h"

enum RootSlot : uint32_t {
	kRootMaterial = 0,
	kRootTransform = 1,
	kRootTexture = 2,
	kRootLight = 3,
};

class PipelineState {
public:
	void Initialize(ID3D12Device* device, const ShaderCompilerContext& ctx);

	ID3D12PipelineState* GetObjectPSO() const { return graphicsPipelineState_.Get(); }
	ID3D12RootSignature* GetRootSignature() { return rootSignature_.Get(); }

	void Reset();
private:
	void BuildRootSignature();
	void BuildPSO();

	//シェーダーのコンパイル
	Microsoft::WRL::ComPtr<IDxcBlob> CompileShader(const std::wstring& filePath, const wchar_t* profile,
		const Microsoft::WRL::ComPtr<IDxcUtils>& dxcUtils, const Microsoft::WRL::ComPtr<IDxcCompiler3>& dxcCompiler, const Microsoft::WRL::ComPtr<IDxcIncludeHandler>& includeHandler);

private:
	Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> graphicsPipelineState_;

	Microsoft::WRL::ComPtr<IDxcBlob> vsBlob_;
	Microsoft::WRL::ComPtr<IDxcBlob> psBlob_;

	ID3D12Device* device_ = nullptr;
	ShaderCompilerContext ctx_;

};

