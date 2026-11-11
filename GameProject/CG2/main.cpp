#include <NemoEngine/NemoEngine.h>
#include "Game/Config/EngineConfig.h"
#include "Game/Initialize/InitializeGame.h"

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	NemoEngine::Initialize(CreateEngineSettings());

	InitializeGame();
	//=============ゲームを処理する=============
	//開始するシーンを指定
	if (!NemoEngine::ChangeScene("Game")) {
		NemoEngine::Finalize();
		return 1;
	}
	NemoEngine::Ran();
	NemoEngine::Finalize();
	return 0;
}

