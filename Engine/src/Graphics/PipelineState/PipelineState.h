#pragma once
#include <wrl.h>
#include <d3d12.h>
#include <dxcapi.h>
#include <string>
#include <unordered_map>
#include <vector>
#include "Graphics/Shader/ShaderCompiler.h"
#include "Graphics/Resources/VertexTypes.h"
#include <NemoEngine/Graphics/Surface/PSOHandle.h>
#include <NemoEngine/Graphics/Material/MaterialModes.h>



namespace NemoEngine {

struct PSOInfo {
	bool isTransparent = false;
	bool isInternalPass = false;
	bool isFill = true;
	bool depthWrite = true;
	bool blend = false;
	VertexLayout vertexLayout = VertexLayout::PositionUVNormal;
	bool hasTriangleMeshInput = false;
	BlendMode blendMode = BlendMode::kNormal;
};

struct PSODesc {
	std::wstring vsPath;
	std::wstring psPath;
	D3D12_CULL_MODE cullMode = D3D12_CULL_MODE_BACK;
	bool isTransparent = false;
	bool isInternalPass = false;
	bool fillMode = true;
	bool blendEnable = false;
	BlendMode blendMode = BlendMode::kNormal;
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
	PSOHandle GetHandle(const std::string& psoName) const {
		const auto it = handlesByName_.find(psoName);
		return it != handlesByName_.end() ? it->second : PSOHandle{};
	}
	ID3D12PipelineState* GetPSO(PSOHandle handle) const { return psoByHandle_.at(handle.index); }
	PSOInfo GetPSOInfo(PSOHandle handle) const { return infoByHandle_.at(handle.index); }
	bool UsesRootSignature(PSOHandle handle, const std::string& name) const { return rootNameByHandle_.at(handle.index) == name; }
	ID3D12RootSignature* GetRootSignature(PSOHandle handle) const { return rootSignatureByHandle_.at(handle.index); }
	uint32_t GetRootParameterIndex(PSOHandle handle, const std::string& parameterName) const;
	PSOInfo GetPSOInfo(const std::string& psoName) const { return psoInfo_.at(psoName); }
	ID3D12RootSignature* GetRootSignature(const std::string& psoName) const;
	uint32_t GetRootParameterIndex(const std::string& psoName, const std::string& parameterName) const;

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
	std::unordered_map<std::string, PSOHandle> handlesByName_;
	std::vector<ID3D12PipelineState*> psoByHandle_;
	std::vector<ID3D12RootSignature*> rootSignatureByHandle_;
	std::vector<std::string> rootNameByHandle_;
	std::vector<PSOInfo> infoByHandle_;
	std::unordered_map<std::wstring, Microsoft::WRL::ComPtr<IDxcBlob>> vertexShaderCache_;
	std::unordered_map<std::wstring, Microsoft::WRL::ComPtr<IDxcBlob>> pixelShaderCache_;
	std::unordered_map<std::string, std::string> psoRootSignatures_;
	std::unordered_map<std::string, std::unordered_map<std::string, uint32_t>> rootParameterIndices_;
	std::unordered_map<std::string, PSOInfo> psoInfo_;
	ID3D12Device* device_ = nullptr;
	ShaderCompilerContext ctx_;
};

} // namespace NemoEngine
