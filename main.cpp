#include "Engine/NemoEngine.h"
#include "Game/Scene/TitleScene.h"
#include "Game/Scene/GameScene.h"
#include "Game/Initialize/InitializeGame.h"


int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {

	//=========エンジンの初期化設定=========

	NemoEngine::EngineSettings settings{
		.resolution = { 1920, 1080 }, // ゲーム内の描画解像度
		.windowSize = { 1920, 1080 }, // ウィンドウのクライアント領域のサイズ
		.isFullscreen = false,        // true にするとフルスクリーン表示
		.windowTitle = L"LE2A_19_ネモト_コタロウ_だるまチャレンジ",         // タイトルバーに表示する名前
	};

	NemoEngine::Initialize(settings);

	//=============ゲームを処理する=============

	//開始するシーンを指定
	NemoEngine::ChangeScene(std::make_unique<TitleScene>());

	InitializeGame();

	NemoEngine::Ran();

	NemoEngine::Finalize();

#pragma endregion

	return 0;
}

