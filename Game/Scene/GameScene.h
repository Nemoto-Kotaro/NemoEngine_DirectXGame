#pragma once
#include <NemoEngine/Scene/BaseScene/BaseScene.h>
#include <NemoEngine/NemoEngine.h>
#include "Game/Object/World/SkyDome.h"
#include "Game/Object/World/Ground.h"

// Enemyを抜いた戦闘用GameScene。Player、Camera、World、Bossをここで管理する。
class GameScene : public NemoEngine::BaseScene {
public:

private:
	//=============シーン処理=============

	void Initialize() override;
	void Update() override;
	void PostUpdate() override;
	void Draw() override;

};
