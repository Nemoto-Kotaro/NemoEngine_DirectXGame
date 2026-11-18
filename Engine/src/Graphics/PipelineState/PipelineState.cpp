#include "PipelineState.h"
#include <algorithm>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <format>
#include <json.hpp>
#include <vector>
#include <NemoEngine/Core/Logger/Logger.h>

namespace NemoEngine {
namespace {
using json = nlohmann::json;

std::wstring ToWide(const std::string& value) { return std::wstring(value.begin(), value.end()); }

D3D12_SHADER_VISIBILITY ParseVisibility(const std::string& value) {
	if (value == "vertex") {
		return D3D12_SHADER_VISIBILITY_VERTEX;
	}

	if (value == "pixel") {
		return D3D12_SHADER_VISIBILITY_PIXEL;
	}

	assert(value == "all");
	return D3D12_SHADER_VISIBILITY_ALL;
}

D3D12_CULL_MODE ParseCullMode(const std::string& value) {
	if (value == "none") {
		return D3D12_CULL_MODE_NONE;
	}

	if (value == "front") {
		return D3D12_CULL_MODE_FRONT;
	}

	assert(value == "back");
	return D3D12_CULL_MODE_BACK;
}

D3D12_PRIMITIVE_TOPOLOGY_TYPE ParsePrimitive(const std::string& value) {
	if (value == "line") {
		return D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE;
	}

	if (value == "point") {
		return D3D12_PRIMITIVE_TOPOLOGY_TYPE_POINT;
	}

	assert(value == "triangle");
	return D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
}
}

void PipelineStateManager::Initialize(ID3D12Device* device, const ShaderCompilerContext& ctx) {
	Logger::Log("PipelineStateManager::Initialize START\n");
	device_ = device;
	ctx_ = ctx;
	LoadRootSignatures("Resources/RootSignatures");
	LoadPSOs("Resources/PipelineStates");
	Logger::Log("PipelineStateManager::Initialize END\n");
}

void PipelineStateManager::Reset() {
	handlesByName_.clear();
	psoByHandle_.clear();
	rootSignatureByHandle_.clear();
	rootNameByHandle_.clear();
	infoByHandle_.clear();
	psoInfo_.clear();
	vertexShaderCache_.clear();
	pixelShaderCache_.clear();
	psoRootSignatures_.clear();
	psoTable_.clear();
	rootSignatureTable_.clear();
	rootParameterIndices_.clear();
}

uint32_t PipelineStateManager::GetRootParameterIndex(const std::string& psoName, const std::string& parameterName) const {
	return rootParameterIndices_.at(psoRootSignatures_.at(psoName)).at(parameterName);
}

uint32_t PipelineStateManager::GetRootParameterIndex(PSOHandle handle, const std::string& parameterName) const {
	return rootParameterIndices_.at(rootNameByHandle_.at(handle.index)).at(parameterName);
}

ID3D12RootSignature* PipelineStateManager::GetRootSignature(const std::string& psoName) const {
	return GetRootSignatureByName(psoRootSignatures_.at(psoName)).Get();
}

Microsoft::WRL::ComPtr<ID3D12RootSignature> PipelineStateManager::GetRootSignatureByName(const std::string& name) const {
	return rootSignatureTable_.at(name);
}

void PipelineStateManager::LoadRootSignatures(const std::string& directoryPath) {
	std::vector<std::filesystem::path> files;
	for (const std::filesystem::directory_entry& entry : std::filesystem::directory_iterator(directoryPath)) {
		if (entry.is_regular_file() && entry.path().extension() == ".json") {
			files.push_back(entry.path());
		}
	}

	std::sort(files.begin(), files.end());
	for (const std::filesystem::path& file : files) {
		CreateRootSignature(file.string());
	}

	assert(!rootSignatureTable_.empty());
}

void PipelineStateManager::LoadPSOs(const std::string& directoryPath) {
	std::vector<std::filesystem::path> files;
	for (const std::filesystem::directory_entry& entry : std::filesystem::recursive_directory_iterator(directoryPath)) {
		// 旧フラット配置のコピーが出力先に残っていても二重に読み込まない。
		if (entry.is_regular_file() && entry.path().extension() == ".json" && entry.path().parent_path() != directoryPath) {
			files.push_back(entry.path());
		}
	}

	std::sort(files.begin(), files.end());
	for (const std::filesystem::path& file : files) {
		std::ifstream input(file);
		assert(input.is_open());
		json root;
		input >> root;

		PSODesc desc;
		desc.vsPath = ToWide(root.at("shader").at("vertex").get<std::string>());
		desc.psPath = ToWide(root.at("shader").at("pixel").get<std::string>());
		desc.topologyType = ParsePrimitive(root.value("primitive", "triangle"));
		const std::string renderQueue = root.value("renderQueue", "opaque");
		desc.isTransparent = renderQueue == "transparent";
		desc.isInternalPass = renderQueue == "screen" || renderQueue == "2d";
		if (root.contains("rasterizer")) {
			const json& rasterizer = root.at("rasterizer");
			desc.cullMode = ParseCullMode(rasterizer.value("cull", "back"));
			desc.fillMode = rasterizer.value("fill", "solid") == "solid";
		}

		const std::string blend = root.value("blend", "opaque");
		desc.blendEnable = blend != "opaque";
		if (blend == "opaque" || blend == "alpha") {
			desc.blendMode = BlendMode::kNormal;
		} else if (blend == "add") {
			desc.blendMode = BlendMode::kAdd;
		} else if (blend == "subtract") {
			desc.blendMode = BlendMode::kSubtract;
		} else if (blend == "multiply") {
			desc.blendMode = BlendMode::kMultiply;
		} else if (blend == "screen") {
			desc.blendMode = BlendMode::kScreen;
		} else {
			Logger::Log("Unknown PSO blend mode: " + blend + "\n");
			continue;
		}

		const std::string depth = root.value("depth", "read_write");
		desc.depthEnable = depth != "disabled";
		desc.depthWrite = depth == "read_write";
		assert(depth == "read_write" || depth == "read_only" || depth == "disabled");

		const std::string layout = root.value("inputLayout", "Object3D");
		D3D12_INPUT_LAYOUT_DESC inputLayout{};
		VertexLayout vertexLayout{};
		if (layout == "Object3D") {
			inputLayout = Object3DInputLayout();
			vertexLayout = VertexLayout::PositionUVNormal;
		} else if (layout == "PositionNormal") {
			inputLayout = PositionNormalInputLayout();
			vertexLayout = VertexLayout::PositionNormal;
		} else if (layout == "None") {
			inputLayout = {};
			vertexLayout = VertexLayout::PositionUVNormal;
		} else {
			assert(layout == "Line");
			inputLayout = LineInputLayout();
			vertexLayout = VertexLayout::LinePositionColor;
		}

		const std::string psoName = root.at("name").get<std::string>();
		const std::string rootSignatureName = root.at("rootSignature").get<std::string>();
		CreatePSO(psoName, rootSignatureName, desc, inputLayout, vertexLayout);
	}

	assert(!psoTable_.empty());
}

void PipelineStateManager::CreateRootSignature(const std::string& filePath) {
	std::ifstream input(filePath);
	assert(input.is_open());
	json root;
	input >> root;
	const std::string name = root.at("name").get<std::string>();
	assert(!rootSignatureTable_.contains(name));

	std::vector<D3D12_DESCRIPTOR_RANGE> ranges;
	std::vector<D3D12_ROOT_PARAMETER> parameters;
	ranges.reserve(root.at("parameters").size());
	parameters.reserve(root.at("parameters").size());
	std::unordered_map<std::string, uint32_t>& parameterIndices = rootParameterIndices_[name];
	for (const json& parameterJson : root.at("parameters")) {
		const std::string parameterName = parameterJson.at("name").get<std::string>();
		assert(!parameterIndices.contains(parameterName));
		parameterIndices.emplace(parameterName, static_cast<uint32_t>(parameters.size()));
		D3D12_ROOT_PARAMETER parameter{};
		const std::string type = parameterJson.at("type").get<std::string>();
		parameter.ShaderVisibility = ParseVisibility(parameterJson.value("visibility", "all"));
		if (type == "cbv") {
			parameter.ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
			parameter.Descriptor.ShaderRegister = parameterJson.at("register").get<UINT>();
		} else if (type == "constants") {
			parameter.ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
			parameter.Constants.ShaderRegister = parameterJson.at("register").get<UINT>();
			parameter.Constants.Num32BitValues = parameterJson.at("count").get<UINT>();
		} else if (type == "srv_table") {
			ranges.push_back({ D3D12_DESCRIPTOR_RANGE_TYPE_SRV, parameterJson.value("count", 1u), parameterJson.at("register").get<UINT>(), 0, D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND });
			parameter.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
			parameter.DescriptorTable.NumDescriptorRanges = 1;
			parameter.DescriptorTable.pDescriptorRanges = &ranges.back();
		} else {
			Logger::Log("Unknown root parameter type: " + type + "\n");
			return;
		}

		parameters.push_back(parameter);
	}

	std::vector<D3D12_STATIC_SAMPLER_DESC> samplers;
	for (const json& samplerJson : root.value("staticSamplers", json::array())) {
		D3D12_STATIC_SAMPLER_DESC sampler{};
		sampler.Filter = samplerJson.value("filter", "linear") == "point" ? D3D12_FILTER_MIN_MAG_MIP_POINT : D3D12_FILTER_MIN_MAG_MIP_LINEAR;
		sampler.AddressU = sampler.AddressV = sampler.AddressW =
			samplerJson.value("address", "wrap") == "clamp" ? D3D12_TEXTURE_ADDRESS_MODE_CLAMP : D3D12_TEXTURE_ADDRESS_MODE_WRAP;
		sampler.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
		sampler.MaxLOD = D3D12_FLOAT32_MAX;
		sampler.ShaderRegister = samplerJson.at("register").get<UINT>();
		sampler.ShaderVisibility = ParseVisibility(samplerJson.value("visibility", "all"));
		samplers.push_back(sampler);
	}

	D3D12_ROOT_SIGNATURE_DESC desc{};
	desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
	desc.NumParameters = static_cast<UINT>(parameters.size());
	desc.pParameters = parameters.data();
	desc.NumStaticSamplers = static_cast<UINT>(samplers.size());
	desc.pStaticSamplers = samplers.data();
	Microsoft::WRL::ComPtr<ID3DBlob> signatureBlob;
	Microsoft::WRL::ComPtr<ID3DBlob> errorBlob;
	HRESULT hr = D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &signatureBlob, &errorBlob);
	if (FAILED(hr)) {
		Logger::Log(reinterpret_cast<char*>(errorBlob->GetBufferPointer()));
		assert(false);
	}

