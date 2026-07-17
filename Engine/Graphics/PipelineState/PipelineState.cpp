#include "PipelineState.h"
#include <cassert>

#include "Engine/Graphics/DirectXCommon/DirectXCommon.h"
#include "Engine/Logger/Logger.h"

//==================================
//イニシャライズ
//==================================



namespace NemoEngine {

void PipelineStateManager::Initialize(ID3D12Device* device, const ShaderCompilerContext& ctx) {
	Logger::Log("PipelineStateManager::SceneInitialize STRAT\n");

	device_ = device;
	ctx_ = ctx;
	BuildRootSignature();
	InitializeAllPSOs();

	Logger::Log("PipelineStateManager::SceneInitialize END\n");
}



void PipelineStateManager::Reset() {

}


//生み出すPSO
void PipelineStateManager::InitializeAllPSOs() {
	PSODesc opaqueDesc;
	//vsとpsだけ変更、あとは大体初期値
	opaqueDesc.vsPath = L"Shaders/Object3d.VS.hlsl";
	opaqueDesc.psPath = L"Shaders/Opaque.PS.hlsl";
	opaqueDesc.cullMode = D3D12_CULL_MODE_BACK;
	CreatePSO(PSOType::Opaque, opaqueDesc, Object3DInputLayout());

	PSODesc transparentDesc;
	transparentDesc.vsPath = L"Shaders/Object3d.VS.hlsl";
	transparentDesc.psPath = L"Shaders/Transparent.PS.hlsl";
	transparentDesc.isTransparent = true;
	transparentDesc.blendEnable = true;
	transparentDesc.depthEnable = true;
	transparentDesc.depthWrite = true;
	CreatePSO(PSOType::Transparent, transparentDesc, Object3DInputLayout());

	PSODesc lineDesc;
	lineDesc.vsPath = L"Shaders/Line/Line.VS.hlsl";
	lineDesc.psPath = L"Shaders/Line/Line.PS.hlsl";
	lineDesc.typologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE;
	CreatePSO(PSOType::Line, lineDesc, LineInputLayout());

	PSODesc spiralTunnelDesc;
	spiralTunnelDesc.vsPath = L"Shaders/Object3d.VS.hlsl";
	spiralTunnelDesc.psPath = L"Shaders/SpiralTunnel.PS.hlsl";
	CreatePSO(PSOType::SpiralTunnel, spiralTunnelDesc, Object3DInputLayout());
}


//==================================
//ルートシグネイチャの生成
//==================================

void PipelineStateManager::BuildRootSignature() {
	//========RootSignature作成=========

	D3D12_ROOT_SIGNATURE_DESC descriptionRootSignature{};
	descriptionRootSignature.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

	//DescriptorRangeで設定
	D3D12_DESCRIPTOR_RANGE descriptorRange[1] = {};
	descriptorRange[0].BaseShaderRegister = 0;//0から始まる
	descriptorRange[0].NumDescriptors = 8;//数は1つ
	descriptorRange[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;//SRVを使う
	descriptorRange[0].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;//オフセットを自動計算

	//RootParameter作成,複数設定できるので配列
	D3D12_ROOT_PARAMETER rootParameters[4] = {};
	rootParameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;//CBVを使う
	rootParameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;//PixelShaderで使う
	rootParameters[0].Descriptor.ShaderRegister = 0;//レジスタ番号b0

	rootParameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;//CBVを使う
	rootParameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;//VertexShaderで使う
	rootParameters[1].Descriptor.ShaderRegister = 1;//レジスタ番号b1

	rootParameters[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;//DescriptorTableを使う
	rootParameters[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;//PixelShaderで使う
	rootParameters[2].DescriptorTable.pDescriptorRanges = descriptorRange;//Tableの中身の配列を指定
	rootParameters[2].DescriptorTable.NumDescriptorRanges = _countof(descriptorRange);//Tableで利用する数


	rootParameters[3].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;//CBVを使う
	rootParameters[3].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;//PixelShaderで使う
	rootParameters[3].Descriptor.ShaderRegister = 2;//レジスタ番号b2

	descriptionRootSignature.pParameters = rootParameters;//ルートパラメータ配列へのポインタ
	descriptionRootSignature.NumParameters = _countof(rootParameters);//配列の長さ

	//Samplerの設定
	D3D12_STATIC_SAMPLER_DESC staticSamplers[2] = {};
	staticSamplers[0].Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
	staticSamplers[0].AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
	staticSamplers[0].AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
	staticSamplers[0].AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
	staticSamplers[0].ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
	staticSamplers[0].MaxLOD = D3D12_FLOAT32_MAX;
	staticSamplers[0].ShaderRegister = 0;                             // register(s0)
	staticSamplers[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

	// s1: ポイントフィルタ（ドット絵やUI、テクスチャの画素をクッキリ出したい用）
	staticSamplers[1].Filter = D3D12_FILTER_MIN_MAG_MIP_POINT;       // ★POINTフィルタ
	staticSamplers[1].AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
	staticSamplers[1].AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
	staticSamplers[1].AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
	staticSamplers[1].ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
	staticSamplers[1].MaxLOD = D3D12_FLOAT32_MAX;
	staticSamplers[1].ShaderRegister = 1;                             // register(s1)
	staticSamplers[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

	descriptionRootSignature.pStaticSamplers = staticSamplers;
	descriptionRootSignature.NumStaticSamplers = _countof(staticSamplers);


	//シリアライズしてバイナリにする
	Microsoft::WRL::ComPtr<ID3DBlob> signatureBlob = nullptr;
	Microsoft::WRL::ComPtr<ID3DBlob> errorBlob = nullptr;
	HRESULT hr = D3D12SerializeRootSignature(&descriptionRootSignature,
		D3D_ROOT_SIGNATURE_VERSION_1, &signatureBlob, &errorBlob);
	if (FAILED(hr)) {
		Logger::Log(reinterpret_cast<char*>(errorBlob->GetBufferPointer()));
		assert(false);
	}

	//バイナリをもとに生成
	hr = device_->CreateRootSignature(0, signatureBlob->GetBufferPointer(),
		signatureBlob->GetBufferSize(), IID_PPV_ARGS(&rootSignature_));
	assert(SUCCEEDED(hr));

}


//==================================
//PSOの生成
//==================================


void  PipelineStateManager::CreatePSO(PSOType psoId, const PSODesc& psoDesc, const D3D12_INPUT_LAYOUT_DESC& inputLayoutDesc) {

	if (psoTable_.count(psoId) > 0) {
		// すでに登録されている場合はログを出してアサートで停止
		Logger::Log(std::format("[Error] PSO ID {} is already in use\n", static_cast<int>(psoId)));
		assert(false && "PSO ID duplicated!");
	}

	//========PSOの設定=========



	//シェーダーをコンパイルする
	Microsoft::WRL::ComPtr<IDxcBlob> vsBlob_ = CompileShader(psoDesc.vsPath, L"vs_6_0",
		ctx_.dxcUtils, ctx_.dxcCompiler, ctx_.includeHandler);
	assert(vsBlob_ != nullptr);

	Microsoft::WRL::ComPtr<IDxcBlob> psBlob_ = CompileShader(psoDesc.psPath, L"ps_6_0",
		ctx_.dxcUtils, ctx_.dxcCompiler, ctx_.includeHandler);

	assert(psBlob_ != nullptr);


	//BlendState
	D3D12_BLEND_DESC blendDesc{};
	//全ての色要素を書きこむ
	blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;

	if (psoDesc.blendEnable) {
		//ブレンド機能を有効にする
		blendDesc.RenderTarget[0].BlendEnable = TRUE;

		// 【カラー（RGB）の混ぜ方】byGemini説明
		// 新しい色に「自分のアルファ値」を掛け算する
		blendDesc.RenderTarget[0].SrcBlend = D3D12_BLEND_SRC_ALPHA;
		// 背景の色に「1.0 - 自分のアルファ値」を掛け算する
		blendDesc.RenderTarget[0].DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
		// 計算した2つの色を「足し算（ADD）」する
		blendDesc.RenderTarget[0].BlendOp = D3D12_BLEND_OP_ADD;

		//アルファ値の混ぜ方設定
		blendDesc.RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_ONE;
		blendDesc.RenderTarget[0].DestBlendAlpha = D3D12_BLEND_ONE;
		blendDesc.RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;
	} else {
		// blendEnable が false の時は、混ぜずに上書き（過去コードと同じ）
		blendDesc.RenderTarget[0].BlendEnable = FALSE;
	}


	//RasterizerState
	D3D12_RASTERIZER_DESC rasterizerDesc{};
	//裏面を表示しない
	rasterizerDesc.CullMode = psoDesc.cullMode;
	//三角形の中を塗りつぶす
	rasterizerDesc.FillMode = psoDesc.FillMode ? D3D12_FILL_MODE_SOLID : D3D12_FILL_MODE_WIREFRAME;
	rasterizerDesc.DepthClipEnable = true;


	//DepthStencilStateの設定
	D3D12_DEPTH_STENCIL_DESC depthStencilDesc{};
	//depthの機能を有効化する
	depthStencilDesc.DepthEnable = psoDesc.depthEnable;
	//書き込みする
	depthStencilDesc.DepthWriteMask = psoDesc.depthWrite ? D3D12_DEPTH_WRITE_MASK_ALL : D3D12_DEPTH_WRITE_MASK_ZERO;
	//近ければ描画される
	depthStencilDesc.DepthFunc = psoDesc.depthFunc;

	//========PSOの生成=========

	D3D12_GRAPHICS_PIPELINE_STATE_DESC graphicPipelineStateDesc{};
	graphicPipelineStateDesc.pRootSignature = rootSignature_.Get();
	graphicPipelineStateDesc.InputLayout = inputLayoutDesc;
	graphicPipelineStateDesc.VS = { vsBlob_->GetBufferPointer(), vsBlob_->GetBufferSize() };
	graphicPipelineStateDesc.PS = { psBlob_->GetBufferPointer(),psBlob_->GetBufferSize() };
	graphicPipelineStateDesc.BlendState = blendDesc;
	graphicPipelineStateDesc.RasterizerState = rasterizerDesc;

	//書きこむRTVの情報
	graphicPipelineStateDesc.NumRenderTargets = 1;
	graphicPipelineStateDesc.RTVFormats[0] = psoDesc.rtvFormat;
	//利用する形状のタイプ。三角形
	graphicPipelineStateDesc.PrimitiveTopologyType = psoDesc.typologyType;
	//色の打ち込み方の設定（気にしなくてもいい）
	graphicPipelineStateDesc.SampleDesc.Count = 1;
	graphicPipelineStateDesc.SampleMask = D3D12_DEFAULT_SAMPLE_MASK;
	//DSVの設定
	graphicPipelineStateDesc.DepthStencilState = depthStencilDesc;
	graphicPipelineStateDesc.DSVFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;

	//実際に生成
	Microsoft::WRL::ComPtr<ID3D12PipelineState> pso;
	HRESULT hr = device_->CreateGraphicsPipelineState(&graphicPipelineStateDesc, IID_PPV_ARGS(&pso));
	assert(SUCCEEDED(hr));
	Logger::Log(std::format("Create PSO ID{} \n", static_cast<int>(psoId)));

	psoTable_[psoId] = pso;

	//設定を記憶しておく
	PSOInfo psoInfo;
	psoInfo.isTransparent = psoDesc.isTransparent;
	psoInfo.blend = psoDesc.blendEnable;
	psoInfo.depthWrite = psoDesc.depthWrite;
	psoInfo.isFill = psoDesc.FillMode;

	psoInfo_[psoId] = psoInfo;
}

//==================================
//コンパイルシェーダー
//==================================

Microsoft::WRL::ComPtr<IDxcBlob> PipelineStateManager::CompileShader(const std::wstring& filePath, const wchar_t* profile,
	const Microsoft::WRL::ComPtr<IDxcUtils>& dxcUtils, const Microsoft::WRL::ComPtr<IDxcCompiler3>& dxcCompiler, const Microsoft::WRL::ComPtr<IDxcIncludeHandler>& includeHandler) {
	//hlslファイルを読み込む

	//シェーダーをコンパイルする旨をログに出す
	Logger::Log(ConvertString(std::format(L"Begin CompileShader,path:{},profile:{}\n", filePath, profile)));
	//hlslファイルを読む
	Microsoft::WRL::ComPtr<IDxcBlobEncoding> shaderSource = nullptr;
	HRESULT hr = dxcUtils->LoadFile(filePath.c_str(), nullptr, &shaderSource);
	//読めないなら止める
	assert(SUCCEEDED(hr));
	//読み込んだファイル内容を設定する
	DxcBuffer shaderSourceBuffer;
	shaderSourceBuffer.Ptr = shaderSource->GetBufferPointer();
	shaderSourceBuffer.Size = shaderSource->GetBufferSize();
	shaderSourceBuffer.Encoding = DXC_CP_UTF8;

	//Compileする
	LPCWSTR arguments[] = {
		filePath.c_str(),
		L"-E",L"main",
		L"-T",profile,
		L"-Zi",L"-Qembed_debug",
		L"-Od",
		L"-Zpr"
	};

	//実際にShaderをコンパイルする
	Microsoft::WRL::ComPtr<IDxcResult> shaderResult = nullptr;
	hr = dxcCompiler->Compile(
		&shaderSourceBuffer,
		arguments,
		_countof(arguments),
		includeHandler.Get(),
		IID_PPV_ARGS(&shaderResult)
	);
	//コンパイルエラーでなくDxcが起動できない致命的な問題
	assert(SUCCEEDED(hr));

	Microsoft::WRL::ComPtr<IDxcBlobUtf8> shaderError = nullptr;
	shaderResult->GetOutput(DXC_OUT_ERRORS, IID_PPV_ARGS(&shaderError), nullptr);
	if (shaderError != nullptr && shaderError->GetStringLength() != 0) {
		Logger::Log(shaderError->GetStringPointer());
		assert(false);
	}

	//コンパイル結果を受け取って返す

	//コンパイル結果から実行用のバイナリ部分を取得
	Microsoft::WRL::ComPtr<IDxcBlob> shaderBlob = nullptr;
	hr = shaderResult->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(&shaderBlob), nullptr);
	assert(SUCCEEDED(hr));
	Logger::Log(ConvertString(std::format(L"Compile Succeeded, path:{},profile:{}\n", filePath, profile)));

	return shaderBlob;
}


D3D12_INPUT_LAYOUT_DESC PipelineStateManager::Object3DInputLayout() {
	//InputLayout
	static const D3D12_INPUT_ELEMENT_DESC inputElementDescs[] = {
	{"POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT,  0,D3D12_APPEND_ALIGNED_ELEMENT},
	{"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT},
	{"NORMAL",   0, DXGI_FORMAT_R32G32B32_FLOAT, 0,D3D12_APPEND_ALIGNED_ELEMENT},
	};

	D3D12_INPUT_LAYOUT_DESC inputLayoutDesc{};
	inputLayoutDesc.pInputElementDescs = inputElementDescs;
	inputLayoutDesc.NumElements = _countof(inputElementDescs);

	return inputLayoutDesc;
}

D3D12_INPUT_LAYOUT_DESC PipelineStateManager::LineInputLayout() {
	static const D3D12_INPUT_ELEMENT_DESC inputElementDescs[] = {
		{"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,D3D12_APPEND_ALIGNED_ELEMENT},
		{"COLOR",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,D3D12_APPEND_ALIGNED_ELEMENT},
	};

	D3D12_INPUT_LAYOUT_DESC inputLayoutDesc{};
	inputLayoutDesc.pInputElementDescs = inputElementDescs;
	inputLayoutDesc.NumElements = _countof(inputElementDescs);

	return inputLayoutDesc;
}

} // namespace NemoEngine