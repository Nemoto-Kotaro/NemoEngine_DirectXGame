#include "Engine/NemoEngine.h"
#include "Game/Scene/GameScene.h"
#include "Game/Scene/CG2Demo.h"
#include "Game/Initialize/InitializeGame.h"


int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {

	//=========エンジンの初期化設定=========

	//解像度
	NemoEngine::WindowSize resolution_ = { 1920,1080 };

	//OSウィンドウサイズ
	NemoEngine::WindowSize windowSize = { 2400,1350 };


	NemoEngine::Initialize(resolution_, windowSize);

	//=============ゲームを処理する=============

	//開始するシーンを指定
	NemoEngine::ChangeScene(std::make_unique<CG2Demo>());

	InitializeGame();

	NemoEngine::Ran();

	NemoEngine::Finalize();

#pragma endregion

	return 0;
}

