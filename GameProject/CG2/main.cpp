#include <NemoEngine/NemoEngine.h>
#include "Game/Config/EngineConfig.h"
#include "Game/Scene/GameScene.h"
#include "Game/Initialize/InitializeGame.h"

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	NemoEngine::Initialize(CreateEngineSettings());

	InitializeGame();
	//=============ゲームを処理する=============
	//開始するシーンを指定
	NemoEngine::ChangeScene(std::make_unique<GameScene>());
	NemoEngine::Ran();
	NemoEngine::Finalize();
	return 0;
}

