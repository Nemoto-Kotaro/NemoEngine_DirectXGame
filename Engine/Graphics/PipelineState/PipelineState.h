#pragma once
#include <wrl.h>
#include <d3d12.h>
#include <dxcapi.h>
#include <string>
#include <unordered_map>
#include "Engine/Graphics/GraphicsComponent/GraphicsComponent.h"
#include "PSOType.h"

namespace NemoEngine {

enum RootSlot : uint32_t {
	kRootMaterial = 0,
	kRootTransform = 1,
	kRootTexture = 2,
	kRootFrame = 3,
};

struct PSOInfo {
	bool isTransparent;
	bool isFill;
	bool depthWrite;
	bool blend;
};

struct PSODesc {
	//これは入力必須
	std::wstring vsPath;
	std::wstring psPath;
	//ここから下は初期値あり
	D3D12_CULL_MODE cullMode = D3D12_CULL_MODE_BACK;//背面カリングの設定,BACkで裏面非表示、NONEで両表示
	bool isTransparent = false;//透明か。初期は不透明
	bool FillMode = true;//塗りつぶすか、基本塗りつぶす
	bool blendEnable = false;// ブレンド処理を有効化するか。trueでアルファブレンド等を行う
	bool depthEnable = true;//Depthをオンにするか。
	bool depthWrite = true;//深度バッファへの書き込み許可、不透明ならtrue,透明ならfalse
	D3D12_COMPARISON_FUNC depthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;//深度テストをするか,2dや背景になど
	D3D12_PRIMITIVE_TOPOLOGY_TYPE typologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;//描画の形。
	DXGI_FORMAT rtvFormat =DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;//基本SRGB,先頭のみ変更
};


class PipelineStateManager {
public:
	void Initialize(ID3D12Device* device, const ShaderCompilerContext& ctx);

	ID3D12PipelineState* GetPSO(PSOType psoId) const { return  psoTable_.at(psoId).Get(); }
	PSOInfo GetPSOInfo(PSOType psoId) const { return  psoInfo_.at(psoId); }
	ID3D12RootSignature* GetRootSignature() { return rootSignature_.Get(); }

	void Reset();
private:
	void BuildRootSignature();

	void InitializeAllPSOs();
	void CreatePSO(PSOType psoId, const PSODesc& psoDesc, const D3D12_INPUT_LAYOUT_DESC& inputLayoutDesc);
	D3D12_INPUT_LAYOUT_DESC Object3DInputLayout();
	D3D12_INPUT_LAYOUT_DESC LineInputLayout();

	//シェーダーのコンパイル
	Microsoft::WRL::ComPtr<IDxcBlob> CompileShader(const std::wstring& filePath, const wchar_t* profile,
		const Microsoft::WRL::ComPtr<IDxcUtils>& dxcUtils, const Microsoft::WRL::ComPtr<IDxcCompiler3>& dxcCompiler, const Microsoft::WRL::ComPtr<IDxcIncludeHandler>& includeHandler);

private:


	Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;

	//PSOを全てここに保存
	std::unordered_map<PSOType, Microsoft::WRL::ComPtr<ID3D12PipelineState>> psoTable_;
	std::unordered_map<PSOType, PSOInfo> psoInfo_;


	ID3D12Device* device_ = nullptr;
	ShaderCompilerContext ctx_;

};



} // namespace NemoEngine