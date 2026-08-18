#pragma once
#include "Engine/NemoEngine.h"

// Enemyを削除した現在は、既存のPlayer/FollowCameraとの接続だけを保つ空のロックオン。
// Bossを実装した時点で、対象の設定処理をここへ置き換える。
class LockOn {
public:
	void Initialize() {}
	bool ExistTarget() const { return false; }
	NemoEngine::Vector3 GetTargetPosition() const { return {}; }
};
