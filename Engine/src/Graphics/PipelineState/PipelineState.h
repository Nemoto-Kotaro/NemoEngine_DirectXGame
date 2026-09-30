#pragma once
#include <wrl.h>
#include <d3d12.h>
#include <dxcapi.h>
#include <string>
#include <unordered_map>
#include <vector>
#include "Graphics/Shader/ShaderCompiler.h"
#include "Graphics/Resources/VertexTypes.h"

namespace NemoEngine {

enum RootSlot : uint32_t {
	kRootMaterial = 0,
	kRootTransform = 1,
	kRootTexture = 2,
	kRootFrame = 3,
};

struct PSOInfo {
	bool isTransparent = false;
	bool isFill = true;
	bool depthWrite = true;
	bool blend = false;
	VertexLayout vertexLayout = VertexLayout::PositionUVNormal;
};

struct PSODesc {
	std::wstring vsPath;
	std::wstring psPath;
	D3D12_CULL_MODE cullMode = D3D12_CULL_MODE_BACK;
	bool isTransparent = false;
	bool fillMode = true;
	bool blendEnable = false;
	bool depthEnable = true;
	bool depthWrite = true;
	D3D12_COMPARISON_FUNC depthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
	D3D12_PRIMITIVE_TOPOLOGY_TYPE topologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	DXGI_FORMAT rtvFormat = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
};

class PipelineStateManager {
public:
	void Initialize(ID3D12Device* device, const ShaderCompilerContext& ctx);

	ID3D12PipelineState* GetPSO(const std::string& psoName) const { return psoTable_.at(psoName).Get(); }
	PSOInfo GetPSOInfo(const std::string& psoName) const { return psoInfo_.at(psoName); }
	ID3D12RootSignature* GetRootSignature(const std::string& psoName) const;
	std::vector<std::string> GetPSONames(bool transparent) const;

	void Reset();
private:
	void LoadRootSignatures(const std::string& directoryPath);
	void LoadPSOs(const std::string& directoryPath);
	void CreateRootSignature(const std::string& filePath);
	void CreatePSO(const std::string& psoName, const std::string& rootSignatureName, const PSODesc& psoDesc, const D3D12_INPUT_LAYOUT_DESC& inputLayoutDesc, VertexLayout vertexLayout);
	D3D12_INPUT_LAYOUT_DESC Object3DInputLayout();
	D3D12_INPUT_LAYOUT_DESC PositionNormalInputLayout();
	D3D12_INPUT_LAYOUT_DESC LineInputLayout();

	Microsoft::WRL::ComPtr<IDxcBlob> CompileShader(const std::wstring& filePath, const wchar_t* profile,
		const Microsoft::WRL::ComPtr<IDxcUtils>& dxcUtils, const Microsoft::WRL::ComPtr<IDxcCompiler3>& dxcCompiler, const Microsoft::WRL::ComPtr<IDxcIncludeHandler>& includeHandler);

	Microsoft::WRL::ComPtr<ID3D12RootSignature> GetRootSignatureByName(const std::string& name) const;

	std::unordered_map<std::string, Microsoft::WRL::ComPtr<ID3D12RootSignature>> rootSignatureTable_;
	std::unordered_map<std::string, Microsoft::WRL::ComPtr<ID3D12PipelineState>> psoTable_;
	std::unordered_map<std::string, std::string> psoRootSignatures_;
	std::unordered_map<std::string, PSOInfo> psoInfo_;
	ID3D12Device* device_ = nullptr;
	ShaderCompilerContext ctx_;
};

} // namespace NemoEngine