	Microsoft::WRL::ComPtr<ID3D12RootSignature> signature;
	hr = device_->CreateRootSignature(0, signatureBlob->GetBufferPointer(), signatureBlob->GetBufferSize(), IID_PPV_ARGS(&signature));
	assert(SUCCEEDED(hr));
	rootSignatureTable_.emplace(name, signature);
}

void PipelineStateManager::CreatePSO(const std::string& psoName, const std::string& rootSignatureName, const PSODesc& psoDesc, const D3D12_INPUT_LAYOUT_DESC& inputLayoutDesc, VertexLayout vertexLayout) {
	if (!rootSignatureTable_.contains(rootSignatureName)) {
		Logger::Log("Missing root signature: " + rootSignatureName + "\n");
		return;
	}

	assert(!psoTable_.contains(psoName));
	if (vertexShaderCache_.find(psoDesc.vsPath) == vertexShaderCache_.end()) {
		vertexShaderCache_[psoDesc.vsPath] = CompileShader(psoDesc.vsPath, L"vs_6_0", ctx_.dxcUtils, ctx_.dxcCompiler, ctx_.includeHandler);
	}

	if (pixelShaderCache_.find(psoDesc.psPath) == pixelShaderCache_.end()) {
		pixelShaderCache_[psoDesc.psPath] = CompileShader(psoDesc.psPath, L"ps_6_0", ctx_.dxcUtils, ctx_.dxcCompiler, ctx_.includeHandler);
	}

	const Microsoft::WRL::ComPtr<IDxcBlob>& vsBlob = vertexShaderCache_.at(psoDesc.vsPath);
	const Microsoft::WRL::ComPtr<IDxcBlob>& psBlob = pixelShaderCache_.at(psoDesc.psPath);
	if (!vsBlob || !psBlob) {
		return;
	}

	D3D12_BLEND_DESC blendDesc{};
	blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
	blendDesc.RenderTarget[0].BlendEnable = psoDesc.blendEnable;
	if (psoDesc.blendEnable) {
		D3D12_RENDER_TARGET_BLEND_DESC& target = blendDesc.RenderTarget[0];
		switch (psoDesc.blendMode) {
		case BlendMode::kNormal:
			target.SrcBlend = D3D12_BLEND_SRC_ALPHA;
			target.DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
			target.BlendOp = D3D12_BLEND_OP_ADD;
			break;
		case BlendMode::kAdd:
			target.SrcBlend = D3D12_BLEND_SRC_ALPHA;
			target.DestBlend = D3D12_BLEND_ONE;
			target.BlendOp = D3D12_BLEND_OP_ADD;
			break;
		case BlendMode::kSubtract:
			target.SrcBlend = D3D12_BLEND_SRC_ALPHA;
			target.DestBlend = D3D12_BLEND_ONE;
			target.BlendOp = D3D12_BLEND_OP_REV_SUBTRACT;
			break;
		case BlendMode::kMultiply:
			target.SrcBlend = D3D12_BLEND_ZERO;
			target.DestBlend = D3D12_BLEND_SRC_COLOR;
			target.BlendOp = D3D12_BLEND_OP_ADD;
			break;
		case BlendMode::kScreen:
			target.SrcBlend = D3D12_BLEND_ONE;
			target.DestBlend = D3D12_BLEND_INV_SRC_COLOR;
			target.BlendOp = D3D12_BLEND_OP_ADD;
			break;
		default:
			Logger::Log("Unsupported PSO blend mode\n");
			return;
		}

		blendDesc.RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_ONE;
		blendDesc.RenderTarget[0].DestBlendAlpha = D3D12_BLEND_INV_SRC_ALPHA;
		blendDesc.RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;
	}

	D3D12_RASTERIZER_DESC rasterizerDesc{};
	rasterizerDesc.CullMode = psoDesc.cullMode;
	rasterizerDesc.FillMode = psoDesc.fillMode ? D3D12_FILL_MODE_SOLID : D3D12_FILL_MODE_WIREFRAME;
	rasterizerDesc.DepthClipEnable = true;
	D3D12_DEPTH_STENCIL_DESC depthDesc{};
	depthDesc.DepthEnable = psoDesc.depthEnable;
	depthDesc.DepthWriteMask = psoDesc.depthWrite ? D3D12_DEPTH_WRITE_MASK_ALL : D3D12_DEPTH_WRITE_MASK_ZERO;
	depthDesc.DepthFunc = psoDesc.depthFunc;
	D3D12_GRAPHICS_PIPELINE_STATE_DESC desc{};
	desc.pRootSignature = GetRootSignatureByName(rootSignatureName).Get();
	desc.InputLayout = inputLayoutDesc;
	desc.VS = { vsBlob->GetBufferPointer(), vsBlob->GetBufferSize() };
	desc.PS = { psBlob->GetBufferPointer(), psBlob->GetBufferSize() };
	desc.BlendState = blendDesc;
	desc.RasterizerState = rasterizerDesc;
	desc.NumRenderTargets = 1;
	desc.RTVFormats[0] = psoDesc.rtvFormat;
	desc.PrimitiveTopologyType = psoDesc.topologyType;
	desc.SampleDesc.Count = 1;
	desc.SampleMask = D3D12_DEFAULT_SAMPLE_MASK;
	desc.DepthStencilState = depthDesc;
	desc.DSVFormat = psoDesc.depthEnable ? DXGI_FORMAT_D24_UNORM_S8_UINT : DXGI_FORMAT_UNKNOWN;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> pso;
	const HRESULT hr = device_->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&pso));
	assert(SUCCEEDED(hr));
	psoTable_.emplace(psoName, pso);
	psoRootSignatures_.emplace(psoName, rootSignatureName);
	psoInfo_.emplace(psoName, PSOInfo{ psoDesc.isTransparent, psoDesc.isInternalPass, psoDesc.fillMode,
		psoDesc.depthWrite, psoDesc.blendEnable, vertexLayout,
		inputLayoutDesc.NumElements != 0 && psoDesc.topologyType == D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE, psoDesc.blendMode });
	const PSOHandle handle{ static_cast<uint32_t>(psoByHandle_.size()) };
	handlesByName_.emplace(psoName, handle);
	psoByHandle_.push_back(pso.Get());
	rootSignatureByHandle_.push_back(GetRootSignatureByName(rootSignatureName).Get());
	rootNameByHandle_.push_back(rootSignatureName);
	infoByHandle_.push_back(psoInfo_.at(psoName));
	Logger::Log(std::format("Create PSO {}\n", psoName));
}

