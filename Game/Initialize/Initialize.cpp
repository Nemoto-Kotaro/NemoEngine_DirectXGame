#include "Initialize.h"
#include "Engine/NemoEngine.h"

void InitializeGame() {

	//BTの読み込み将来的にJsonで読み込めるようにすること
	NemoEngine::RegisterBehaviorTree("Enemy", "resources/AIAssets/BT.json");
	NemoEngine::RegisterBehaviorTree("Player", "resources/AIAssets/Player.json");
}