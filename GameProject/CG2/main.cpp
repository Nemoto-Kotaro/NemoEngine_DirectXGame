#include <NemoEngine/NemoEngine.h>
#include "Game/Config/EngineConfig.h"
#include "Game/Initialize/InitializeGame.h"

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	NemoEngine::Initialize(CreateEngineSettings());

	InitializeGame();
	//=============ゲームを処理する=============
	NemoEngine::ChangeScene("Game");

	NemoEngine::Ran();
	NemoEngine::Finalize();
	return 0;
}

