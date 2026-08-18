#pragma once
#include "Game/Object/GameObject.h"
#include "Engine/NemoEngine.h"
#include <array>

// 現段階では「積まれた見た目」を担当するボス本体。
// コマのHP・吹き飛び・落下状態は、ここへ後から追加していく。
class Boss : public GameObject {
public:
	void Initialize();
	void Update() override {}
	void Draw() override;

private:
	void SetStackTransforms();

	static constexpr size_t kKomaCount = 3;
	// OBJを確認した実寸。通常コマは原点中心、頭コマは下端が原点から -0.525 の位置にある。
	static constexpr float kKomaHeight = 1.075f;
	static constexpr float kKomaHalfHeight = kKomaHeight * 0.5f;
	static constexpr float kHeadBottomFromOrigin = 0.525f;

	NemoEngine::Model komaModel_;
	NemoEngine::Model komaHeadModel_;
	std::array<NemoEngine::Transform, kKomaCount> komaTransforms_;
	NemoEngine::Transform headTransform_;
};
