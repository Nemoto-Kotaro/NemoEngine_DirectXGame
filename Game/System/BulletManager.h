#pragma once
#include "Engine/NemoEngine.h"
#include "../Object/Bullet/PlayerBullet.h"
#include "../Object/Bullet/EnemyBullet.h"
#include "../Object//Player/PlayerContext.h"
#include <memory>
#include <list>

class BulletManager {
public:
	void AddPlayerBullet(std::unique_ptr<PlayerBullet> bullet);
	void AddEnemyBullet(std::unique_ptr<EnemyBullet> bullet);

	void Update();
	void Draw();

private:
	PlayerContextData playerData_;
	std::list<std::unique_ptr<PlayerBullet>> playerBullets_;
	std::list<std::unique_ptr<EnemyBullet>> enemyBullets_;
public:
	const std::list<std::unique_ptr<PlayerBullet>>& GetPlayerBullets() const {return playerBullets_;}
	const std::list<std::unique_ptr<EnemyBullet>>& GetEnemyBullets() const {return enemyBullets_;}
	void SetPlayerData(const PlayerContextData& playerData) { playerData_ = playerData; };
};