#include <NemoEngine/NemoEngine.h>
#include "Game/Config/EngineConfig.h"
#include "Game/Scene/GameScene.h"
#include "Game/Scene/TitleScene.h"
#include "Game/Initialize/InitializeGame.h"

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	NemoEngine::Initialize(CreateEngineSettings());

	InitializeGame();
	//=============ゲームを処理する=============
	//開始するシーンを指定
#if defined(_DEBUG) || defined(NEMO_DEV_TOOLS)
	NemoEngine::ChangeScene(std::make_unique<GameScene>());
#else
	NemoEngine::ChangeScene(std::make_unique<TitleScene>());
#endif
	NemoEngine::Ran();
	NemoEngine::Finalize();
	return 0;
}

