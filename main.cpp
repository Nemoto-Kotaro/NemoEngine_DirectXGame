#include <NemoEngine/NemoEngine.h>
#include "Game/Scene/GameScene.h"
#include "Game/Bootstrap/InitializeGame.h"


int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {

	//=========エンジンの初期化設定=========

	NemoEngine::EngineSettings settings{
		.resolution = { 1280, 720 }, // ゲーム内の描画解像度
		.windowSize = { 1280, 720 }, // ウィンドウのクライアント領域のサイズ
		.isFullscreen = false,        // true にするとフルスクリーン表示
		.windowTitle = L"LE2A_21_ネモト_コタロウ",         // タイトルバーに表示する名前
		.swapChainBufferCount = 2,    // GPUフレーム数。2: ダブルバッファ、3: トリプルバッファ
	};

	NemoEngine::Initialize(settings);

	//=============ゲームを処理する=============

	//開始するシーンを指定
	NemoEngine::ChangeScene(std::make_unique<GameScene>());

	InitializeGame();

	NemoEngine::Ran();

	NemoEngine::Finalize();

#pragma endregion

	return 0;
}

