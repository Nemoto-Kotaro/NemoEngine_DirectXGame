#pragma once
#include <cstdint>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl.h>
#include <dxcapi.h>
#include <Windows.h>
#include <vector>
#include <string>

#include "Engine/Math/Math.h"

namespace NemoEngine {

enum class RenderDimension {
	Render2D,
	Render3D
};

struct DirectionalLightData {
	Vector4 color_ = { 1.0f,1.0f,1.0f,1.0f };
	Vector3 direction_ = { 0.0f,-1.0f,0.0f };
	float intensity_ = 1.0f;
};

struct FrameBuffer {
	DirectionalLightData directionalLight;//16バイト
	float time;         // 4バイト
	float padding[3];   // 12バイト（合計16バイトに合わせる余白）
};

enum class VertexLayout : uint32_t {
	PositionUVNormal,
	PositionNormal,
	LinePositionColor,
};

// UVありモデル用の頂点データ
struct VertexData {
	Vector4 position = { 0.0f,0.0f,0.0f,0.0f };
	Vector2 texcoord = { 0.0f,0.0f };
	Vector3 normal = { 0.0f,0.0f, 0.0f };
};

// UVなしモデル用の頂点データ
struct VertexPositionNormal {
	Vector4 position = { 0.0f,0.0f,0.0f,0.0f };
	Vector3 normal = { 0.0f,0.0f,0.0f };
};

struct LineVertex {
	Vector3 position = { 0.0f,0.0f,0.0f };
	Vector4 color = { 1.0f,1.0f,1.0f,1.0f };
};

//マテリアル
struct MaterialData {
	Vector4 color;
	int32_t enableLighting;
	float padding[3];
	Matrix4x4 uvTransform;
};

//トランスフォーメーションマトリクス
struct TransformationMatrix {
	Matrix4x4 wvp;
	Matrix4x4 world;
};


//マテリアルデータ
struct MaterialLoadData {
	std::string textureFilePath;
	Vector4 color;
};



struct MeshResource {
	VertexLayout vertexLayout_ = VertexLayout::PositionUVNormal;
	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_;
	D3D12_INDEX_BUFFER_VIEW indexBufferView_;
	VertexData* vertexData_ = nullptr;
	uint32_t* indexData_ = nullptr;
	uint32_t indexCount = 0;
};

struct MaterialResource {
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource;
	MaterialData* materialData = nullptr;
	MaterialData materialCPUData;
	bool isDirty;
};


struct WindowSize {
	int32_t width;
	int32_t height;
};

// アプリケーション起動時の画面設定
struct EngineSettings {
	// ゲーム内の描画解像度
	WindowSize resolution = { 1920, 1080 };
	// ウィンドウのクライアント領域のサイズ（フルスクリーン時はモニターサイズになる）
	WindowSize windowSize = { 1920, 1080 };
	// true: モニター全体にボーダーレス表示
	bool isFullscreen = false;
	// タイトルバーに表示する名前
	std::wstring windowTitle = L"CG2";
};

enum RenderLayer : uint32_t {
	Layer_None = 0,              //どこにも属さない（非表示）
	Layer_Object = 1 << 0,      //<-通常の3Dオブジェクト / 背景など
	Layer_UI = 1 << 1,           //2DのUIやテキスト
	Layer_ImGuiWindow = 1 << 2,  //ImGuiのサブウィンドウ（レンダーテクスチャ用）使うんか？
	Layer_Player = 1 << 3,       //プレイヤー（特殊な処理用）
	Layer_Enemy = 1 << 4,        //敵（特殊な処理用）

	Layer_All = 0xFFFFFFFF //ぜんぶ
};





struct ShaderCompilerContext {
	IDxcUtils* dxcUtils = nullptr;
	IDxcCompiler3* dxcCompiler = nullptr;
	IDxcIncludeHandler* includeHandler = nullptr;
};

struct FrameContext {
	uint32_t index;
	Microsoft::WRL::ComPtr<ID3D12Resource> backBuffer;
	Microsoft::WRL::ComPtr<ID3D12CommandAllocator> commandAllocator;
	Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList;
	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle;
	uint64_t fenceValue = 0;
};




} // namespace NemoEngine