Microsoft::WRL::ComPtr<IDxcBlob> PipelineStateManager::CompileShader(const std::wstring& filePath, const wchar_t* profile, const Microsoft::WRL::ComPtr<IDxcUtils>& dxcUtils, const Microsoft::WRL::ComPtr<IDxcCompiler3>& dxcCompiler, const Microsoft::WRL::ComPtr<IDxcIncludeHandler>& includeHandler) {
	Logger::Log(ConvertString(std::format(L"Begin CompileShader,path:{},profile:{}\n", filePath, profile)));
	Microsoft::WRL::ComPtr<IDxcBlobEncoding> source;
	HRESULT hr = dxcUtils->LoadFile(filePath.c_str(), nullptr, &source);
	if (FAILED(hr) || !source) {
		Logger::Log("Failed to load shader: " + ConvertString(filePath) + "\n");
		return {};
	}

	DxcBuffer buffer{ source->GetBufferPointer(), source->GetBufferSize(), DXC_CP_UTF8 };
#if defined(NDEBUG)
	// Releaseではデバッグ情報を埋め込まず、シェーダーを最適化する。
	LPCWSTR arguments[] = { filePath.c_str(), L"-E", L"main", L"-T", profile, L"-O3", L"-Zpr" };
#else
	// Debug/Developmentではソースを追えるようにし、最適化を無効にする。
	LPCWSTR arguments[] = { filePath.c_str(), L"-E", L"main", L"-T", profile, L"-Zi", L"-Qembed_debug", L"-Od", L"-Zpr" };
#endif
	Microsoft::WRL::ComPtr<IDxcResult> result;
	hr = dxcCompiler->Compile(&buffer, arguments, _countof(arguments), includeHandler.Get(), IID_PPV_ARGS(&result));
	if (FAILED(hr) || !result) {
		Logger::Log("Failed to invoke shader compiler: " + ConvertString(filePath) + "\n");
		return {};
	}

	Microsoft::WRL::ComPtr<IDxcBlobUtf8> error;
	result->GetOutput(DXC_OUT_ERRORS, IID_PPV_ARGS(&error), nullptr);
	if (error != nullptr && error->GetStringLength() != 0) {
		Logger::Log(error->GetStringPointer());
	}

	HRESULT compileStatus = E_FAIL;
	if (FAILED(result->GetStatus(&compileStatus)) || FAILED(compileStatus)) {
		Logger::Log("Failed to compile shader: " + ConvertString(filePath) + "\n");
		return {};
	}

	Microsoft::WRL::ComPtr<IDxcBlob> blob;
	hr = result->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(&blob), nullptr);
	if (FAILED(hr) || !blob) {
		Logger::Log("Shader compiler produced no object: " + ConvertString(filePath) + "\n");
		return {};
	}

	return blob;
}

D3D12_INPUT_LAYOUT_DESC PipelineStateManager::Object3DInputLayout() {
	static const D3D12_INPUT_ELEMENT_DESC elements[] = {
		{"POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT},
		{"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT},
		{"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT},
	};

	return { elements, _countof(elements) };
}

D3D12_INPUT_LAYOUT_DESC PipelineStateManager::PositionNormalInputLayout() {
	static const D3D12_INPUT_ELEMENT_DESC elements[] = {
		{"POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT},
		{"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT},
	};

	return { elements, _countof(elements) };
}

D3D12_INPUT_LAYOUT_DESC PipelineStateManager::LineInputLayout() {
	static const D3D12_INPUT_ELEMENT_DESC elements[] = {
		{"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT},
		{"COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT},
	};

	return { elements, _countof(elements) };
}

} // namespace NemoEngine
