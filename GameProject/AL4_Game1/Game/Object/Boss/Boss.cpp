#define NOMINMAX
#include "Boss.h"
#include "Game/System/GameSound.h"
#include "Game/Camera/CameraArea.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <limits>
#include <numbers>

#ifdef USE_IMGUI
#include <imgui.h>
#endif

using namespace NemoEngine;

///==========================
// アクションの関数
///==========================

const Boss::StateFunctions Boss::stateTable_[] = {
	{&Boss::StartRoot, &Boss::UpdateRoot},
	{&Boss::StartIntro, &Boss::UpdateIntro},
	{&Boss::StartCircleRush, &Boss::UpdateCircleRush},
	{&Boss::StartSlash, &Boss::UpdateSlash},
	{&Boss::StartCubeCannon, &Boss::UpdateCubeCannon},
	{&Boss::StartState4, &Boss::UpdateState4},
	{&Boss::StartState5, &Boss::UpdateState5},
	{&Boss::StartState6, &Boss::UpdateState6},
	{&Boss::StartDefeat, &Boss::UpdateDefeat},
};

///==========================
// 基本処理
///==========================
void Boss::Initialize(const Vector3& position) {
	hitParticles_.Initialize({0.25f, 0.9f, 1.0f, 1.0f});
	damageFlashTimer_ = 0.0f;
	hp_ = kMaxHp;
	RegisterGlobalVariables();
	ApplyGlobalVariables();
	state_ = State::kRoot;
	baseTransform_ = {};
	baseTransform_.translate = position;
	GetTransform() = baseTransform_;
	SetModel(CreatePrimitiveModel(PrimitiveType::Cube));
	GetModel().GetMaterial(0).color = { 1.0f, 0.2f, 0.2f, 1.0f };

	returnPosition_ = ReturnPosition::kRight;
	for (size_t i = 0; i < boxes_.size(); ++i) {
		boxes_[i].Initialize({}, this);
		boxHomeTransforms_[i] = boxes_[i].GetBaseTransform();
		boxReturnTargetIndices_[i] = i;
		circleRushLayout_.GetTransforms()[i] = boxHomeTransforms_[i];
	}

	GenerateCircleRushLayout();
	circleRushLayout_.Initialize("Circle Rush Layout", boxes_[0].GetModel());
	slashLayout_.GetTransforms() = circleRushLayout_.GetTransforms();
	slashLayout_.Initialize("Slash", boxes_[0].GetModel());
	state5Layout_.GetTransforms() = circleRushLayout_.GetTransforms();
	state5Layout_.Initialize("State5", boxes_[0].GetModel());

	(this->*stateTable_[static_cast<size_t>(state_)].start)();
	GetTransform() = baseTransform_;
	for (auto& box : boxes_) {
		box.ApplyVisualTransform(GetTransform(), {});
	}
}

void Boss::TakeDamage(int32_t damage, bool isCharged, const Vector3& hitPosition) {
	if (state_ == State::kDefeat) {
		return;
	}

	if (damage > 0) {
		float strength = 1.0f;
		if (isCharged) {
			strength = 1.7f;
		}

		hitParticles_.Emit(hitPosition, strength);
		if (isCharged) {
			GameSound::Play(GameSound::Id::kChargedHit);
		} else {
			GameSound::Play(GameSound::Id::kHit);
		}

		damageFlashTimer_ = unchargedDamageFlashTime_;
		if (isCharged) {
			damageFlashTimer_ = chargedDamageFlashTime_;
			BossMotion::Shake(camera_, chargedDamageShakeTime_, chargedDamageShakeAmplitude_, chargedDamageShakeFrequency_);
		}
	}

#ifdef NEMO_DEV_TOOLS
	if (isHpLocked_) {
		return;
	}

#endif
	hp_ = std::max(0, hp_ - std::max(damage, 0));
}

void Boss::OnUpdate() {
	hitParticles_.Update();
	damageFlashTimer_ = std::max(damageFlashTimer_ - GetDeltaTime(), 0.0f);
	if (state_ == State::kRoot) {
		ApplyGlobalVariables();
		circleRushLayout_.ApplyGlobalVariables();
		slashLayout_.ApplyGlobalVariables();
		state5Layout_.ApplyGlobalVariables();
	}

	const size_t stateIndex = static_cast<size_t>(state_);
	if (stateIndex < std::size(stateTable_)) {
		(this->*stateTable_[stateIndex].update)();
	}

	const bool isFloating = state_ == State::kRoot || isBoxReturning_;
	if (isFloating) {
		normalWaveTimer_ += GetDeltaTime();
		normalWaveBlendTimer_ += GetDeltaTime();
	} else {
		normalWaveBlendTimer_ = 0.0f;
	}

	GetTransform() = baseTransform_;
	float bossWaveOffset = 0.0f;
	if (isFloating) {
		const float blend = BossMotion::GetProgress(normalWaveBlendTime_, normalWaveBlendTimer_, {SINE, EASE_OUT});
		bossWaveOffset = BossMotion::Wave(normalBossWaveAmplitude_, normalBossWavePeriodTime_, normalWaveTimer_) * blend;
		GetTransform().translate.y += bossWaveOffset;
	}

	for (size_t i = 0; i < boxes_.size(); ++i) {
		Vector3 offset;
		Transform parentTransform = GetTransform();
		if (isFloating && boxes_[i].IsParented()) {
			boxWaveBlendTimers_[i] += GetDeltaTime();
			const float blend = BossMotion::GetProgress(normalWaveBlendTime_, boxWaveBlendTimers_[i], {SINE, EASE_OUT});
			parentTransform.translate.y = baseTransform_.translate.y + bossWaveOffset * blend;
			offset.y = BossMotion::Wave(normalWaveAmplitude_, normalWavePeriodTime_, normalWaveTimer_, static_cast<float>(i) * normalWavePhaseStep_) * blend;
		} else {
			boxWaveBlendTimers_[i] = 0.0f;
		}

		if (state_ == State::kCubeCannon && i == cubeCannonLoadedBoxIndex_) {
			offset = cubeCannonChargeShakeOffset_;
		}

		boxes_[i].ApplyVisualTransform(parentTransform, offset);
		boxes_[i].Update();
	}

	DebugImGui();
}

void Boss::OnDraw() {
	hitParticles_.Draw();
	if (state_ == State::kDefeat) {
		for (size_t i = 0; i < boxes_.size(); ++i) {
			if (!defeatOutside_[i]) {
				boxes_[i].Draw();
			}

		}

		return;
	}

#ifdef NEMO_DEV_TOOLS
	Transform centerTransform = GetTransform();
	centerTransform.scale = { 0.15f, 0.15f, 0.15f };
	DrawModel(GetModel(), centerTransform);
	Transform returnMarker;
	returnMarker.scale = { 0.2f, 0.2f, 0.2f };
	for (const auto& position : returnPositions_) {
		returnMarker.translate = position;
		DrawModel(GetModel(), returnMarker);
	}

	if (isCenterLineVisible_) {
		const float centerX = (battleArea_.min.x + battleArea_.max.x) * 0.5f;
		DrawLine({centerX, battleArea_.min.y, baseTransform_.translate.z}, {centerX, battleArea_.max.y, baseTransform_.translate.z}, {0.3f, 0.7f, 1.0f, 1.0f});
	}

	if (isState5GuideVisible_ && (state_ == State::kRoot || state_ == State::kState5)) {
		const std::array<Vector3, 2> goals = {state5LeftRushPosition_, state5RightRushPosition_};
		for (size_t i = 0; i < goals.size(); ++i) {
			Vector3 bottom{goals[i].x, battleArea_.min.y, goals[i].z};
			const Vector3 lineHeight{0.0f, std::max(state5Radius_ * 2.0f, 1.0f), 0.0f};
			DrawLine(bottom, bottom + lineHeight, {0.2f, 1.0f, 0.3f, 1.0f});
			float offset = state5BrakeDistance_;
			if (i == 1) {
				offset = -offset;
			}

			bottom.x += offset;
			DrawLine(bottom, bottom + lineHeight, {1.0f, 0.6f, 0.1f, 1.0f});
		}
	}

#endif

	for (auto& box : boxes_) {
		box.Draw();
	}

	circleRushLayout_.DrawDebug(baseTransform_);
	slashLayout_.DrawDebug(baseTransform_);
	state5Layout_.DrawDebug(baseTransform_);
}

///==========================
// Root
///==========================

void Boss::StartRoot() {
	isBoxReturning_ = false;
	rootTimer_ = 0.0f;
	baseTransform_.rotation = QuaternionMath::Identity();
	UpdateRoot();
}

void Boss::UpdateRoot() {
	rootTimer_ += GetDeltaTime();
	baseTransform_.translate = returnPositions_[static_cast<size_t>(returnPosition_)];
	UpdateHomeTransforms();
	for (size_t i = 0; i < boxes_.size(); ++i) {
		boxes_[i].SetParented(true);
		boxes_[i].GetBaseTransform() = boxHomeTransforms_[boxReturnTargetIndices_[i]];
	}

#ifdef NEMO_DEV_TOOLS
	if (isRootWaiting_) {
		return;
	}

#endif
	if (rootTimer_ < normalWaitTime_) {
		return;
	}

	State nextAction;
	if (nextActionIndex_ < kActionOrder.size()) {
		nextAction = kActionOrder[nextActionIndex_];
		++nextActionIndex_;
	} else {
		std::array<State, kActionOrder.size()> candidates;
		size_t candidateCount = 0;
		for (const State action : kActionOrder) {
			if (action == previousActions_[0] || action == previousActions_[1]) {
				continue;
			}

			candidates[candidateCount] = action;
			++candidateCount;
		}

		const size_t selectedIndex = static_cast<size_t>(Random(0.0f, static_cast<float>(candidateCount)));
		nextAction = candidates[selectedIndex];
	}

	previousActions_[1] = previousActions_[0];
	previousActions_[0] = nextAction;
	ChangeState(nextAction);
}

///==========================
// Intro
///==========================

void Boss::StartIntro() {
	GameSound::Play(GameSound::Id::kBossMove);
	ApplyGlobalVariables();
	UpdateHomeTransforms();
	introPhase_ = IntroPhase::kWait;
	introTimer_ = 0.0f;
	isBoxReturning_ = false;
	normalWaveTimer_ = 0.0f;
	normalWaveBlendTimer_ = 0.0f;
	boxWaveBlendTimers_.fill(0.0f);
	baseTransform_.translate = returnPositions_[static_cast<size_t>(returnPosition_)];
	baseTransform_.rotation = QuaternionMath::Identity();
	introTargetTransform_ = baseTransform_;
	// Cube.objの頂点範囲は各軸±1なので、scaleがブロックの半幅になる。
	const Vector3 halfSize = boxHomeTransforms_[0].scale;
	introStackPosition_ = baseTransform_.translate;
	introStackPosition_.y = battleArea_.min.y + halfSize.y * baseTransform_.scale.y * 2.0f;
	baseTransform_.translate = introStackPosition_;
	for (size_t i = 0; i < boxes_.size(); ++i) {
		const size_t slot = boxReturnTargetIndices_[i];
		Transform stack = boxHomeTransforms_[slot];
		stack.translate = halfSize;
		if ((slot & 1) == 0) {
			stack.translate.x = -stack.translate.x;
		}

		if ((slot & 2) == 0) {
			stack.translate.y = -stack.translate.y;
		}

		if ((slot & 4) == 0) {
			stack.translate.z = -stack.translate.z;
		}

		introStackTransforms_[i] = stack;
		boxes_[i].SetParented(true);
		boxes_[i].GetBaseTransform() = stack;
	}
}

void Boss::UpdateIntro() {
	introTimer_ += GetDeltaTime();
	switch (introPhase_) {
	case IntroPhase::kWait: {
		if (introTimer_ >= introWaitTime_) {
			introTimer_ -= introWaitTime_;
			introPhase_ = IntroPhase::kRise;
		}

		break;
	}
	case IntroPhase::kRise: {
		baseTransform_.translate = BossMotion::Lerp(introStackPosition_, introTargetTransform_.translate, introRiseTime_, introTimer_, {SINE, EASE_OUT});
		for (size_t i = 0; i < boxes_.size(); ++i) {
			const Transform& home = boxHomeTransforms_[boxReturnTargetIndices_[i]];
			const float timer = introTimer_ - introRiseIntervalTime_ * static_cast<float>(i);
			boxes_[i].GetBaseTransform().translate = BossMotion::Lerp(introStackTransforms_[i].translate, home.translate * introSpreadScale_, introRiseTime_, timer, {SINE, EASE_INOUT});
		}

		const float riseTime = introRiseTime_ + introRiseIntervalTime_ * static_cast<float>(boxes_.size() - 1);
		if (introTimer_ >= riseTime) {
			introTimer_ -= riseTime;
			introPhase_ = IntroPhase::kSpin;
		}

		break;
	}
	case IntroPhase::kSpin: {
		const float angle = BossMotion::Lerp(0.0f, introRotationAngle_, introSpinTime_, introTimer_, {SINE, EASE_INOUT}) * std::numbers::pi_v<float>;
		baseTransform_.rotation = QuaternionMath::RotateY(angle);
		for (size_t i = 0; i < boxes_.size(); ++i) {
			float direction = 1.0f;
			if ((i & 1) == 0) {
				direction = -direction;
			}

			const Transform& home = boxHomeTransforms_[boxReturnTargetIndices_[i]];
			boxes_[i].GetBaseTransform().rotation = home.rotation * QuaternionMath::RotateZ(angle * direction);
		}

		if (introTimer_ >= introSpinTime_) {
			introTimer_ -= introSpinTime_;
			introPhase_ = IntroPhase::kSettle;
		}

		break;
	}
	case IntroPhase::kSettle: {
		const float angle = introRotationAngle_ * std::numbers::pi_v<float>;
		baseTransform_.rotation = BossMotion::Slerp(QuaternionMath::RotateY(angle), introTargetTransform_.rotation, introSettleTime_, introTimer_, {SINE, EASE_OUT});
		for (size_t i = 0; i < boxes_.size(); ++i) {
			float direction = 1.0f;
			if ((i & 1) == 0) {
				direction = -direction;
			}

			const Transform& home = boxHomeTransforms_[boxReturnTargetIndices_[i]];
			Transform& transform = boxes_[i].GetBaseTransform();
			transform.translate = BossMotion::Lerp(home.translate * introSpreadScale_, home.translate, introSettleTime_, introTimer_, {SINE, EASE_OUT});
			transform.rotation = BossMotion::Slerp(home.rotation * QuaternionMath::RotateZ(angle * direction), home.rotation, introSettleTime_, introTimer_, {SINE, EASE_OUT});
		}

		if (introTimer_ >= introSettleTime_) {
			ChangeState(State::kRoot);
		}

		break;
	}
	}
}

///==========================
// CircleRush
///==========================

#pragma region CircleRush

void (Boss::* Boss::circleRushPhaseTable_[])(float) = {
	&Boss::SpreadCircleRush,
	&Boss::MoveCircleRush,
	&Boss::ReturnCircleRush,
};

//=======基本処理========

void Boss::GenerateCircleRushLayout() {
	for (size_t i = 0; i < boxes_.size(); ++i) {
		const float angle = 2.0f * std::numbers::pi_v<float> *static_cast<float>(i) / static_cast<float>(boxes_.size());
		circleRushLayout_.GetTransforms()[i].translate = { std::cos(angle) * circleRushRadius_, std::sin(angle) * circleRushRadius_, 0.0f };
	}
}

void Boss::ChangeCircleRushPhase(CircleRushPhase nextPhase, float motionTimer) {
	if (nextPhase == CircleRushPhase::kMove) {
		GameSound::Play(GameSound::Id::kRush);
	}

	circleRushPhase_ = nextPhase;
	circleRushPhaseTimer_ = motionTimer;
	(this->*circleRushPhaseTable_[static_cast<size_t>(circleRushPhase_)])(circleRushPhaseTimer_);
}

void Boss::StartCircleRush() {
	GameSound::Play(GameSound::Id::kBossMove);
	const float travelWidth = returnPositions_[static_cast<size_t>(ReturnPosition::kRight)].x - returnPositions_[static_cast<size_t>(ReturnPosition::kLeft)].x;
	if (circleRushMoveTime_ <= 0.0f || travelWidth <= 0.0f) {
		ChangeState(State::kRoot);
		return;
	}

	circleRushPhase_ = CircleRushPhase::kSpread;
	circleRushPhaseTimer_ = 0.0f;
	circleRushStartTransform_ = baseTransform_;
	const float centerX = ((battleArea_.min.x + battleArea_.max.x) * 0.5f);
	circleRushVelocity_ = { travelWidth / circleRushMoveTime_, circleRushVerticalSpeed_, 0.0f };
	if (Random(0.0f, 1.0f) < 0.5f) {
		circleRushVelocity_.y = -circleRushVelocity_.y;
	}

	if (baseTransform_.translate.x >= centerX) {
		circleRushVelocity_.x = -circleRushVelocity_.x;
	}

	circleRushLayout_.Start(boxes_);
}

void Boss::UpdateCircleRush() {
	circleRushPhaseTimer_ += GetDeltaTime();
	(this->*circleRushPhaseTable_[static_cast<size_t>(circleRushPhase_)])(circleRushPhaseTimer_);
}

//========更新処理中身========

void Boss::SpreadCircleRush(float motionTimer) {
	circleRushLayout_.Update(boxes_, circleRushSpreadTime_, motionTimer, { SINE, EASE_OUT }, circleRushSpreadIntervalTime_);
	const float spreadTime = circleRushSpreadTime_ + circleRushSpreadIntervalTime_ * static_cast<float>(boxes_.size() - 1);
	baseTransform_.translate.y = BossMotion::Lerp(circleRushStartTransform_.translate.y, circleRushStartTransform_.translate.y + circleRushStartHeightOffset_, spreadTime, motionTimer, { SINE, EASE_OUT });
	if (motionTimer >= spreadTime) {
		ChangeCircleRushPhase(CircleRushPhase::kMove, motionTimer - spreadTime);
	}
}

void Boss::MoveCircleRush(float motionTimer) {
	baseTransform_.translate += circleRushVelocity_ * (std::min)(GetDeltaTime(), motionTimer);
	baseTransform_.rotation = circleRushStartTransform_.rotation * QuaternionMath::RotateZ(circleRushRotationSpeed_ * std::numbers::pi_v<float> *motionTimer);
	float radius = 0.0f;
	for (const auto& target : circleRushLayout_.GetTransforms()) {
		Vector3 offset = target.translate * baseTransform_.scale;
		offset.z = 0.0f;
		radius = (std::max)(radius, Vector3Math::Length(offset) + Box::GetScaledRadius(target.scale * baseTransform_.scale));
	}

	Vector3& position = baseTransform_.translate;
	if (position.y - radius <= battleArea_.min.y && circleRushVelocity_.y < 0.0f) {
		position.y = battleArea_.min.y + radius;
		circleRushVelocity_.y = -circleRushVelocity_.y;
		GameSound::Play(GameSound::Id::kGan);
		BossMotion::Shake(camera_, circleRushShakeTime_, circleRushShakeAmplitude_, circleRushShakeFrequency_);
	} else if (position.y + radius >= battleArea_.max.y && circleRushVelocity_.y > 0.0f) {
		position.y = battleArea_.max.y - radius;
		circleRushVelocity_.y = -circleRushVelocity_.y;
		GameSound::Play(GameSound::Id::kGan);
		BossMotion::Shake(camera_, circleRushShakeTime_, circleRushShakeAmplitude_, circleRushShakeFrequency_);
	}

	if (position.x + radius >= battleArea_.min.x - circleRushBlink_ && position.x - radius <= battleArea_.max.x + circleRushBlink_) {
		return;
	}

	returnPosition_ = ReturnPosition::kRight;
	if (circleRushVelocity_.x < 0.0f) {
		returnPosition_ = ReturnPosition::kLeft;
	}

	BeginBoxReturn(returnPosition_, circleRushStartTransform_);
	circleRushReturnStartRotation_ = baseTransform_.rotation;
	ChangeCircleRushPhase(CircleRushPhase::kReturn, 0.0f);
}

void Boss::ReturnCircleRush(float motionTimer) {
	const bool hasAllReturned = UpdateBoxReturn((std::min)(GetDeltaTime(), motionTimer), circleRushReturnTime_, motionTimer);
	if (hasAllReturned && motionTimer >= circleRushReturnTime_) {
		ChangeState(State::kRoot);
	}
}

#pragma endregion

///==========================
// Slash
///==========================

#pragma region Slash


void (Boss::* Boss::slashTypeTable_[])(float) = {
	&Boss::VerticalSlash,
	&Boss::HorizontalSlash,
};

//=======基本処理========

void Boss::ChangeSlashState(SlashState nextState, float motionTimer) {
	if (nextState == SlashState::kSwing) {
		GameSound::Play(GameSound::Id::kSlash);
	}

	if (nextState == SlashState::kChase || nextState == SlashState::kPause) {
		currentSlashChaseSpeed_ = 0.0f;
	}

	slashState_ = nextState;
	slashStateTimer_ = motionTimer;
	(this->*slashTypeTable_[static_cast<size_t>(slashType_)])(slashStateTimer_);
}

void Boss::StartSlash() {
	GameSound::Play(GameSound::Id::kBossMove);
	slashType_ = SlashType::kVertical;
	slashState_ = SlashState::kForm;
	slashStateTimer_ = 0.0f;
	currentSlashChaseSpeed_ = 0.0f;
	slashStartTransform_ = baseTransform_;
	isSlashLeft_ = playerTransform_ && playerTransform_->translate.x < baseTransform_.translate.x;
	slashFacingRotation_ = slashStartTransform_.rotation;
	if (isSlashLeft_) {
		slashFacingRotation_ *= QuaternionMath::RotateY(std::numbers::pi_v<float>);
	}

	slashSwingBaseRotation_ = slashFacingRotation_;
	slashLayout_.Start(boxes_);
}

void Boss::UpdateSlash() {
	slashStateTimer_ += GetDeltaTime();
	(this->*slashTypeTable_[static_cast<size_t>(slashType_)])(slashStateTimer_);
}

//========更新処理中身========

void Boss::VerticalSlash(float motionTimer) {
	if (slashState_ != SlashState::kForm) {
		baseTransform_.translate.y = (std::max)(baseTransform_.translate.y, slashVerticalMinHeight_);
	}

	float motionTime = 0.0f;
	SlashState nextState = SlashState::kChase;
	switch (slashState_) {
		case SlashState::kForm:
		{
			motionTime = slashFormTime_;
			slashLayout_.Update(boxes_, motionTime, motionTimer, { SINE, EASE_OUT });
			baseTransform_.rotation = BossMotion::Slerp(slashStartTransform_.rotation, slashFacingRotation_, motionTime, motionTimer, { SINE, EASE_INOUT });
			break;
		}
		case SlashState::kChase:
		{
			motionTime = slashVerticalChaseTime_;
			nextState = SlashState::kPause;
			if (motionTimer >= motionTime) {
				break;
			}

			slashSwingBaseRotation_ = slashFacingRotation_;
			baseTransform_.rotation = slashSwingBaseRotation_;
			if (playerTransform_) {
				const Quaternion slashRotation = slashFacingRotation_ * QuaternionMath::RotateZ(slashVerticalAngle_ * std::numbers::pi_v<float>);
				Vector3 target = playerTransform_->translate - QuaternionMath::RotateVector(slashRotation, BossMotion::GetFarthestBoxPoint(slashLayout_.GetTransforms(), baseTransform_.scale));
				target.y = (std::max)(target.y, slashVerticalMinHeight_);
				target.z = baseTransform_.translate.z;
				BossMotion::Chase(baseTransform_.translate, currentSlashChaseSpeed_, target, slashVerticalChaseSpeed_, slashVerticalChaseAcceleration_, slashArrivalRange_, (std::min)(GetDeltaTime(), motionTimer));
			}

			break;
		}
		case SlashState::kPause:
		{
			motionTime = slashVerticalAimPauseTime_;
			nextState = SlashState::kWindup;
			break;
		}
		case SlashState::kWindup:
		{
			motionTime = slashVerticalWindupTime_;
			nextState = SlashState::kSwing;
			baseTransform_.rotation = BossMotion::RotateZ(slashSwingBaseRotation_, 0.0f, slashVerticalWindupAngle_, motionTime, motionTimer, { SINE, EASE_OUT });
			break;
		}
		case SlashState::kSwing:
		{
			motionTime = slashVerticalSwingTime_;
			nextState = SlashState::kRecovery;
			baseTransform_.rotation = BossMotion::RotateZ(slashSwingBaseRotation_, slashVerticalWindupAngle_, slashVerticalAngle_, motionTime, motionTimer, { QUAD, EASE_IN });
			if (motionTimer >= motionTime) {
				BossMotion::Shake(camera_, slashVerticalShakeTime_, slashVerticalShakeAmplitude_, slashVerticalShakeFrequency_);
			}

			break;
		}
		case SlashState::kRecovery:
		{
			if (motionTimer < slashVerticalRecoveryTime_) {
				return;
			}

			slashReadyStartRotation_ = baseTransform_.rotation;
			float horizontalTilt = std::numbers::pi_v<float> *0.5f;
			// 左向きではY軸反転で奥行きも逆になるため、傾ける向きを反転する。
			if (isSlashLeft_) {
				horizontalTilt = -horizontalTilt;
			}

			slashSwingBaseRotation_ = slashFacingRotation_ * QuaternionMath::RotateX(horizontalTilt);
			slashType_ = SlashType::kHorizontal;
			ChangeSlashState(SlashState::kReady, motionTimer - slashVerticalRecoveryTime_);
			return;
		}

		default:
		{
			return;
		}
	}

	if (motionTimer >= motionTime) {
		ChangeSlashState(nextState, motionTimer - motionTime);
	}
}

void Boss::HorizontalSlash(float motionTimer) {
	float motionTime = 0.0f;
	SlashState nextState = SlashState::kChase;
	switch (slashState_) {
		case SlashState::kReady:
		{
			motionTime = slashReadyTime_;
			baseTransform_.rotation = BossMotion::Slerp(slashReadyStartRotation_, slashSwingBaseRotation_, motionTime, motionTimer, { SINE, EASE_INOUT });
			break;
		}
		case SlashState::kChase:
		{
			motionTime = slashHorizontalChaseTime_;
			nextState = SlashState::kPause;
			if (motionTimer >= motionTime) {
				break;
			}

			baseTransform_.rotation = slashSwingBaseRotation_;
			if (playerTransform_) {
				Vector3 target = playerTransform_->translate;
				if (isSlashLeft_) {
					target.x += slashHorizontalDistance_;
				} else {
					target.x -= slashHorizontalDistance_;
				}

				target.z = baseTransform_.translate.z;
				BossMotion::Chase(baseTransform_.translate, currentSlashChaseSpeed_, target, slashHorizontalChaseSpeed_, slashHorizontalChaseAcceleration_, slashArrivalRange_, (std::min)(GetDeltaTime(), motionTimer));
			}

			break;
		}
		case SlashState::kPause:
		{
			motionTime = slashHorizontalAimPauseTime_;
			nextState = SlashState::kWindup;
			break;
		}
		case SlashState::kWindup:
		{
			motionTime = slashHorizontalWindupTime_;
			nextState = SlashState::kSwing;
			baseTransform_.rotation = BossMotion::RotateZ(slashSwingBaseRotation_, 0.0f, slashHorizontalWindupAngle_, motionTime, motionTimer, { SINE, EASE_OUT });
			break;
		}
		case SlashState::kSwing:
		{
			motionTime = slashHorizontalSwingTime_;
			nextState = SlashState::kRecovery;
			baseTransform_.rotation = BossMotion::RotateZ(slashSwingBaseRotation_, slashHorizontalWindupAngle_, slashHorizontalAngle_, motionTime, motionTimer, { QUAD, EASE_IN });
			if (motionTimer >= motionTime) {
				BossMotion::Shake(camera_, slashHorizontalShakeTime_, slashHorizontalShakeAmplitude_, slashHorizontalShakeFrequency_);
			}

			break;
		}
		case SlashState::kRecovery:
		{
			if (motionTimer < slashRecoveryTime_) {
				return;
			}

			ReturnPosition destination = GetNearestReturnPosition();
			if (playerTransform_) {
				destination = GetBehindReturnPosition(playerTransform_->translate);
			}

			BeginBoxReturn(destination, slashStartTransform_);
			ChangeSlashState(SlashState::kReturn, motionTimer - slashRecoveryTime_);
			return;
		}
		case SlashState::kReturn:
		{
			if (UpdateBoxReturn((std::min)(GetDeltaTime(), motionTimer), slashReturnTime_, motionTimer)) {
				ChangeState(State::kRoot);
			}

			return;
		}
		default:
		{
			return;
		}
	}

	if (motionTimer >= motionTime) {
		ChangeSlashState(nextState, motionTimer - motionTime);
	}
}

#pragma endregion

///==========================
// CubeCannon
///==========================

#pragma region CubeCannon

//=======基本処理========

void Boss::StartCubeCannon() {
	GameSound::Play(GameSound::Id::kBossMove);
	const std::array<Vector3, 3> rearOffsets = { Vector3{0.0f, -1.0f, 0.3f}, Vector3{0.7f, 0.1f, -0.5f}, Vector3{0.25f, 1.3f, 0.2f} };
	cubeCannonTimer_ = 0.0f;
	cubeCannonState_ = CubeCannonState::kRise;
	cubeCannonStateTimer_ = 0.0f;
	cubeCannonChargeShakeOffset_ = {};
	currentCubeCannonRadius_ = cubeCannonRadius_;
	cubeCannonChargeStartRadius_ = cubeCannonRadius_;
	cubeCannonShotIndex_ = 0;
	cubeCannonProjectiles_ = {};
	cubeCannonStartTransform_ = baseTransform_;
	cubeCannonFrontSign_ = 1.0f;
	const Vector3 right = QuaternionMath::RotateVector(baseTransform_.rotation, { 1.0f, 0.0f, 0.0f });
	if (playerTransform_ && Vector3Math::Dot(playerTransform_->translate - baseTransform_.translate, right) < 0.0f) {
		cubeCannonFrontSign_ = -1.0f;
	}

	const float rearX = -cubeCannonFrontSign_ * cubeCannonRearDistance_;
	for (size_t i = 0; i < boxes_.size(); ++i) {
		boxes_[i].SetParented(true);
		if (i < 5) {
			cubeCannonRingStartTransforms_[i] = boxes_[i].GetBaseTransform();
			continue;
		}

		Vector3 offset = rearOffsets[i - 5] * cubeCannonRearSpacing_;
		if (rearX < 0.0f) {
			offset.x = -offset.x;
		}

		Transform target = boxes_[i].GetBaseTransform();
		target.translate = Vector3{ rearX, 0.0f, 0.0f } + offset;
		cubeCannonRearTargetPositions_[i - 5] = (baseTransform_ * target).translate;
		cubeCannonRearTargetPositions_[i - 5].y += cubeCannonHeight_ - cubeCannonStartTransform_.translate.y;
		boxes_[i].DetachFromParent(baseTransform_);
		cubeCannonRearStartPositions_[i - 5] = boxes_[i].GetBaseTransform().translate;
	}
}

void Boss::UpdateCubeCannon() {
	cubeCannonTimer_ += GetDeltaTime();
	cubeCannonStateTimer_ += GetDeltaTime();
	if ((cubeCannonState_ == CubeCannonState::kLoad || cubeCannonState_ == CubeCannonState::kCharge || cubeCannonState_ == CubeCannonState::kCloseRing) && playerTransform_) {
		Vector3 direction = playerTransform_->translate - baseTransform_.translate;
		direction.z = 0.0f;
		direction = Vector3Math::NormalizeWithFallback(direction, QuaternionMath::RotateVector(baseTransform_.rotation, { cubeCannonFrontSign_, 0.0f, 0.0f }));
		const Quaternion target = QuaternionMath::LookRotation(direction, { 0.0f, 1.0f, 0.0f }) * QuaternionMath::RotateY(-cubeCannonFrontSign_ * std::numbers::pi_v<float> *0.5f);
		const float rate = 1.0f - std::exp(-cubeCannonShotSettings_[cubeCannonShotIndex_].aimResponse * GetDeltaTime());
		baseTransform_.rotation = QuaternionMath::Slerp(baseTransform_.rotation, target, rate);
	}

	UpdateCubeCannonLauncher(cubeCannonStateTimer_);
	if (cubeCannonState_ != CubeCannonState::kReturn) {
		baseTransform_.translate.y = BossMotion::Lerp(cubeCannonStartTransform_.translate.y, cubeCannonHeight_, cubeCannonFormTime_, cubeCannonTimer_, { SINE, EASE_INOUT });
		UpdateCubeCannonProjectiles();
		UpdateCubeCannonRing();
	}
}

// 発射側：装填・チャージ・射出・帰還
void Boss::ChangeCubeCannonState(CubeCannonState nextState, float motionTimer) {
	if (nextState == CubeCannonState::kCharge) {
		cubeCannonChargeStartRadius_ = currentCubeCannonRadius_;
	}

	cubeCannonState_ = nextState;
	cubeCannonStateTimer_ = motionTimer;
	UpdateCubeCannonLauncher(cubeCannonStateTimer_);
}

//========更新処理中身========

void Boss::UpdateCubeCannonLauncher(float motionTimer) {
	std::array<Vector3, 3> rearPositions = cubeCannonRearTargetPositions_;
	for (size_t i = 0; i < rearPositions.size(); ++i) {
		rearPositions[i].y += BossMotion::Wave(cubeCannonWaveAmplitude_, cubeCannonWavePeriodTime_, cubeCannonTimer_, static_cast<float>(i) * 2.0f / 3.0f);
	}

	if (cubeCannonState_ >= CubeCannonState::kWaitLoad && cubeCannonState_ <= CubeCannonState::kCloseRing) {
		for (size_t i = 0; i < 3; ++i) {
			if (cubeCannonProjectiles_[i].isFired) {
				continue;
			}

			if (cubeCannonState_ >= CubeCannonState::kLoad && i + 5 == cubeCannonLoadedBoxIndex_) {
				continue;
			}

			boxes_[i + 5].GetBaseTransform().translate = rearPositions[i];
		}
	}

	switch (cubeCannonState_) {
		case CubeCannonState::kRise:
		{
			for (size_t i = 0; i < 3; ++i) {
				const Vector3 target = cubeCannonRearStartPositions_[i] + Vector3{ 0.0f, cubeCannonFlyHeight_, 0.0f };
				boxes_[i + 5].GetBaseTransform().translate = BossMotion::Lerp(cubeCannonRearStartPositions_[i], target, cubeCannonRiseTime_, motionTimer, { QUAD, EASE_IN });
			}

			if (motionTimer >= cubeCannonRiseTime_) {
				ChangeCubeCannonState(CubeCannonState::kWaitAbove, motionTimer - cubeCannonRiseTime_);
			}

			break;
		}
		case CubeCannonState::kWaitAbove:
		{
			if (motionTimer >= cubeCannonWaitTime_) {
				ChangeCubeCannonState(CubeCannonState::kFall, motionTimer - cubeCannonWaitTime_);
			}

			break;
		}
		case CubeCannonState::kFall:
		{
			for (size_t i = 0; i < 3; ++i) {
				const Vector3 start = cubeCannonRearTargetPositions_[i] + Vector3{ 0.0f, cubeCannonFlyHeight_, 0.0f };
				boxes_[i + 5].GetBaseTransform().translate = BossMotion::Lerp(start, rearPositions[i], cubeCannonFallTime_, motionTimer, { SINE, EASE_OUT });
			}

			if (motionTimer >= cubeCannonFallTime_) {
				ChangeCubeCannonState(CubeCannonState::kWaitLoad, motionTimer - cubeCannonFallTime_);
			}

			break;
		}
		case CubeCannonState::kWaitLoad:
		{
			if (motionTimer < cubeCannonShotSettings_[cubeCannonShotIndex_].loadWaitTime || cubeCannonTimer_ < cubeCannonFormTime_) {
				return;
			}

			size_t nearest = 5;
			float nearestDistance = (std::numeric_limits<float>::max)();
			for (size_t i = 5; i < boxes_.size(); ++i) {
				if (cubeCannonProjectiles_[i - 5].isFired) {
					continue;
				}

				const float distance = Vector3Math::DistanceSq(boxes_[i].GetBaseTransform().translate, baseTransform_.translate);
				if (distance < nearestDistance) {
					nearest = i;
					nearestDistance = distance;
				}
			}

			cubeCannonLoadedBoxIndex_ = nearest;
			cubeCannonLoadStartTransform_ = boxes_[cubeCannonLoadedBoxIndex_].GetBaseTransform();
			ChangeCubeCannonState(CubeCannonState::kLoad, 0.0f);
			break;
		}
		case CubeCannonState::kLoad:
		{
			const auto& settings = cubeCannonShotSettings_[cubeCannonShotIndex_];
			const Vector3 loadPosition = baseTransform_.translate + QuaternionMath::RotateVector(baseTransform_.rotation, Vector3{ -cubeCannonFrontSign_ * settings.loadDistance, 0.0f, 0.0f } * baseTransform_.scale);
			Transform& loaded = boxes_[cubeCannonLoadedBoxIndex_].GetBaseTransform();
			loaded.translate = BossMotion::Lerp(cubeCannonLoadStartTransform_.translate, loadPosition, settings.loadTime, motionTimer, { SINE, EASE_INOUT });
			loaded.rotation = BossMotion::Slerp(cubeCannonLoadStartTransform_.rotation, baseTransform_.rotation, settings.loadTime, motionTimer, { SINE, EASE_INOUT });
			if (motionTimer >= settings.loadTime) {
				ChangeCubeCannonState(CubeCannonState::kCharge, motionTimer - settings.loadTime);
			}

			break;
		}
		case CubeCannonState::kCharge:
		{
			const auto& settings = cubeCannonShotSettings_[cubeCannonShotIndex_];
			currentCubeCannonRadius_ = BossMotion::Lerp(cubeCannonChargeStartRadius_, settings.chargeRadius, settings.chargeTime, motionTimer, { SINE, EASE_INOUT });
			const Vector3 loadPosition = baseTransform_.translate + QuaternionMath::RotateVector(baseTransform_.rotation, Vector3{ -cubeCannonFrontSign_ * settings.loadDistance, 0.0f, 0.0f } * baseTransform_.scale);
			Transform& loaded = boxes_[cubeCannonLoadedBoxIndex_].GetBaseTransform();
			loaded.translate = loadPosition;
			loaded.rotation = baseTransform_.rotation;
			const float amplitude = BossMotion::Lerp(0.0f, settings.chargeAmplitude, settings.chargeTime, motionTimer, { SINE, EASE_IN });
			const Vector3 localOffset = { BossMotion::Wave(amplitude, settings.chargePeriodTime, motionTimer), BossMotion::Wave(amplitude, settings.chargePeriodTime, motionTimer, 0.7f), BossMotion::Wave(amplitude, settings.chargePeriodTime, motionTimer, 1.3f) };

			cubeCannonChargeShakeOffset_ = QuaternionMath::RotateVector(baseTransform_.rotation, localOffset);
			if (motionTimer < settings.chargeTime) {
				return;
			}

			const Vector3 forward = QuaternionMath::RotateVector(baseTransform_.rotation, { cubeCannonFrontSign_, 0.0f, 0.0f });
			Vector3 direction = forward;
			if (playerTransform_) {
				direction = playerTransform_->translate - boxes_[cubeCannonLoadedBoxIndex_].GetBaseTransform().translate;
			}

			direction.z = 0.0f;
			CubeCannonProjectile& shot = cubeCannonProjectiles_[cubeCannonLoadedBoxIndex_ - 5];
			shot.velocity = Vector3Math::NormalizeWithFallback(direction, forward) * cubeCannonShotSettings_[cubeCannonShotIndex_].shotSpeed;
			shot.settingsIndex = cubeCannonShotIndex_;
			shot.isFired = true;
			GameSound::Play(GameSound::Id::kBossShot);
			shot.isShotLeft = shot.velocity.x < 0.0f;
			cubeCannonChargeShakeOffset_ = {};
			ChangeCubeCannonState(CubeCannonState::kCloseRing, motionTimer - settings.chargeTime);
			break;
		}
		case CubeCannonState::kCloseRing:
		{
			const auto& settings = cubeCannonShotSettings_[cubeCannonShotIndex_];
			const float shotRadius = Box::GetScaledRadius(boxes_[cubeCannonLoadedBoxIndex_].GetBaseTransform().scale);
			float ringBoxRadius = 0.0f;
			for (size_t i = 0; i < 5; ++i) {
				ringBoxRadius = (std::max)(ringBoxRadius, Box::GetScaledRadius(boxes_[i].GetBaseTransform().scale * baseTransform_.scale));
			}

			const float ringScale = (std::max)((std::min)(std::abs(baseTransform_.scale.y), std::abs(baseTransform_.scale.z)), 0.0001f);
			const float openingRadius = (shotRadius + ringBoxRadius + cubeCannonShotSettings_[cubeCannonShotIndex_].shotClearance) / ringScale;
			currentCubeCannonRadius_ = BossMotion::Lerp(settings.chargeRadius, openingRadius, settings.closeTime, motionTimer, { QUAD, EASE_OUT });
			const float closeTime = cubeCannonShotSettings_[cubeCannonShotIndex_].closeTime;
			if (motionTimer < closeTime) {
				return;
			}

			if (cubeCannonShotIndex_ + 1 < cubeCannonShotSettings_.size()) {
				++cubeCannonShotIndex_;
				ChangeCubeCannonState(CubeCannonState::kWaitLoad, motionTimer - closeTime);
			} else {
				ChangeCubeCannonState(CubeCannonState::kWaitProjectiles, 0.0f);
			}

			break;
		}
		case CubeCannonState::kWaitProjectiles:
		{
			for (const auto& shot : cubeCannonProjectiles_) {
				if (!shot.isOutside) {
					return;
				}
			}

			PlaceCubeCannonProjectilesAbove();
			BeginBoxReturn(GetNearestReturnPosition(), cubeCannonStartTransform_);
			ChangeCubeCannonState(CubeCannonState::kReturn, 0.0f);
			break;
		}
		case CubeCannonState::kReturn:
		{
			if (UpdateBoxReturn((std::min)(GetDeltaTime(), motionTimer), cubeCannonReturnTime_, motionTimer)) {
				ChangeState(State::kRoot);
			}

			break;
		}
	}
}

void Boss::UpdateCubeCannonRing() {
	const float progress = BossMotion::GetProgress(cubeCannonFormTime_, cubeCannonTimer_, { SINE, EASE_INOUT });
	// 合流までは未来を狙い、合流時には通常の回転時刻へ滑らかにつなぐ。
	const float targetTime = cubeCannonTimer_ + (std::max)(cubeCannonFormTime_ - cubeCannonTimer_, 0.0f) * (1.0f - progress);
	for (size_t i = 0; i < 5; ++i) {
		const float angle = 2.0f * std::numbers::pi_v<float> *static_cast<float>(i) / 5.0f + cubeCannonRotationSpeed_ * std::numbers::pi_v<float> *targetTime;
		const Quaternion rotation = QuaternionMath::RotateX(angle);
		Transform& transform = boxes_[i].GetBaseTransform();
		const Vector3 target = QuaternionMath::RotateVector(rotation, { 0.0f, currentCubeCannonRadius_, 0.0f });
		transform.translate = Vector3Math::Lerp(cubeCannonRingStartTransforms_[i].translate, target, progress);
		transform.rotation = QuaternionMath::Slerp(cubeCannonRingStartTransforms_[i].rotation, rotation * boxHomeTransforms_[boxReturnTargetIndices_[i]].rotation, progress);
	}
}

void Boss::UpdateCubeCannonProjectiles() {
	for (size_t i = 0; i < cubeCannonProjectiles_.size(); ++i) {
		CubeCannonProjectile& shot = cubeCannonProjectiles_[i];
		if (!shot.isFired || shot.isOutside) {
			continue;
		}

		Transform& transform = boxes_[i + 5].GetBaseTransform();
		transform.translate += shot.velocity * GetDeltaTime();
		const float floorY = battleArea_.min.y + Box::GetScaledRadius(transform.scale);
		if (transform.translate.y < floorY && shot.velocity.y < 0.0f) {
			transform.translate.y = floorY + (floorY - transform.translate.y);
			shot.velocity.y = -shot.velocity.y;
			GameSound::Play(GameSound::Id::kGan);
		}

		const float radius = Box::GetScaledRadius(transform.scale) + cubeCannonShotSettings_[shot.settingsIndex].shotExitMargin;
		bool isOutside = transform.translate.x + radius < battleArea_.min.x || transform.translate.x - radius > battleArea_.max.x || transform.translate.y - radius > battleArea_.max.y;
		CameraArea area;
		if (camera_ && area.Update(*camera_, transform.translate.z)) {
			isOutside = false;
			for (int side = 0; side < CameraArea::kSideCount; ++side) {
				if (area.GetDistance(static_cast<CameraArea::Side>(side), transform.translate) < -radius) {
					isOutside = true;
					break;
				}
			}
		}

		if (!isOutside) {
			continue;
		}

		shot.velocity = {};
		shot.isOutside = true;
	}
}

void Boss::PlaceCubeCannonProjectilesAbove() {
	for (size_t i = 0; i < cubeCannonProjectiles_.size(); ++i) {
		const auto& shot = cubeCannonProjectiles_[i];
		Transform& transform = boxes_[i + 5].GetBaseTransform();
		Vector3 offset = cubeCannonGatherOffset_;
		offset.x += cubeCannonGatherSpacing_ * static_cast<float>(shot.settingsIndex);
		if (shot.isShotLeft) {
			offset.x = -offset.x;
		}

		Vector3 target = baseTransform_.translate + offset;
		const float radius = Box::GetScaledRadius(transform.scale) + cubeCannonShotSettings_[shot.settingsIndex].shotExitMargin;
		CameraArea area;
		if (camera_ && area.Update(*camera_, target.z) && area.normals[CameraArea::kTop].y < -0.0001f) {
			const float distance = area.GetDistance(CameraArea::kTop, target) + radius;
			if (distance > 0.0f) {
				target.y += distance / -area.normals[CameraArea::kTop].y;
			}
		} else {
			target.y = (std::max)(target.y, battleArea_.max.y + radius);
		}

		transform.translate = target;
	}
}

#pragma endregion


///==========================
// State4
///==========================

#pragma region State4

void (Boss::* Boss::state4PhaseTable_[])(float) = {
	&Boss::RiseState4,
	&Boss::AppearState4,
	&Boss::ReturnState4,
};


//=======基本処理========

void Boss::ChangeState4Phase(State4Phase nextPhase, float motionTimer) {
	state4Phase_ = nextPhase;
	state4Timer_ = motionTimer;
	(this->*state4PhaseTable_[static_cast<size_t>(state4Phase_)])(state4Timer_);
}


void Boss::StartState4() {
	GameSound::Play(GameSound::Id::kBossMove);
	const std::array<size_t, kBossBoxCount> homeOrder = { 2, 6, 7, 3, 0, 4, 5, 1 };
	state4Phase_ = State4Phase::kRise;
	state4Timer_ = 0.0f;
	isState4Bouncing_.fill(false);
	isState4Outside_.fill(false);
	for (size_t i = 0; i < homeOrder.size(); ++i) {
		for (size_t boxIndex = 0; boxIndex < boxes_.size(); ++boxIndex) {
			if (boxReturnTargetIndices_[boxIndex] != homeOrder[i]) {
				continue;
			}

			state4BoxOrder_[i] = boxIndex;
			Transform world = boxes_[boxIndex].GetBaseTransform();
			if (boxes_[boxIndex].IsParented()) {
				world = baseTransform_ * world;
			}

			state4StartPositions_[boxIndex] = world.translate;
			state4StartRotations_[boxIndex] = world.rotation;
			break;
		}
	}
}

void Boss::UpdateState4() {
	state4Timer_ += GetDeltaTime();
	(this->*state4PhaseTable_[static_cast<size_t>(state4Phase_)])(state4Timer_);
}

//========更新処理中身========

void Boss::RiseState4(float motionTimer) {
	for (size_t i = 0; i < state4BoxOrder_.size(); ++i) {
		const float startTime = state4RiseIntervalTime_ * static_cast<float>(i);
		if (motionTimer < startTime) {
			continue;
		}

		const size_t boxIndex = state4BoxOrder_[i];
		boxes_[boxIndex].DetachFromParent(baseTransform_);
		const Vector3& start = state4StartPositions_[boxIndex];
		boxes_[boxIndex].GetBaseTransform().translate = BossMotion::Lerp(start, start + Vector3{ 0.0f, state4RiseHeight_, 0.0f }, state4RiseTime_, motionTimer - startTime, { QUAD, EASE_IN });
	}

	const float totalTime = state4RiseIntervalTime_ * static_cast<float>(state4BoxOrder_.size() - 1) + state4RiseTime_;
	if (motionTimer >= totalTime) {
		CameraArea area;
		const float planeZ = baseTransform_.translate.z;
		const bool hasCameraArea = camera_ && area.Update(*camera_, planeZ);
		for (size_t i = 0; i < state4AppearPositions_.size(); ++i) {
			const float progress = (static_cast<float>(i) + 0.5f) / static_cast<float>(state4AppearPositions_.size());
			Vector3 position{ std::lerp(battleArea_.min.x, battleArea_.max.x, progress), battleArea_.max.y, planeZ };
			if (hasCameraArea) {
				const Transform& camera = camera_->GetTransform();
				const Vector2 resolution = camera_->Get2DTargetScreenSize();
				const float halfHeight = std::tan(camera_->GetFovY() * 0.5f);
				const float halfWidth = halfHeight * resolution.x / resolution.y;
				const Vector3 direction = QuaternionMath::RotateVector(camera.rotation, { (progress * 2.0f - 1.0f) * halfWidth, halfHeight, 1.0f });
				if (direction.z > 0.0001f) {
					position = camera.translate + direction * ((planeZ - camera.translate.z) / direction.z);
				}
			}

			state4AppearPositions_[i] = position;
			state4AppearOrder_[i] = i;
		}

		for (size_t i = state4AppearOrder_.size() - 1; i > 0; --i) {
			const size_t other = static_cast<size_t>(Random(0.0f, static_cast<float>(i + 1)));
			std::swap(state4AppearOrder_[i], state4AppearOrder_[other]);
		}

		ChangeState4Phase(State4Phase::kAppear, motionTimer - totalTime);
	}
}

void Boss::AppearState4(float motionTimer) {
	CameraArea area;
	const bool hasCameraArea = camera_ && area.Update(*camera_, baseTransform_.translate.z);
	const float spinTime = state4DescendTime_ + state4ChargeTime_;
	for (size_t i = 0; i < state4BoxOrder_.size(); ++i) {
		const size_t boxIndex = state4BoxOrder_[i];
		if (isState4Outside_[boxIndex]) {
			continue;
		}

		Transform& transform = boxes_[boxIndex].GetBaseTransform();
		const float radius = Box::GetScaledRadius(transform.scale);
		Vector3 upper = state4AppearPositions_[state4AppearOrder_[i]];
		Vector3 outside = upper;
		if (hasCameraArea) {
			const float distance = area.GetDistance(CameraArea::kTop, upper);
			upper.y += (radius + state4UpperInset_ - distance) / area.normals[CameraArea::kTop].y;
			outside.y += (-radius - state4OutsideMargin_ - distance) / area.normals[CameraArea::kTop].y;
		} else {
			upper.y -= radius + state4UpperInset_;
			outside.y += radius + state4OutsideMargin_;
		}

		const float elapsedTimer = motionTimer - state4AppearIntervalTime_ * static_cast<float>(i);
		if (elapsedTimer < 0.0f) {
			transform.translate = outside;
			continue;
		}

		const float spinTimer = std::min(elapsedTimer, spinTime);
		float angle = 0.0f;
		if (spinTime > 0.0f) {
			angle = state4SpinSpeed_ * spinTimer * spinTimer / (2.0f * spinTime);
		}

		const Quaternion spinRotation = state4StartRotations_[boxIndex] * QuaternionMath::RotateY(angle * std::numbers::pi_v<float>);
		transform.rotation = spinRotation;
		if (elapsedTimer < state4DescendTime_) {
			transform.translate = BossMotion::Lerp(outside, upper, state4DescendTime_, elapsedTimer, { SINE, EASE_OUT });
		} else if (elapsedTimer < spinTime) {
			transform.translate = upper;
		} else {
			const Vector3 ground{ upper.x, battleArea_.min.y + radius, upper.z };
			const float dropTimer = elapsedTimer - spinTime;
			transform.translate = BossMotion::Lerp(upper, ground, state4DropTime_, dropTimer, { QUAD, EASE_IN });
			float targetAngle = std::ceil(angle * 0.5f) * 2.0f;
			if (state4SpinSpeed_ < 0.0f) {
				targetAngle = std::floor(angle * 0.5f) * 2.0f;
			}

			const float dropAngle = BossMotion::Lerp(angle, targetAngle, state4DropTime_, dropTimer, { QUAD, EASE_IN });
			transform.rotation = state4StartRotations_[boxIndex] * QuaternionMath::RotateY(dropAngle * std::numbers::pi_v<float>);
			if (dropTimer >= state4DropTime_) {
				if (!isState4Bouncing_[boxIndex]) {
					state4BounceStartPositions_[boxIndex] = ground;
					isState4Bouncing_[boxIndex] = true;
					GameSound::Play(GameSound::Id::kGan);
					BossMotion::Shake(camera_, state4ShakeTime_, state4ShakeAmplitude_, state4ShakeFrequency_);
				}

				const float bounceTimer = dropTimer - state4DropTime_;
				transform.translate = state4BounceStartPositions_[boxIndex] + Vector3{ 0.0f, state4BounceUpSpeed_ * bounceTimer - 0.5f * state4BounceGravityAcceleration_ * bounceTimer * bounceTimer, state4BounceZVelocity_ * bounceTimer };
				if (state4BounceUpSpeed_ - state4BounceGravityAcceleration_ * bounceTimer < 0.0f) {
					if (hasCameraArea) {
						isState4Outside_[boxIndex] = area.GetDistance(CameraArea::kBottom, transform.translate) + radius + state4OutsideMargin_ < 0.0f;
					} else {
						isState4Outside_[boxIndex] = transform.translate.y + radius + state4OutsideMargin_ < battleArea_.min.y;
					}
				}
			}
		}
	}

	const bool hasAllExited = std::all_of(isState4Outside_.begin(), isState4Outside_.end(), [](bool isOutside) { return isOutside; });
	if (hasAllExited) {
		BeginBoxReturn(GetNearestReturnPosition(), baseTransform_);
		ChangeState4Phase(State4Phase::kReturn, 0.0f);
	}
}

void Boss::ReturnState4(float motionTimer) {
	if (UpdateBoxReturn((std::min)(GetDeltaTime(), motionTimer), state4ReturnTime_, motionTimer)) {
		ChangeState(State::kRoot);
	}
}

#pragma endregion

///==========================
// State5
///==========================

#pragma region State5

void Boss::ChangeState5Phase(State5Phase nextPhase, float motionTimer) {
	state5Phase_ = nextPhase;
	state5Timer_ = motionTimer;
	state5PhaseStartTransform_ = baseTransform_;
	if (nextPhase != State5Phase::kRush) {
		return;
	}

	GameSound::Play(GameSound::Id::kRush);
	currentState5RushSpeed_ = 0.0f;
	isState5Braking_ = false;
	state5RushTarget_ = state5RightRushPosition_;
	if (state5Direction_ < 0.0f) {
		state5RushTarget_ = state5LeftRushPosition_;
	}

	if (isState5SecondRush_) {
		const float radius = state5Radius_;
		state5RushTarget_ = baseTransform_.translate;
		state5RushTarget_.x = battleArea_.max.x + radius + state5ExitMargin_;
		CameraArea::Side side = CameraArea::kRight;
		if (state5Direction_ < 0.0f) {
			state5RushTarget_.x = battleArea_.min.x - radius - state5ExitMargin_;
			side = CameraArea::kLeft;
		}

		CameraArea area;
		if (camera_ && area.Update(*camera_, state5RushTarget_.z)) {
			const float distance = area.GetDistance(side, state5RushTarget_) + radius + state5ExitMargin_;
			if (distance > 0.0f) {
				state5RushTarget_.x -= distance / area.normals[side].x;
			}
		}
	}

	state5RushTarget_.y = state5Radius_;
}

void Boss::StartState5() {
	GameSound::Play(GameSound::Id::kBossMove);
	state5StartTransform_ = baseTransform_;
	state5ShakeTimer_ = 0.0f;
	state5Direction_ = -1.0f;
	if (baseTransform_.translate.x < ((battleArea_.min.x + battleArea_.max.x) * 0.5f)) {
		state5Direction_ = 1.0f;
	}

	state5RotationDirection_ = -state5Direction_;
	isState5SecondRush_ = false;
	for (auto& box : boxes_) {
		if (!box.AttachToParent(baseTransform_)) {
			ChangeState(State::kRoot);
			return;
		}
	}

	state5Layout_.Start(boxes_);
	ChangeState5Phase(State5Phase::kForm, 0.0f);
}

void Boss::UpdateState5() {
	state5Timer_ += GetDeltaTime();
	const float rotationSpeed = state5RotationDirection_ * state5RotationSpeed_ * std::numbers::pi_v<float>;
	float currentRotationSpeed = 0.0f;
	switch (state5Phase_) {
		case State5Phase::kForm:
		{
			state5Layout_.Update(boxes_, state5FormTime_, state5Timer_, { SINE, EASE_OUT });
			baseTransform_.translate.y = BossMotion::Lerp(state5PhaseStartTransform_.translate.y, state5Radius_, state5FormTime_, state5Timer_, { SINE, EASE_OUT });
			if (state5Timer_ >= state5FormTime_) {
				ChangeState5Phase(State5Phase::kCharge, state5Timer_ - state5FormTime_);
			}

			break;
		}
		case State5Phase::kCharge:
		{
			const float chargeTimer = std::min(state5Timer_, state5ChargeTime_);
			const float progress = BossMotion::GetProgress(state5ChargeTime_, chargeTimer);
			currentRotationSpeed = std::abs(rotationSpeed) * progress;
			baseTransform_.rotation = state5PhaseStartTransform_.rotation * QuaternionMath::RotateZ(rotationSpeed * chargeTimer * progress * 0.5f);
			if (state5Timer_ >= state5ChargeTime_) {
				ChangeState5Phase(State5Phase::kWindup, state5Timer_ - state5ChargeTime_);
			}

			break;
		}
		case State5Phase::kWindup:
		{
			currentRotationSpeed = std::abs(rotationSpeed);
			Vector3 target = state5PhaseStartTransform_.translate;
			target.x -= state5Direction_ * state5WindupDistance_;
			baseTransform_.translate = BossMotion::Lerp(state5PhaseStartTransform_.translate, target, state5WindupTime_, state5Timer_, { SINE, EASE_OUT });
			baseTransform_.rotation = state5PhaseStartTransform_.rotation * QuaternionMath::RotateZ(rotationSpeed * std::min(state5Timer_, state5WindupTime_));
			if (state5Timer_ >= state5WindupTime_) {
				ChangeState5Phase(State5Phase::kRush, state5Timer_ - state5WindupTime_);
			}

			break;
		}
		case State5Phase::kRush:
		{
			const float deltaTime = std::min(GetDeltaTime(), state5Timer_);
			const Vector3 toTarget = state5RushTarget_ - baseTransform_.translate;
			const float distance = Vector3Math::Length(toTarget);
			const float previousSpeed = currentState5RushSpeed_;
			constexpr float kArrivalDistance = 0.01f;
			if (!isState5SecondRush_ && !isState5Braking_ && currentState5RushSpeed_ > 0.0f && distance <= state5BrakeDistance_) {
				state5BrakeStartSpeed_ = currentState5RushSpeed_;
				state5BrakeStartDistance_ = std::max(distance, kArrivalDistance);
				isState5Braking_ = true;
			}

			if (isState5Braking_) {
				const float ratio = std::clamp(distance / state5BrakeStartDistance_, 0.0f, 1.0f);
				currentState5RushSpeed_ = std::lerp(state5BrakeEndSpeed_, state5BrakeStartSpeed_, ratio);
			} else {
				currentState5RushSpeed_ += state5RushAcceleration_ * deltaTime;
			}

			const float moveDistance = (previousSpeed + currentState5RushSpeed_) * 0.5f * deltaTime;
			const bool hasArrived = distance <= std::max(moveDistance, kArrivalDistance);
			if (hasArrived) {
				baseTransform_.translate = state5RushTarget_;
				if (!isState5SecondRush_) {
					currentState5RushSpeed_ = state5BrakeEndSpeed_;
				}
			} else {
				baseTransform_.translate += toTarget * (moveDistance / distance);
			}

			float rotationRatio = 1.0f;
			if (isState5Braking_) {
				rotationRatio = currentState5RushSpeed_ / state5BrakeStartSpeed_;
			}

			currentRotationSpeed = std::abs(rotationSpeed * rotationRatio);
			baseTransform_.rotation *= QuaternionMath::RotateZ(rotationSpeed * rotationRatio * deltaTime);
			if (hasArrived) {
				if (!isState5SecondRush_) {
					isState5SecondRush_ = true;
					state5Direction_ = -state5Direction_;
					ChangeState5Phase(State5Phase::kTurn, 0.0f);
				} else {
					BeginBoxReturn(GetNearestReturnPosition(), state5StartTransform_);
					ChangeState5Phase(State5Phase::kReturn, 0.0f);
				}
			}

			break;
		}
		case State5Phase::kTurn: {
			const Quaternion targetRotation = QuaternionMath::RotateY(std::numbers::pi_v<float>) * state5PhaseStartTransform_.rotation;
			baseTransform_.rotation = BossMotion::Slerp(state5PhaseStartTransform_.rotation, targetRotation, state5TurnTime_, state5Timer_, { SINE, EASE_INOUT });
			if (state5Timer_ >= state5TurnTime_) {
				ChangeState5Phase(State5Phase::kCharge, state5Timer_ - state5TurnTime_);
			}

			break;
		}
		case State5Phase::kReturn:
		{
			if (UpdateBoxReturn(std::min(GetDeltaTime(), state5Timer_), state5ReturnTime_, state5Timer_)) {
				ChangeState(State::kRoot);
			}

			break;
		}
	}

	state5ShakeTimer_ -= GetDeltaTime();
	if (state_ == State::kState5 && currentRotationSpeed > 0.0f && state5ShakeFrequency_ > 0.0f && state5ShakeTimer_ <= 0.0f) {
		const float amplitude = state5ShakeStrength_ * currentRotationSpeed / std::numbers::pi_v<float>;
		BossMotion::Shake(camera_, 2.0f / state5ShakeFrequency_, {0.0f, amplitude, 0.0f}, state5ShakeFrequency_);
		state5ShakeTimer_ = 1.0f / state5ShakeFrequency_;
	}
}

#pragma endregion

///==========================
// State6
///==========================

#pragma region State6

void Boss::StartState6() {}

void Boss::UpdateState6() {
	ChangeState(State::kRoot);
}

#pragma endregion

///==========================
// 共通処理
///==========================

//=========Stateの遷移==========

bool Boss::GetCameraMotion(CameraMotion& motion) const {
	if (state_ == State::kCubeCannon) {
		if (cubeCannonState_ == CubeCannonState::kReturn) {
			motion = {};
			motion.lookAngle = 0.0f;
			motion.response = cubeCannonCameraReturnResponse_;
			return true;
		}

		motion = { baseTransform_.translate, cubeCannonCameraLookAngle_, cubeCannonCameraResponse_, 1.0f };
		return true;
	}

	if (state_ != State::kState4 || state4Phase_ == State4Phase::kReturn) {
		return false;
	}

	const float lastRiseTime = state4RiseIntervalTime_ * static_cast<float>(state4BoxOrder_.size() - 1);
	if (state4Phase_ == State4Phase::kRise && state4Timer_ < lastRiseTime) {
		return false;
	}

	motion = { {(battleArea_.min.x + battleArea_.max.x) * 0.5f, baseTransform_.translate.y + state4RiseHeight_, baseTransform_.translate.z}, state4CameraLookAngle_, state4CameraResponse_, state4CameraZoom_, state4CameraHeightOffset_ };
	return true;
}

void Boss::ChangeState(State nextState) {
	const size_t stateIndex = static_cast<size_t>(nextState);
	if (stateIndex >= std::size(stateTable_)) {
		Logger::Log("Boss::ChangeState: not find State\n");
		return;
	}

	if (state_ == nextState) {
		return;
	}

	state_ = nextState;
	(this->*stateTable_[stateIndex].start)();
}

//=========討伐演出==========

void Boss::StartDefeat() {
	defeatTimer_ = 0.0f;
	isDefeatFinished_ = false;
	isBoxReturning_ = false;
	defeatOutside_.fill(false);
	const Quaternion rotation = camera_ ? camera_->GetTransform().rotation : QuaternionMath::Identity();
	const Vector3 right = QuaternionMath::RotateVector(rotation, {1.0f, 0.0f, 0.0f});
	const Vector3 forward = QuaternionMath::RotateVector(rotation, {0.0f, 0.0f, 1.0f});
	Vector3 center{};
	for (const auto& box : boxes_) {
		center += box.GetWorldPosition();
	}

	center /= static_cast<float>(boxes_.size());
	for (size_t i = 0; i < boxes_.size(); ++i) {
		boxes_[i].GetBaseTransform() = boxes_[i].GetTransform();
		boxes_[i].SetParented(false);
		const Vector3 offset = boxes_[i].GetWorldPosition() - center;
		float sideSpeed = 3.0f;
		if (Vector3Math::Dot(right, offset) < 0.0f) {
			sideSpeed = -sideSpeed;
		}

		float depthSpeed = 4.0f;
		if (Vector3Math::Dot(forward, offset) < 0.0f) {
			depthSpeed = -depthSpeed;
		}

		defeatVelocities_[i] = right * sideSpeed + forward * depthSpeed + Vector3{0.0f, 6.0f + static_cast<float>(i) * 0.3f, 0.0f};
	}

}

void Boss::UpdateDefeat() {
	const float previousTime = defeatTimer_;
	defeatTimer_ += GetDeltaTime();
	if (defeatTimer_ < 1.0f) {
		damageFlashTimer_ = 0.0f;
		if (std::fmod(defeatTimer_, 0.16f) < 0.08f) {
			damageFlashTimer_ = 0.08f;
		}

		return;
	}

	damageFlashTimer_ = 0.0f;
	const float moveTime = defeatTimer_ - std::max(previousTime, 1.0f);
	CameraArea area;
	const bool hasCameraArea = camera_ && area.Update(*camera_, baseTransform_.translate.z);
	isDefeatFinished_ = true;
	for (size_t i = 0; i < boxes_.size(); ++i) {
		if (defeatOutside_[i]) {
			continue;
		}

		Transform& transform = boxes_[i].GetBaseTransform();
		constexpr float gravityAcceleration = 20.0f;
		transform.translate += defeatVelocities_[i] * moveTime + Vector3{0.0f, -0.5f * gravityAcceleration * moveTime * moveTime, 0.0f};
		defeatVelocities_[i].y -= gravityAcceleration * moveTime;
		transform.rotation *= QuaternionMath::RotateZ(moveTime * 4.0f);
		const float radius = Box::GetScaledRadius(transform.scale) + 0.5f;
		if (defeatVelocities_[i].y < 0.0f) {
			if (hasCameraArea) {
				defeatOutside_[i] = area.GetDistance(CameraArea::kBottom, transform.translate) + radius < 0.0f;
			} else {
				defeatOutside_[i] = transform.translate.y + radius < battleArea_.min.y;
			}

		}

		isDefeatFinished_ = isDefeatFinished_ && defeatOutside_[i];
	}

}

//=========帰還の処理==========

Boss::ReturnPosition Boss::GetNearestReturnPosition() const {
	size_t nearest = 0;
	float nearestDistance = (std::numeric_limits<float>::max)();
	for (size_t i = 0; i < returnPositions_.size(); ++i) {
		const float distance = Vector3Math::DistanceSq(baseTransform_.translate, returnPositions_[i]);
		if (distance < nearestDistance) {
			nearest = i;
			nearestDistance = distance;
		}
	}

	return static_cast<ReturnPosition>(nearest);
}

Boss::ReturnPosition Boss::GetBehindReturnPosition(const Vector3& playerPosition) const {
	ReturnPosition result = GetNearestReturnPosition();
	float nearestDistance = (std::numeric_limits<float>::max)();
	Vector3 toPlayer = playerPosition - baseTransform_.translate;
	toPlayer.z = 0.0f;
	for (size_t i = 0; i < returnPositions_.size(); ++i) {
		Vector3 toReturn = returnPositions_[i] - baseTransform_.translate;
		toReturn.z = 0.0f;
		if (Vector3Math::Dot(toPlayer, toReturn) >= 0.0f) {
			continue;
		}

		const float distance = Vector3Math::DistanceSq(baseTransform_.translate, returnPositions_[i]);
		if (distance < nearestDistance) {
			result = static_cast<ReturnPosition>(i);
			nearestDistance = distance;
		}
	}

	return result;
}

void Boss::BeginBoxReturn(ReturnPosition position, Transform target) {
	GameSound::Play(GameSound::Id::kBossMove);
	isBoxReturning_ = true;
	// Boxはワールド座標に残し、Boss基点だけを帰還先へ移す。
	for (auto& box : boxes_) {
		box.DetachFromParent(baseTransform_);
	}

	returnPosition_ = position;
	target.translate = returnPositions_[static_cast<size_t>(position)];
	baseTransform_ = target;
	AssignBoxReturnTargets(baseTransform_);
	StartBoxReturn();
}

void Boss::UpdateHomeTransforms() {
	for (size_t i = 0; i < boxHomeTransforms_.size(); ++i) {
		Vector3 position = normalBoxHalfSize_;
		if ((i & 1) == 0) {
			position.x = -position.x;
		}

		if ((i & 2) == 0) {
			position.y = -position.y;
		}

		if ((i & 4) == 0) {
			position.z = -position.z;
		}

		boxHomeTransforms_[i].translate = position;
	}
}

void Boss::AssignBoxReturnTargets(const NemoEngine::Transform& returnBossTransform) {
	std::array<size_t, kBossBoxCount> order;
	std::array<Vector3, kBossBoxCount> worldPositions;
	std::array<Vector3, kBossBoxCount> targetPositions;
	std::array<float, kBossBoxCount> bossDistances;

	for (size_t i = 0; i < boxes_.size(); ++i) {
		order[i] = i;
		if (boxes_[i].IsParented()) {
			worldPositions[i] = (baseTransform_ * boxes_[i].GetBaseTransform()).translate;
		} else {
			worldPositions[i] = boxes_[i].GetBaseTransform().translate;
		}

		targetPositions[i] = (returnBossTransform * boxHomeTransforms_[i]).translate;
		bossDistances[i] = Vector3Math::DistanceSq(worldPositions[i], returnBossTransform.translate);
	}

	std::sort(order.begin(), order.end(), [&](size_t a, size_t b) {
		if (bossDistances[a] == bossDistances[b]) {
			return a < b;
		}

		return bossDistances[a] > bossDistances[b];
	});

	std::array<bool, kBossBoxCount> isUsed{};

	for (size_t i = 0; i < order.size(); ++i) {
		size_t boxIndex = order[i];
		size_t targetIndex = 0;
		float nearestDistance = std::numeric_limits<float>::max();
		for (size_t j = 0; j < targetPositions.size(); ++j) {
			if (isUsed[j]) {
				continue;
			}

			const float distance = Vector3Math::DistanceSq(worldPositions[boxIndex], targetPositions[j]);
			if (distance < nearestDistance) {
				nearestDistance = distance;
				targetIndex = j;
			}
		}

		boxReturnTargetIndices_[boxIndex] = targetIndex;
		isUsed[targetIndex] = true;
	}
}

//=========帰還の処理==========

void Boss::StartBoxReturn() {
	const float angle = returnStartAngle_ * std::numbers::pi_v<float>;
	for (size_t i = 0; i < boxes_.size(); ++i) {
		Box& box = boxes_[i];
		boxReturnStartTransforms_[i] = box.GetBaseTransform();
		const Transform& home = boxHomeTransforms_[boxReturnTargetIndices_[i]];
		Vector3 toTarget;
		if (box.IsParented()) {
			toTarget = home.translate - box.GetBaseTransform().translate;
		} else {
			const Transform worldHome = baseTransform_ * home;
			const Vector3 worldDirection = worldHome.translate - box.GetBaseTransform().translate;
			toTarget = QuaternionMath::RotateVector(QuaternionMath::Inverse(baseTransform_.rotation), worldDirection);
		}

		toTarget.z = 0.0f;
		const Vector3 xyDirection = Vector3Math::NormalizeWithFallback(toTarget, { 1.0f, 0.0f, 0.0f });
		Vector3 direction = xyDirection * std::cos(angle);
		direction.z = std::sin(angle);
		if (home.translate.z < 0.0f) {
			direction.z = -direction.z;
		}

		Vector3 heading = direction;
		if (!box.IsParented()) {
			heading = QuaternionMath::RotateVector(baseTransform_.rotation, direction);
		}

		boxReturnHeadings_[i] = QuaternionMath::LookRotation(heading, { 0.0f, 1.0f, 0.0f });
	}
}

bool Boss::UpdateBoxReturn(float deltaTime, float motionTime, float motionTimer) {
	bool hasAllReturned = true;
	const bool hasRotationFinished = BossMotion::GetProgress(motionTime, motionTimer) >= 1.0f;
	for (size_t i = 0; i < boxes_.size(); ++i) {
		Box& box = boxes_[i];
		const Transform& home = boxHomeTransforms_[boxReturnTargetIndices_[i]];
		Vector3 target;
		Quaternion targetRotation = home.rotation;
		Vector3 targetScale = home.scale;
		if (box.IsParented()) {
			target = home.translate;
		} else {
			const Transform worldHome = baseTransform_ * home;
			target = worldHome.translate;
			targetRotation = worldHome.rotation;
			targetScale = worldHome.scale;
		}

		box.GetBaseTransform().rotation = BossMotion::Slerp(boxReturnStartTransforms_[i].rotation, targetRotation, motionTime, motionTimer, { SINE, EASE_INOUT });
		box.GetBaseTransform().scale = BossMotion::Lerp(boxReturnStartTransforms_[i].scale, targetScale, motionTime, motionTimer, { SINE, EASE_INOUT });
		const bool hasArrived = BossMotion::Homing(box.GetBaseTransform().translate, boxReturnHeadings_[i], target, returnSpeed_, returnTurnSpeed_ * std::numbers::pi_v<float>, returnArrivalRange_, deltaTime);
		if (!hasArrived || !hasRotationFinished) {
			hasAllReturned = false;
			continue;
		}

		box.GetBaseTransform() = home;
		box.SetParented(true);
	}

	return hasAllReturned;
}

// 帰還位置の選択

///==========================
// 調整(9割コピペ雑務なので完全AI投げ)
///==========================

#pragma region config

void Boss::DebugImGui() {
#ifdef USE_IMGUI
	auto* variables = GetGlobalVariables();

	if (ImGui::Begin("Boss Debug")) {
#ifdef NEMO_DEV_TOOLS
		ImGui::Checkbox("Wait in Root", &isRootWaiting_);
#endif
		//=============State===============
		const char* stateNames[] = { "Root", "Intro", "CircleRush", "Slash", "CubeCannon", "State4", "State5", "State6", "Defeat" };

		ImGui::BeginDisabled(state_ != State::kRoot);
		for (size_t i = 0; i < static_cast<size_t>(State::kDefeat); ++i) {
			if (ImGui::Button(stateNames[i])) {
				ChangeState(static_cast<State>(i));
			}
		}

		ImGui::EndDisabled();

		ImGui::Text("Current State: %s", stateNames[static_cast<size_t>(state_)]);


#ifdef NEMO_DEV_TOOLS
		if (ImGui::CollapsingHeader("Debug Display")) {
			ImGui::Checkbox("Show Center Line", &isCenterLineVisible_);
			ImGui::Checkbox("Show State5 Goal / Brake Lines", &isState5GuideVisible_);
		}

#endif
		if (ImGui::CollapsingHeader("Intro")) {
			ImGui::BeginDisabled(state_ != State::kRoot);
			if (ImGui::DragFloat("Wait Time##Intro", &introWaitTime_, 0.01f, 0.0f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Boss Intro", "waitTime", introWaitTime_);
			}

			if (ImGui::DragFloat("Rise Time##Intro", &introRiseTime_, 0.01f, 0.01f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Boss Intro", "riseTime", introRiseTime_);
			}

			if (ImGui::DragFloat("Rise Interval Time##Intro", &introRiseIntervalTime_, 0.01f, 0.0f, 1.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Boss Intro", "riseIntervalTime", introRiseIntervalTime_);
			}

			if (ImGui::DragFloat("Spin Time##Intro", &introSpinTime_, 0.01f, 0.01f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Boss Intro", "spinTime", introSpinTime_);
			}

			if (ImGui::DragFloat("Settle Time##Intro", &introSettleTime_, 0.01f, 0.01f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Boss Intro", "settleTime", introSettleTime_);
			}

			if (ImGui::DragFloat("Spread Scale##Intro", &introSpreadScale_, 0.01f, 1.0f, 4.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Boss Intro", "spreadScale", introSpreadScale_);
			}

			if (ImGui::DragFloat("Rotation Angle (x PI)##Intro", &introRotationAngle_, 0.01f, -4.0f, 4.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Boss Intro", "rotationAngle", introRotationAngle_);
			}

			if (ImGui::Button("Save Intro")) {
				variables->SaveFile("Boss Intro");
			}

			ImGui::EndDisabled();
		}

		if (ImGui::CollapsingHeader("Normal")) {
			ImGui::BeginDisabled(state_ != State::kRoot);
			if (ImGui::DragFloat3("Return Left", &returnPositions_[0].x, 0.1f)) {
				variables->SetValue("Boss Normal", "returnLeft", returnPositions_[0]);
			}

			if (ImGui::DragFloat3("Return Right", &returnPositions_[1].x, 0.1f)) {
				variables->SetValue("Boss Normal", "returnRight", returnPositions_[1]);
			}

			if (ImGui::DragFloat3("Box Half Size", &normalBoxHalfSize_.x, 0.05f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Boss Normal", "boxHalfSize", normalBoxHalfSize_);
			}

			if (ImGui::DragFloat("Wave Amplitude##Normal", &normalWaveAmplitude_, 0.01f, 0.0f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Boss Normal", "waveAmplitude", normalWaveAmplitude_);
			}

			if (ImGui::DragFloat("Wave Period Time##Normal", &normalWavePeriodTime_, 0.01f, 0.01f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Boss Normal", "wavePeriodTime", normalWavePeriodTime_);
			}

			if (ImGui::DragFloat("Wave Phase Step (x PI)##Normal", &normalWavePhaseStep_, 0.01f, 0.0f, 2.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Boss Normal", "wavePhaseStep", normalWavePhaseStep_);
			}

			if (ImGui::DragFloat("Boss Wave Amplitude##Normal", &normalBossWaveAmplitude_, 0.01f, 0.0f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Boss Normal", "bossWaveAmplitude", normalBossWaveAmplitude_);
			}

			if (ImGui::DragFloat("Boss Wave Period Time##Normal", &normalBossWavePeriodTime_, 0.01f, 0.01f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Boss Normal", "bossWavePeriodTime", normalBossWavePeriodTime_);
			}

			if (ImGui::DragFloat("Wait Time##Normal", &normalWaitTime_, 0.05f, 0.1f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Boss Normal", "waitTime", normalWaitTime_);
			}

			if (ImGui::DragFloat("Wave Blend Time##Normal", &normalWaveBlendTime_, 0.01f, 0.01f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Boss Normal", "waveBlendTime", normalWaveBlendTime_);
			}

			if (ImGui::DragFloat("Uncharged Damage Flash Time##Normal", &unchargedDamageFlashTime_, 0.01f, 0.0f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Boss Normal", "unchargedDamageFlashTime", unchargedDamageFlashTime_);
			}

			if (ImGui::DragFloat("Charged Damage Flash Time##Normal", &chargedDamageFlashTime_, 0.01f, 0.0f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Boss Normal", "chargedDamageFlashTime", chargedDamageFlashTime_);
			}

			if (ImGui::DragFloat("Charged Hit Shake Time", &chargedDamageShakeTime_, 0.01f, 0.0f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Boss Normal", "chargedDamageShakeTime", chargedDamageShakeTime_);
			}

			if (ImGui::DragFloat3("Charged Hit Shake Amplitude", &chargedDamageShakeAmplitude_.x, 0.01f, 0.0f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Boss Normal", "chargedDamageShakeAmplitude", chargedDamageShakeAmplitude_);
			}

			if (ImGui::DragFloat("Charged Hit Shake Frequency", &chargedDamageShakeFrequency_, 0.1f, 0.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Boss Normal", "chargedDamageShakeFrequency", chargedDamageShakeFrequency_);
			}

			if (ImGui::Button("Save Normal")) {
				variables->SaveFile("Boss Normal");
			}

			ImGui::EndDisabled();
		}

		//=============行動1===============
		if (ImGui::CollapsingHeader("Circle Rush")) {
			ImGui::BeginDisabled(state_ != State::kRoot);
			if (ImGui::DragFloat("Radius", &circleRushRadius_, 0.05f, 0.1f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Circle Rush", "radius", circleRushRadius_);
			}

			if (ImGui::DragFloat("Blink (exit margin)", &circleRushBlink_, 0.1f, 0.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Circle Rush", "blink", circleRushBlink_);
			}

			if (ImGui::DragFloat("Spread Time", &circleRushSpreadTime_, 0.05f, 0.05f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Circle Rush", "spreadTime", circleRushSpreadTime_);
			}

			if (ImGui::DragFloat("Start Height Offset", &circleRushStartHeightOffset_, 0.1f)) {
				variables->SetValue("Circle Rush", "startHeightOffset", circleRushStartHeightOffset_);
			}

			if (ImGui::DragFloat("Spread Interval Time", &circleRushSpreadIntervalTime_, 0.01f, 0.0f, 2.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Circle Rush", "spreadIntervalTime", circleRushSpreadIntervalTime_);
			}

			if (ImGui::DragFloat("Base Travel Time (speed)", &circleRushMoveTime_, 0.05f, 0.05f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Circle Rush", "moveTime", circleRushMoveTime_);
			}

			if (ImGui::DragFloat("Return Rotation Time", &circleRushReturnTime_, 0.05f, 0.05f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Circle Rush", "returnRotationTime", circleRushReturnTime_);
			}

			if (ImGui::DragFloat("Vertical Speed", &circleRushVerticalSpeed_, 0.1f, 0.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Circle Rush", "verticalSpeed", circleRushVerticalSpeed_);
			}

			if (ImGui::DragFloat("Rotation Speed (x PI/s)", &circleRushRotationSpeed_, 0.01f)) {
				variables->SetValue("Circle Rush", "rotationSpeed", circleRushRotationSpeed_);
			}

			if (ImGui::DragFloat("Shake Time", &circleRushShakeTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Circle Rush", "shakeTime", circleRushShakeTime_);
			}

			if (ImGui::DragFloat3("Shake Amplitude (Camera XYZ)", &circleRushShakeAmplitude_.x, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Circle Rush", "shakeAmplitude", circleRushShakeAmplitude_);
			}

			if (ImGui::DragFloat("Shake Frequency (Hz)", &circleRushShakeFrequency_, 1.0f, 1.0f, 120.0f, "%.0f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Circle Rush", "shakeFrequency", circleRushShakeFrequency_);
			}

			ImGui::EndDisabled();
		}

		if (ImGui::CollapsingHeader("Circle Rush Layout")) {
			ImGui::BeginDisabled(state_ != State::kRoot);
			if (ImGui::Button("Generate circle from Radius")) {
				GenerateCircleRushLayout();
				circleRushLayout_.StoreGlobalVariables();
			}

			circleRushLayout_.DebugImGui();
			ImGui::EndDisabled();
		}

		//=============行動2===============
		if (ImGui::CollapsingHeader("Slash")) {
			ImGui::BeginDisabled(state_ != State::kRoot);
			if (ImGui::DragFloat("Form Time", &slashFormTime_, 0.05f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Slash", "formTime", slashFormTime_);
			}

			if (ImGui::DragFloat("Return Time", &slashReturnTime_, 0.05f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Slash", "returnTime", slashReturnTime_);
			}

			if (ImGui::DragFloat("Chase Arrival Range", &slashArrivalRange_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Slash", "arrivalRange", slashArrivalRange_);
			}

			slashLayout_.DebugImGui();
			if (ImGui::TreeNode("Vertical Slash")) {
				if (ImGui::DragFloat("Windup Time", &slashVerticalWindupTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("Slash", "windupTime", slashVerticalWindupTime_);
				}

				if (ImGui::DragFloat("Swing Time", &slashVerticalSwingTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("Slash", "swingTime", slashVerticalSwingTime_);
				}

				if (ImGui::DragFloat("Recovery Time", &slashVerticalRecoveryTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("Slash", "verticalRecoveryTime", slashVerticalRecoveryTime_);
				}

				if (ImGui::DragFloat("Vertical Min Height (Boss Y)", &slashVerticalMinHeight_, 0.1f)) {
					variables->SetValue("Slash", "verticalMinHeight", slashVerticalMinHeight_);
				}

				if (ImGui::DragFloat("Chase Speed", &slashVerticalChaseSpeed_, 0.1f, 0.1f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("Slash", "chaseSpeed", slashVerticalChaseSpeed_);
				}

				if (ImGui::DragFloat("Chase Time", &slashVerticalChaseTime_, 0.05f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("Slash", "chaseTime", slashVerticalChaseTime_);
				}

				if (ImGui::DragFloat("Chase Acceleration", &slashVerticalChaseAcceleration_, 0.1f, 0.1f, 200.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("Slash", "chaseAcceleration", slashVerticalChaseAcceleration_);
				}

				if (ImGui::DragFloat("Aim Pause Time", &slashVerticalAimPauseTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("Slash", "aimPauseTime", slashVerticalAimPauseTime_);
				}

				if (ImGui::DragFloat("Windup Angle (x PI)", &slashVerticalWindupAngle_, 0.01f)) {
					variables->SetValue("Slash", "windupAngle", slashVerticalWindupAngle_);
				}

				if (ImGui::DragFloat("Vertical Slash Angle (x PI)", &slashVerticalAngle_, 0.01f)) {
					variables->SetValue("Slash", "verticalAngle", slashVerticalAngle_);
				}

				if (ImGui::DragFloat("Shake Time", &slashVerticalShakeTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("Slash", "shakeTime", slashVerticalShakeTime_);
				}

				if (ImGui::DragFloat3("Shake Amplitude (Camera XYZ)", &slashVerticalShakeAmplitude_.x, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("Slash", "shakeAmplitude", slashVerticalShakeAmplitude_);
				}

				if (ImGui::DragFloat("Shake Frequency (Hz)", &slashVerticalShakeFrequency_, 1.0f, 1.0f, 120.0f, "%.0f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("Slash", "shakeFrequency", slashVerticalShakeFrequency_);
				}

				if (ImGui::Button("Test Shake")) {
					BossMotion::Shake(camera_, slashVerticalShakeTime_, slashVerticalShakeAmplitude_, slashVerticalShakeFrequency_);
				}

				ImGui::TreePop();
			}

			if (ImGui::TreeNode("Horizontal Slash")) {
				if (ImGui::DragFloat("Windup Time", &slashHorizontalWindupTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("Slash", "horizontalWindupTime", slashHorizontalWindupTime_);
				}

				if (ImGui::DragFloat("Swing Time", &slashHorizontalSwingTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("Slash", "horizontalSwingTime", slashHorizontalSwingTime_);
				}

				if (ImGui::DragFloat("Horizontal Ready Time", &slashReadyTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("Slash", "readyTime", slashReadyTime_);
				}

				if (ImGui::DragFloat("Recovery Time", &slashRecoveryTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("Slash", "recoveryTime", slashRecoveryTime_);
				}

				if (ImGui::DragFloat("Chase Speed", &slashHorizontalChaseSpeed_, 0.1f, 0.1f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("Slash", "horizontalChaseSpeed", slashHorizontalChaseSpeed_);
				}

				if (ImGui::DragFloat("Chase Time", &slashHorizontalChaseTime_, 0.05f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("Slash", "horizontalChaseTime", slashHorizontalChaseTime_);
				}

				if (ImGui::DragFloat("Chase Acceleration", &slashHorizontalChaseAcceleration_, 0.1f, 0.1f, 200.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("Slash", "horizontalChaseAcceleration", slashHorizontalChaseAcceleration_);
				}

				if (ImGui::DragFloat("Aim Pause Time", &slashHorizontalAimPauseTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("Slash", "horizontalAimPauseTime", slashHorizontalAimPauseTime_);
				}

				if (ImGui::DragFloat("Player Distance (Boss Center X)", &slashHorizontalDistance_, 0.1f, 0.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("Slash", "horizontalDistance", slashHorizontalDistance_);
				}

				if (ImGui::DragFloat("Windup Angle (x PI)", &slashHorizontalWindupAngle_, 0.01f)) {
					variables->SetValue("Slash", "horizontalWindupAngle", slashHorizontalWindupAngle_);
				}

				if (ImGui::DragFloat("Horizontal Slash Angle (x PI)", &slashHorizontalAngle_, 0.01f)) {
					variables->SetValue("Slash", "horizontalAngle", slashHorizontalAngle_);
				}

				if (ImGui::DragFloat("Shake Time", &slashHorizontalShakeTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("Slash", "horizontalShakeTime", slashHorizontalShakeTime_);
				}

				if (ImGui::DragFloat3("Shake Amplitude (Camera XYZ)", &slashHorizontalShakeAmplitude_.x, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("Slash", "horizontalShakeAmplitude", slashHorizontalShakeAmplitude_);
				}

				if (ImGui::DragFloat("Shake Frequency (Hz)", &slashHorizontalShakeFrequency_, 1.0f, 1.0f, 120.0f, "%.0f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("Slash", "horizontalShakeFrequency", slashHorizontalShakeFrequency_);
				}

				if (ImGui::Button("Test Shake")) {
					BossMotion::Shake(camera_, slashHorizontalShakeTime_, slashHorizontalShakeAmplitude_, slashHorizontalShakeFrequency_);
				}

				ImGui::TreePop();
			}

			ImGui::EndDisabled();
		}

		//=============行動3===============
		if (ImGui::CollapsingHeader("CubeCannon")) {
			ImGui::BeginDisabled(state_ != State::kRoot);
			if (ImGui::DragFloat("Height##CubeCannon", &cubeCannonHeight_, 0.1f)) {
				variables->SetValue("CubeCannon", "height", cubeCannonHeight_);
			}

			if (ImGui::DragFloat("Ring Radius", &cubeCannonRadius_, 0.05f, 0.0f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("CubeCannon", "radius", cubeCannonRadius_);
			}

			if (ImGui::DragFloat("Rotation Speed (x PI/s)", &cubeCannonRotationSpeed_, 0.01f)) {
				variables->SetValue("CubeCannon", "rotationSpeed", cubeCannonRotationSpeed_);
			}

			if (ImGui::DragFloat("Rear Distance", &cubeCannonRearDistance_, 0.05f, 0.0f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("CubeCannon", "rearDistance", cubeCannonRearDistance_);
			}

			if (ImGui::DragFloat("Rear Spacing", &cubeCannonRearSpacing_, 0.05f, 0.0f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("CubeCannon", "rearSpacing", cubeCannonRearSpacing_);
			}

			if (ImGui::DragFloat("Ring Form Time", &cubeCannonFormTime_, 0.01f, 0.0f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("CubeCannon", "formTime", cubeCannonFormTime_);
			}

			if (ImGui::DragFloat("Rise Time", &cubeCannonRiseTime_, 0.01f, 0.0f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("CubeCannon", "riseTime", cubeCannonRiseTime_);
			}

			if (ImGui::DragFloat("Wait Above Time", &cubeCannonWaitTime_, 0.01f, 0.0f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("CubeCannon", "waitTime", cubeCannonWaitTime_);
			}

			if (ImGui::DragFloat("Fall Time", &cubeCannonFallTime_, 0.01f, 0.0f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("CubeCannon", "fallTime", cubeCannonFallTime_);
			}

			if (ImGui::DragFloat("Fly Height", &cubeCannonFlyHeight_, 0.01f, 0.0f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("CubeCannon", "flyHeight", cubeCannonFlyHeight_);
			}

			if (ImGui::DragFloat("Wave Amplitude", &cubeCannonWaveAmplitude_, 0.01f, 0.0f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("CubeCannon", "waveAmplitude", cubeCannonWaveAmplitude_);
			}

			if (ImGui::DragFloat("Wave Period Time (Seconds)", &cubeCannonWavePeriodTime_, 0.01f, 0.01f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("CubeCannon", "wavePeriodTime", cubeCannonWavePeriodTime_);
			}

			for (size_t i = 0; i < cubeCannonShotSettings_.size(); ++i) {
				const std::string name = "Shot" + std::to_string(i + 1);
				if (!ImGui::TreeNode(name.c_str())) {
					continue;
				}

				auto& settings = cubeCannonShotSettings_[i];
				const std::string prefix = name + ".";
				if (ImGui::DragFloat("Delay Before Load", &settings.loadWaitTime, 0.01f, 0.0f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("CubeCannon", prefix + "loadWaitTime", settings.loadWaitTime);
				}

				if (ImGui::DragFloat("Load Time", &settings.loadTime, 0.01f, 0.0f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("CubeCannon", prefix + "loadTime", settings.loadTime);
				}

				if (ImGui::DragFloat("Load Distance Behind Ring", &settings.loadDistance, 0.01f, 0.0f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("CubeCannon", prefix + "loadDistance", settings.loadDistance);
				}

				if (ImGui::DragFloat("Charge Time", &settings.chargeTime, 0.01f, 0.0f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("CubeCannon", prefix + "chargeTime", settings.chargeTime);
				}

				if (ImGui::DragFloat("Charge Shake Amplitude", &settings.chargeAmplitude, 0.01f, 0.0f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("CubeCannon", prefix + "chargeAmplitude", settings.chargeAmplitude);
				}

				if (ImGui::DragFloat("Charge Shake Period Time", &settings.chargePeriodTime, 0.01f, 0.01f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("CubeCannon", prefix + "chargePeriodTime", settings.chargePeriodTime);
				}

				if (ImGui::DragFloat("Aim Response", &settings.aimResponse, 0.01f, 0.1f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("CubeCannon", prefix + "aimResponse", settings.aimResponse);
				}

				if (ImGui::DragFloat("Charge Ring Radius", &settings.chargeRadius, 0.01f, 0.0f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("CubeCannon", prefix + "chargeRadius", settings.chargeRadius);
				}

				if (ImGui::DragFloat("Shot Ring Close Time", &settings.closeTime, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("CubeCannon", prefix + "closeTime", settings.closeTime);
				}

				if (ImGui::DragFloat("Shot Speed", &settings.shotSpeed, 0.01f, 0.1f, 200.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("CubeCannon", prefix + "shotSpeed", settings.shotSpeed);
				}

				if (ImGui::DragFloat("Shot Opening Clearance", &settings.shotClearance, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("CubeCannon", prefix + "shotClearance", settings.shotClearance);
				}

				if (ImGui::DragFloat("Shot Exit Margin", &settings.shotExitMargin, 0.01f, 0.0f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
					variables->SetValue("CubeCannon", prefix + "shotExitMargin", settings.shotExitMargin);
				}

				ImGui::TreePop();
			}

			if (ImGui::DragFloat("Return Time", &cubeCannonReturnTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("CubeCannon", "returnTime", cubeCannonReturnTime_);
			}

			if (ImGui::DragFloat3("After Shot Offset (World XYZ)", &cubeCannonGatherOffset_.x, 0.05f)) {
				variables->SetValue("CubeCannon", "gatherOffset", cubeCannonGatherOffset_);
			}

			if (ImGui::DragFloat("After Shot Spacing", &cubeCannonGatherSpacing_, 0.05f, 0.0f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("CubeCannon", "gatherSpacing", cubeCannonGatherSpacing_);
			}

			if (ImGui::DragFloat("Camera Look Angle (x PI)##CubeCannon", &cubeCannonCameraLookAngle_, 0.005f, 0.0f, 0.25f, "%.3f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("CubeCannon", "cameraLookAngle", cubeCannonCameraLookAngle_);
			}

			if (ImGui::DragFloat("Camera Response##CubeCannon", &cubeCannonCameraResponse_, 0.1f, 0.1f, 100.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("CubeCannon", "cameraResponse", cubeCannonCameraResponse_);
			}

			if (ImGui::DragFloat("Camera Return Response##CubeCannon", &cubeCannonCameraReturnResponse_, 0.1f, 0.1f, 100.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("CubeCannon", "cameraReturnResponse", cubeCannonCameraReturnResponse_);
			}

			if (ImGui::Button("Save CubeCannon")) {
				variables->SaveFile("CubeCannon");
			}

			ImGui::EndDisabled();
			if (state_ == State::kCubeCannon && ImGui::Button("Finish CubeCannon Preview")) {
				ChangeState(State::kRoot);
			}
		}

		if (ImGui::CollapsingHeader("State4")) {
			ImGui::BeginDisabled(state_ != State::kRoot);
			if (ImGui::DragFloat("Rise Interval Time", &state4RiseIntervalTime_, 0.01f, 0.0f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State4", "riseIntervalTime", state4RiseIntervalTime_);
			}

			if (ImGui::DragFloat("Rise Time", &state4RiseTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State4", "riseTime", state4RiseTime_);
			}

			if (ImGui::DragFloat("Rise Height", &state4RiseHeight_, 0.1f, 0.0f, 50.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State4", "riseHeight", state4RiseHeight_);
			}

			if (ImGui::DragFloat("Appear Interval Time", &state4AppearIntervalTime_, 0.01f, 0.0f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State4", "appearIntervalTime", state4AppearIntervalTime_);
			}

			if (ImGui::DragFloat("Camera Look Angle (x PI)##State4", &state4CameraLookAngle_, 0.005f, 0.0f, 0.25f, "%.3f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State4", "cameraLookAngle", state4CameraLookAngle_);
			}

			if (ImGui::DragFloat("Camera Response##State4", &state4CameraResponse_, 0.1f, 0.1f, 100.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State4", "cameraResponse", state4CameraResponse_);
			}

			if (ImGui::DragFloat("Camera Zoom##State4", &state4CameraZoom_, 0.01f, 0.1f, 4.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State4", "cameraZoom", state4CameraZoom_);
			}

			if (ImGui::DragFloat("Camera Height Offset##State4", &state4CameraHeightOffset_, 0.1f)) {
				variables->SetValue("State4", "cameraHeightOffset", state4CameraHeightOffset_);
			}

			if (ImGui::DragFloat("Descend Time##State4", &state4DescendTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State4", "descendTime", state4DescendTime_);
			}

			if (ImGui::DragFloat("Charge Time##State4", &state4ChargeTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State4", "chargeTime", state4ChargeTime_);
			}

			if (ImGui::DragFloat("Drop Time##State4", &state4DropTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State4", "dropTime", state4DropTime_);
			}

			if (ImGui::DragFloat("Spin Speed (x PI/s)##State4", &state4SpinSpeed_, 0.1f, -100.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State4", "spinSpeed", state4SpinSpeed_);
			}

			if (ImGui::DragFloat("Upper Inset##State4", &state4UpperInset_, 0.1f, 0.0f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State4", "upperInset", state4UpperInset_);
			}

			if (ImGui::DragFloat("Outside Margin##State4", &state4OutsideMargin_, 0.1f, 0.0f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State4", "outsideMargin", state4OutsideMargin_);
			}

			if (ImGui::DragFloat("Return Time##State4", &state4ReturnTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State4", "returnTime", state4ReturnTime_);
			}

			if (ImGui::DragFloat("Bounce Up Speed##State4", &state4BounceUpSpeed_, 0.1f, 0.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State4", "bounceUpSpeed", state4BounceUpSpeed_);
			}

			if (ImGui::DragFloat("Bounce Z Velocity##State4", &state4BounceZVelocity_, 0.1f, -100.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State4", "bounceZVelocity", state4BounceZVelocity_);
			}

			if (ImGui::DragFloat("Bounce Gravity Acceleration##State4", &state4BounceGravityAcceleration_, 0.1f, 0.1f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State4", "bounceGravityAcceleration", state4BounceGravityAcceleration_);
			}

			if (ImGui::DragFloat("Shake Time##State4", &state4ShakeTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State4", "shakeTime", state4ShakeTime_);
			}

			if (ImGui::DragFloat3("Shake Amplitude##State4", &state4ShakeAmplitude_.x, 0.01f, 0.0f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State4", "shakeAmplitude", state4ShakeAmplitude_);
			}

			if (ImGui::DragFloat("Shake Frequency##State4", &state4ShakeFrequency_, 0.1f, 0.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State4", "shakeFrequency", state4ShakeFrequency_);
			}

			if (ImGui::Button("Save State4")) {
				variables->SaveFile("State4");
			}

			ImGui::EndDisabled();
			if (state_ == State::kState4 && ImGui::Button("Finish State4 Preview")) {
				ChangeState(State::kRoot);
			}
		}

		if (ImGui::CollapsingHeader("State5")) {
			ImGui::BeginDisabled(state_ != State::kRoot);
			state5Layout_.DebugImGui();
#ifdef NEMO_DEV_TOOLS
			ImGui::TextColored({0.2f, 1.0f, 0.3f, 1.0f}, "Green: Goal");
			ImGui::TextColored({1.0f, 0.6f, 0.1f, 1.0f}, "Orange: Brake start");
#endif
			if (ImGui::DragFloat("Form Time##State5", &state5FormTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State5", "formTime", state5FormTime_);
			}

			if (ImGui::DragFloat("Turn Time##State5", &state5TurnTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State5", "turnTime", state5TurnTime_);
			}

			if (ImGui::DragFloat("Charge Time##State5", &state5ChargeTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State5", "chargeTime", state5ChargeTime_);
			}

			if (ImGui::DragFloat("Windup Time##State5", &state5WindupTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State5", "windupTime", state5WindupTime_);
			}

			if (ImGui::DragFloat("Rush Acceleration##State5", &state5RushAcceleration_, 1.0f, 0.1f, 2000.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State5", "rushAcceleration", state5RushAcceleration_);
			}

			if (ImGui::DragFloat("Brake Distance##State5", &state5BrakeDistance_, 0.1f, 0.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State5", "brakeDistance", state5BrakeDistance_);
			}

			if (ImGui::DragFloat("Brake End Speed##State5", &state5BrakeEndSpeed_, 0.1f, 0.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State5", "brakeEndSpeed", state5BrakeEndSpeed_);
			}

			if (ImGui::DragFloat("Return Time##State5", &state5ReturnTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State5", "returnTime", state5ReturnTime_);
			}

			if (ImGui::DragFloat("Vertical Shake Strength##State5", &state5ShakeStrength_, 0.001f, 0.0f, 1.0f, "%.4f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State5", "shakeStrength", state5ShakeStrength_);
			}

			if (ImGui::DragFloat("Shake Frequency##State5", &state5ShakeFrequency_, 0.1f, 0.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State5", "shakeFrequency", state5ShakeFrequency_);
			}

			if (ImGui::DragFloat("Rotation Speed (x PI/s)##State5", &state5RotationSpeed_, 0.01f, 0.0f, 30.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State5", "rotationSpeed", state5RotationSpeed_);
			}

			if (ImGui::DragFloat("Windup Distance##State5", &state5WindupDistance_, 0.1f, 0.0f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State5", "windupDistance", state5WindupDistance_);
			}

			if (ImGui::DragFloat("Exit Margin##State5", &state5ExitMargin_, 0.1f, 0.0f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State5", "exitMargin", state5ExitMargin_);
			}

			if (ImGui::DragFloat("Radius##State5", &state5Radius_, 0.05f, 0.0f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("State5", "radius", state5Radius_);
			}

			if (ImGui::DragFloat("Left Rush X##State5", &state5LeftRushPosition_.x, 0.1f)) {
				variables->SetValue("State5", "leftRushPosition", state5LeftRushPosition_);
			}

			if (ImGui::DragFloat("Right Rush X##State5", &state5RightRushPosition_.x, 0.1f)) {
				variables->SetValue("State5", "rightRushPosition", state5RightRushPosition_);
			}

			if (ImGui::Button("Save State5")) {
				state5Layout_.StoreGlobalVariables();
				variables->SaveFile("State5");
			}

			ImGui::EndDisabled();
		}

		if (ImGui::CollapsingHeader("Box Return")) {
			ImGui::BeginDisabled(state_ != State::kRoot);
			if (ImGui::SliderFloat("Return Start Angle (x PI)", &returnStartAngle_, 0.0f, 1.0f, "%.2f")) {
				variables->SetValue("Box Return", "startAngle", returnStartAngle_);
			}

			if (ImGui::DragFloat("Return Speed", &returnSpeed_, 0.1f, 0.1f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Box Return", "speed", returnSpeed_);
			}

			if (ImGui::DragFloat("Return Turn Speed (x PI/s)", &returnTurnSpeed_, 0.01f, 0.01f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Box Return", "turnSpeed", returnTurnSpeed_);
			}

			if (ImGui::DragFloat("Arrival Range", &returnArrivalRange_, 0.01f, 0.01f, 1.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Box Return", "arrivalRange", returnArrivalRange_);
			}

			ImGui::EndDisabled();
		}
	}

	ImGui::End();
#endif
}

///==========================
// 調整項目
///==========================

void Boss::RegisterGlobalVariables() {
	auto* variables = GetGlobalVariables();
	variables->CreateGroup("Boss Intro");
	variables->AddItem("Boss Intro", "waitTime", introWaitTime_);
	variables->AddItem("Boss Intro", "riseTime", introRiseTime_);
	variables->AddItem("Boss Intro", "riseIntervalTime", introRiseIntervalTime_);
	variables->AddItem("Boss Intro", "spinTime", introSpinTime_);
	variables->AddItem("Boss Intro", "settleTime", introSettleTime_);
	variables->AddItem("Boss Intro", "spreadScale", introSpreadScale_);
	variables->AddItem("Boss Intro", "rotationAngle", introRotationAngle_);
	variables->CreateGroup("Boss Normal");
	variables->AddItem("Boss Normal", "returnLeft", returnPositions_[0]);
	variables->AddItem("Boss Normal", "returnRight", returnPositions_[1]);
	variables->AddItem("Boss Normal", "boxHalfSize", normalBoxHalfSize_);
	variables->AddItem("Boss Normal", "unchargedDamageFlashTime", unchargedDamageFlashTime_);
	variables->AddItem("Boss Normal", "chargedDamageFlashTime", chargedDamageFlashTime_);
	variables->AddItem("Boss Normal", "chargedDamageShakeFrequency", chargedDamageShakeFrequency_);
	variables->AddItem("Boss Normal", "chargedDamageShakeAmplitude", chargedDamageShakeAmplitude_);
	variables->AddItem("Boss Normal", "chargedDamageShakeTime", chargedDamageShakeTime_);
	variables->AddItem("Boss Normal", "waitTime", normalWaitTime_);
	variables->AddItem("Boss Normal", "bossWavePeriodTime", normalBossWavePeriodTime_);
	variables->AddItem("Boss Normal", "bossWaveAmplitude", normalBossWaveAmplitude_);
	variables->AddItem("Boss Normal", "wavePhaseStep", normalWavePhaseStep_);
	variables->AddItem("Boss Normal", "wavePeriodTime", normalWavePeriodTime_);
	variables->AddItem("Boss Normal", "waveBlendTime", normalWaveBlendTime_);
	variables->AddItem("Boss Normal", "waveAmplitude", normalWaveAmplitude_);
	variables->CreateGroup("Circle Rush");
	variables->AddItem("Circle Rush", "radius", circleRushRadius_);
	variables->AddItem("Circle Rush", "blink", circleRushBlink_);
	variables->AddItem("Circle Rush", "spreadTime", circleRushSpreadTime_);
	variables->AddItem("Circle Rush", "spreadIntervalTime", circleRushSpreadIntervalTime_);
	variables->AddItem("Circle Rush", "startHeightOffset", circleRushStartHeightOffset_);
	variables->AddItem("Circle Rush", "moveTime", circleRushMoveTime_);
	variables->AddItem("Circle Rush", "returnRotationTime", circleRushReturnTime_);
	variables->AddItem("Circle Rush", "verticalSpeed", circleRushVerticalSpeed_);
	variables->AddItem("Circle Rush", "rotationSpeed", circleRushRotationSpeed_);
	variables->AddItem("Circle Rush", "shakeTime", circleRushShakeTime_);
	variables->AddItem("Circle Rush", "shakeAmplitude", circleRushShakeAmplitude_);
	variables->AddItem("Circle Rush", "shakeFrequency", circleRushShakeFrequency_);
	variables->CreateGroup("Slash");
	variables->AddItem("Slash", "formTime", slashFormTime_);
	variables->AddItem("Slash", "returnTime", slashReturnTime_);
	variables->AddItem("Slash", "windupTime", slashVerticalWindupTime_);
	variables->ApplyValue("Slash", "windupTime", slashHorizontalWindupTime_);
	variables->AddItem("Slash", "horizontalWindupTime", slashHorizontalWindupTime_);
	variables->AddItem("Slash", "swingTime", slashVerticalSwingTime_);
	variables->AddItem("Slash", "verticalRecoveryTime", slashVerticalRecoveryTime_);
	variables->ApplyValue("Slash", "swingTime", slashHorizontalSwingTime_);
	variables->AddItem("Slash", "horizontalSwingTime", slashHorizontalSwingTime_);
	variables->AddItem("Slash", "shakeTime", slashVerticalShakeTime_);
	variables->ApplyValue("Slash", "shakeTime", slashHorizontalShakeTime_);
	variables->AddItem("Slash", "horizontalShakeTime", slashHorizontalShakeTime_);
	variables->AddItem("Slash", "shakeAmplitude", slashVerticalShakeAmplitude_);
	variables->ApplyValue("Slash", "shakeAmplitude", slashHorizontalShakeAmplitude_);
	variables->AddItem("Slash", "horizontalShakeAmplitude", slashHorizontalShakeAmplitude_);
	variables->AddItem("Slash", "shakeFrequency", slashVerticalShakeFrequency_);
	variables->ApplyValue("Slash", "shakeFrequency", slashHorizontalShakeFrequency_);
	variables->AddItem("Slash", "horizontalShakeFrequency", slashHorizontalShakeFrequency_);
	variables->AddItem("Slash", "readyTime", slashReadyTime_);
	variables->AddItem("Slash", "recoveryTime", slashRecoveryTime_);
	variables->AddItem("Slash", "verticalMinHeight", slashVerticalMinHeight_);
	variables->AddItem("Slash", "chaseSpeed", slashVerticalChaseSpeed_);
	variables->ApplyValue("Slash", "chaseSpeed", slashHorizontalChaseSpeed_);
	variables->AddItem("Slash", "horizontalChaseSpeed", slashHorizontalChaseSpeed_);
	variables->AddItem("Slash", "chaseTime", slashVerticalChaseTime_);
	variables->ApplyValue("Slash", "chaseTime", slashHorizontalChaseTime_);
	variables->AddItem("Slash", "horizontalChaseTime", slashHorizontalChaseTime_);
	variables->AddItem("Slash", "chaseAcceleration", slashVerticalChaseAcceleration_);
	variables->ApplyValue("Slash", "chaseAcceleration", slashHorizontalChaseAcceleration_);
	variables->AddItem("Slash", "horizontalChaseAcceleration", slashHorizontalChaseAcceleration_);
	variables->AddItem("Slash", "arrivalRange", slashArrivalRange_);
	variables->AddItem("Slash", "aimPauseTime", slashVerticalAimPauseTime_);
	variables->ApplyValue("Slash", "aimPauseTime", slashHorizontalAimPauseTime_);
	variables->AddItem("Slash", "horizontalAimPauseTime", slashHorizontalAimPauseTime_);
	variables->AddItem("Slash", "horizontalDistance", slashHorizontalDistance_);
	variables->AddItem("Slash", "windupAngle", slashVerticalWindupAngle_);
	variables->ApplyValue("Slash", "windupAngle", slashHorizontalWindupAngle_);
	variables->AddItem("Slash", "horizontalWindupAngle", slashHorizontalWindupAngle_);
	variables->AddItem("Slash", "verticalAngle", slashVerticalAngle_);
	variables->AddItem("Slash", "horizontalAngle", slashHorizontalAngle_);
	variables->CreateGroup("CubeCannon");
	variables->AddItem("CubeCannon", "cameraResponse", cubeCannonCameraResponse_);
	variables->AddItem("CubeCannon", "cameraReturnResponse", cubeCannonCameraReturnResponse_);
	variables->AddItem("CubeCannon", "cameraLookAngle", cubeCannonCameraLookAngle_);
	variables->AddItem("CubeCannon", "radius", cubeCannonRadius_);
	variables->AddItem("CubeCannon", "height", cubeCannonHeight_);
	variables->AddItem("CubeCannon", "rotationSpeed", cubeCannonRotationSpeed_);
	variables->AddItem("CubeCannon", "rearDistance", cubeCannonRearDistance_);
	variables->AddItem("CubeCannon", "rearSpacing", cubeCannonRearSpacing_);
	variables->AddItem("CubeCannon", "formTime", cubeCannonFormTime_);
	variables->AddItem("CubeCannon", "riseTime", cubeCannonRiseTime_);
	variables->AddItem("CubeCannon", "waitTime", cubeCannonWaitTime_);
	variables->AddItem("CubeCannon", "fallTime", cubeCannonFallTime_);
	variables->AddItem("CubeCannon", "flyHeight", cubeCannonFlyHeight_);
	variables->AddItem("CubeCannon", "waveAmplitude", cubeCannonWaveAmplitude_);
	variables->AddItem("CubeCannon", "wavePeriodTime", cubeCannonWavePeriodTime_);
	variables->AddItem("CubeCannon", "returnTime", cubeCannonReturnTime_);
	variables->AddItem("CubeCannon", "gatherOffset", cubeCannonGatherOffset_);
	variables->AddItem("CubeCannon", "gatherSpacing", cubeCannonGatherSpacing_);
	for (size_t i = 0; i < cubeCannonShotSettings_.size(); ++i) {
		auto& settings = cubeCannonShotSettings_[i];
		const std::string prefix = "Shot" + std::to_string(i + 1) + ".";
		variables->AddItem("CubeCannon", prefix + "loadWaitTime", settings.loadWaitTime);
		variables->AddItem("CubeCannon", prefix + "loadTime", settings.loadTime);
		variables->AddItem("CubeCannon", prefix + "loadDistance", settings.loadDistance);
		variables->AddItem("CubeCannon", prefix + "chargeTime", settings.chargeTime);
		variables->AddItem("CubeCannon", prefix + "chargeAmplitude", settings.chargeAmplitude);
		variables->AddItem("CubeCannon", prefix + "chargePeriodTime", settings.chargePeriodTime);
		variables->AddItem("CubeCannon", prefix + "aimResponse", settings.aimResponse);
		variables->AddItem("CubeCannon", prefix + "chargeRadius", settings.chargeRadius);
		variables->AddItem("CubeCannon", prefix + "closeTime", settings.closeTime);
		variables->AddItem("CubeCannon", prefix + "shotSpeed", settings.shotSpeed);
		variables->AddItem("CubeCannon", prefix + "shotClearance", settings.shotClearance);
		variables->AddItem("CubeCannon", prefix + "shotExitMargin", settings.shotExitMargin);
	}

	variables->CreateGroup("State4");
	variables->AddItem("State4", "cameraZoom", state4CameraZoom_);
	variables->AddItem("State4", "cameraHeightOffset", state4CameraHeightOffset_);
	variables->AddItem("State4", "cameraResponse", state4CameraResponse_);
	variables->AddItem("State4", "cameraLookAngle", state4CameraLookAngle_);
	variables->AddItem("State4", "riseIntervalTime", state4RiseIntervalTime_);
	variables->AddItem("State4", "riseTime", state4RiseTime_);
	variables->AddItem("State4", "riseHeight", state4RiseHeight_);
	variables->AddItem("State4", "appearIntervalTime", state4AppearIntervalTime_);
	variables->AddItem("State4", "outsideMargin", state4OutsideMargin_);
	variables->AddItem("State4", "upperInset", state4UpperInset_);
	variables->AddItem("State4", "spinSpeed", state4SpinSpeed_);
	variables->AddItem("State4", "dropTime", state4DropTime_);
	variables->AddItem("State4", "shakeTime", state4ShakeTime_);
	variables->AddItem("State4", "shakeAmplitude", state4ShakeAmplitude_);
	variables->AddItem("State4", "shakeFrequency", state4ShakeFrequency_);
	variables->AddItem("State4", "bounceGravityAcceleration", state4BounceGravityAcceleration_);
	variables->AddItem("State4", "bounceZVelocity", state4BounceZVelocity_);
	variables->AddItem("State4", "bounceUpSpeed", state4BounceUpSpeed_);
	variables->AddItem("State4", "returnTime", state4ReturnTime_);
	variables->AddItem("State4", "chargeTime", state4ChargeTime_);
	variables->AddItem("State4", "descendTime", state4DescendTime_);
	variables->CreateGroup("Box Return");
	variables->AddItem("Box Return", "startAngle", returnStartAngle_);
	variables->AddItem("Box Return", "speed", returnSpeed_);
	variables->AddItem("Box Return", "turnSpeed", returnTurnSpeed_);
	variables->AddItem("Box Return", "arrivalRange", returnArrivalRange_);

	variables->CreateGroup("State5");
	variables->AddItem("State5", "formTime", state5FormTime_);
	variables->AddItem("State5", "chargeTime", state5ChargeTime_);
	variables->AddItem("State5", "turnTime", state5TurnTime_);
	variables->AddItem("State5", "windupTime", state5WindupTime_);
	variables->AddItem("State5", "rushAcceleration", state5RushAcceleration_);
	variables->AddItem("State5", "brakeDistance", state5BrakeDistance_);
	variables->AddItem("State5", "brakeEndSpeed", state5BrakeEndSpeed_);
	variables->AddItem("State5", "returnTime", state5ReturnTime_);
	variables->AddItem("State5", "rotationSpeed", state5RotationSpeed_);
	variables->AddItem("State5", "shakeStrength", state5ShakeStrength_);
	variables->AddItem("State5", "shakeFrequency", state5ShakeFrequency_);
	variables->AddItem("State5", "windupDistance", state5WindupDistance_);
	variables->AddItem("State5", "exitMargin", state5ExitMargin_);
	variables->AddItem("State5", "radius", state5Radius_);
	variables->AddItem("State5", "leftRushPosition", state5LeftRushPosition_);
	variables->AddItem("State5", "rightRushPosition", state5RightRushPosition_);

}

void Boss::ApplyGlobalVariables() {
	auto* variables = GetGlobalVariables();
	variables->ApplyValue("Boss Intro", "waitTime", introWaitTime_);
	variables->ApplyValue("Boss Intro", "riseTime", introRiseTime_);
	variables->ApplyValue("Boss Intro", "riseIntervalTime", introRiseIntervalTime_);
	variables->ApplyValue("Boss Intro", "spinTime", introSpinTime_);
	variables->ApplyValue("Boss Intro", "settleTime", introSettleTime_);
	variables->ApplyValue("Boss Intro", "spreadScale", introSpreadScale_);
	variables->ApplyValue("Boss Intro", "rotationAngle", introRotationAngle_);
	variables->ApplyValue("Boss Normal", "returnLeft", returnPositions_[0]);
	variables->ApplyValue("Boss Normal", "returnRight", returnPositions_[1]);
	variables->ApplyValue("Boss Normal", "boxHalfSize", normalBoxHalfSize_);
	variables->ApplyValue("Boss Normal", "unchargedDamageFlashTime", unchargedDamageFlashTime_);
	variables->ApplyValue("Boss Normal", "chargedDamageFlashTime", chargedDamageFlashTime_);
	variables->ApplyValue("Boss Normal", "chargedDamageShakeFrequency", chargedDamageShakeFrequency_);
	variables->ApplyValue("Boss Normal", "chargedDamageShakeAmplitude", chargedDamageShakeAmplitude_);
	variables->ApplyValue("Boss Normal", "chargedDamageShakeTime", chargedDamageShakeTime_);
	variables->ApplyValue("Boss Normal", "waitTime", normalWaitTime_);
	normalWaitTime_ = std::max(normalWaitTime_, 0.1f);
	variables->ApplyValue("Boss Normal", "bossWavePeriodTime", normalBossWavePeriodTime_);
	variables->ApplyValue("Boss Normal", "bossWaveAmplitude", normalBossWaveAmplitude_);
	variables->ApplyValue("Boss Normal", "wavePhaseStep", normalWavePhaseStep_);
	variables->ApplyValue("Boss Normal", "wavePeriodTime", normalWavePeriodTime_);
	variables->ApplyValue("Boss Normal", "waveBlendTime", normalWaveBlendTime_);
	variables->ApplyValue("Boss Normal", "waveAmplitude", normalWaveAmplitude_);
	variables->ApplyValue("Circle Rush", "radius", circleRushRadius_);
	variables->ApplyValue("Circle Rush", "blink", circleRushBlink_);
	variables->ApplyValue("Circle Rush", "spreadTime", circleRushSpreadTime_);
	variables->ApplyValue("Circle Rush", "spreadIntervalTime", circleRushSpreadIntervalTime_);
	variables->ApplyValue("Circle Rush", "startHeightOffset", circleRushStartHeightOffset_);
	circleRushSpreadIntervalTime_ = (std::max)(circleRushSpreadIntervalTime_, 0.0f);
	variables->ApplyValue("Circle Rush", "moveTime", circleRushMoveTime_);
	variables->ApplyValue("Circle Rush", "returnRotationTime", circleRushReturnTime_);
	variables->ApplyValue("Circle Rush", "verticalSpeed", circleRushVerticalSpeed_);
	variables->ApplyValue("Circle Rush", "rotationSpeed", circleRushRotationSpeed_);
	variables->ApplyValue("Circle Rush", "shakeTime", circleRushShakeTime_);
	variables->ApplyValue("Circle Rush", "shakeAmplitude", circleRushShakeAmplitude_);
	variables->ApplyValue("Circle Rush", "shakeFrequency", circleRushShakeFrequency_);
	variables->ApplyValue("Slash", "formTime", slashFormTime_);
	variables->ApplyValue("Slash", "returnTime", slashReturnTime_);
	variables->ApplyValue("Slash", "windupTime", slashVerticalWindupTime_);
	variables->ApplyValue("Slash", "horizontalWindupTime", slashHorizontalWindupTime_);
	variables->ApplyValue("Slash", "swingTime", slashVerticalSwingTime_);
	variables->ApplyValue("Slash", "verticalRecoveryTime", slashVerticalRecoveryTime_);
	variables->ApplyValue("Slash", "horizontalSwingTime", slashHorizontalSwingTime_);
	variables->ApplyValue("Slash", "shakeTime", slashVerticalShakeTime_);
	variables->ApplyValue("Slash", "horizontalShakeTime", slashHorizontalShakeTime_);
	variables->ApplyValue("Slash", "shakeAmplitude", slashVerticalShakeAmplitude_);
	variables->ApplyValue("Slash", "horizontalShakeAmplitude", slashHorizontalShakeAmplitude_);
	variables->ApplyValue("Slash", "shakeFrequency", slashVerticalShakeFrequency_);
	variables->ApplyValue("Slash", "horizontalShakeFrequency", slashHorizontalShakeFrequency_);
	variables->ApplyValue("Slash", "readyTime", slashReadyTime_);
	variables->ApplyValue("Slash", "recoveryTime", slashRecoveryTime_);
	variables->ApplyValue("Slash", "verticalMinHeight", slashVerticalMinHeight_);
	variables->ApplyValue("Slash", "chaseSpeed", slashVerticalChaseSpeed_);
	variables->ApplyValue("Slash", "horizontalChaseSpeed", slashHorizontalChaseSpeed_);
	variables->ApplyValue("Slash", "chaseTime", slashVerticalChaseTime_);
	variables->ApplyValue("Slash", "horizontalChaseTime", slashHorizontalChaseTime_);
	variables->ApplyValue("Slash", "chaseAcceleration", slashVerticalChaseAcceleration_);
	variables->ApplyValue("Slash", "horizontalChaseAcceleration", slashHorizontalChaseAcceleration_);
	variables->ApplyValue("Slash", "arrivalRange", slashArrivalRange_);
	variables->ApplyValue("Slash", "aimPauseTime", slashVerticalAimPauseTime_);
	variables->ApplyValue("Slash", "horizontalAimPauseTime", slashHorizontalAimPauseTime_);
	variables->ApplyValue("Slash", "horizontalDistance", slashHorizontalDistance_);
	variables->ApplyValue("Slash", "windupAngle", slashVerticalWindupAngle_);
	variables->ApplyValue("Slash", "horizontalWindupAngle", slashHorizontalWindupAngle_);
	variables->ApplyValue("Slash", "verticalAngle", slashVerticalAngle_);
	variables->ApplyValue("Slash", "horizontalAngle", slashHorizontalAngle_);
	variables->ApplyValue("CubeCannon", "cameraResponse", cubeCannonCameraResponse_);
	variables->ApplyValue("CubeCannon", "cameraReturnResponse", cubeCannonCameraReturnResponse_);
	cubeCannonCameraReturnResponse_ = std::max(cubeCannonCameraReturnResponse_, 0.1f);
	variables->ApplyValue("CubeCannon", "cameraLookAngle", cubeCannonCameraLookAngle_);
	variables->ApplyValue("CubeCannon", "radius", cubeCannonRadius_);
	variables->ApplyValue("CubeCannon", "height", cubeCannonHeight_);
	variables->ApplyValue("CubeCannon", "rotationSpeed", cubeCannonRotationSpeed_);
	variables->ApplyValue("CubeCannon", "rearDistance", cubeCannonRearDistance_);
	variables->ApplyValue("CubeCannon", "rearSpacing", cubeCannonRearSpacing_);
	variables->ApplyValue("CubeCannon", "formTime", cubeCannonFormTime_);
	variables->ApplyValue("CubeCannon", "riseTime", cubeCannonRiseTime_);
	variables->ApplyValue("CubeCannon", "waitTime", cubeCannonWaitTime_);
	variables->ApplyValue("CubeCannon", "fallTime", cubeCannonFallTime_);
	variables->ApplyValue("CubeCannon", "flyHeight", cubeCannonFlyHeight_);
	variables->ApplyValue("CubeCannon", "waveAmplitude", cubeCannonWaveAmplitude_);
	variables->ApplyValue("CubeCannon", "wavePeriodTime", cubeCannonWavePeriodTime_);
	variables->ApplyValue("CubeCannon", "returnTime", cubeCannonReturnTime_);
	variables->ApplyValue("CubeCannon", "gatherOffset", cubeCannonGatherOffset_);
	variables->ApplyValue("CubeCannon", "gatherSpacing", cubeCannonGatherSpacing_);
	for (size_t i = 0; i < cubeCannonShotSettings_.size(); ++i) {
		auto& settings = cubeCannonShotSettings_[i];
		const std::string prefix = "Shot" + std::to_string(i + 1) + ".";
		variables->ApplyValue("CubeCannon", prefix + "loadWaitTime", settings.loadWaitTime);
		variables->ApplyValue("CubeCannon", prefix + "loadTime", settings.loadTime);
		variables->ApplyValue("CubeCannon", prefix + "loadDistance", settings.loadDistance);
		variables->ApplyValue("CubeCannon", prefix + "chargeTime", settings.chargeTime);
		variables->ApplyValue("CubeCannon", prefix + "chargeAmplitude", settings.chargeAmplitude);
		variables->ApplyValue("CubeCannon", prefix + "chargePeriodTime", settings.chargePeriodTime);
		variables->ApplyValue("CubeCannon", prefix + "aimResponse", settings.aimResponse);
		variables->ApplyValue("CubeCannon", prefix + "chargeRadius", settings.chargeRadius);
		variables->ApplyValue("CubeCannon", prefix + "closeTime", settings.closeTime);
		variables->ApplyValue("CubeCannon", prefix + "shotSpeed", settings.shotSpeed);
		variables->ApplyValue("CubeCannon", prefix + "shotClearance", settings.shotClearance);
		variables->ApplyValue("CubeCannon", prefix + "shotExitMargin", settings.shotExitMargin);
	}

	variables->ApplyValue("State4", "cameraZoom", state4CameraZoom_);
	variables->ApplyValue("State4", "cameraHeightOffset", state4CameraHeightOffset_);
	state4CameraZoom_ = std::clamp(state4CameraZoom_, 0.1f, 4.0f);
	variables->ApplyValue("State4", "cameraResponse", state4CameraResponse_);
	variables->ApplyValue("State4", "cameraLookAngle", state4CameraLookAngle_);
	variables->ApplyValue("State4", "riseIntervalTime", state4RiseIntervalTime_);
	variables->ApplyValue("State4", "riseTime", state4RiseTime_);
	variables->ApplyValue("State4", "riseHeight", state4RiseHeight_);
	variables->ApplyValue("State4", "appearIntervalTime", state4AppearIntervalTime_);
	variables->ApplyValue("State4", "outsideMargin", state4OutsideMargin_);
	variables->ApplyValue("State4", "upperInset", state4UpperInset_);
	variables->ApplyValue("State4", "spinSpeed", state4SpinSpeed_);
	variables->ApplyValue("State4", "dropTime", state4DropTime_);
	variables->ApplyValue("State4", "shakeTime", state4ShakeTime_);
	variables->ApplyValue("State4", "shakeAmplitude", state4ShakeAmplitude_);
	variables->ApplyValue("State4", "shakeFrequency", state4ShakeFrequency_);
	variables->ApplyValue("State4", "bounceGravityAcceleration", state4BounceGravityAcceleration_);
	state4BounceGravityAcceleration_ = std::max(state4BounceGravityAcceleration_, 0.1f);
	variables->ApplyValue("State4", "bounceZVelocity", state4BounceZVelocity_);
	variables->ApplyValue("State4", "bounceUpSpeed", state4BounceUpSpeed_);
	variables->ApplyValue("State4", "returnTime", state4ReturnTime_);
	variables->ApplyValue("State4", "chargeTime", state4ChargeTime_);
	variables->ApplyValue("State4", "descendTime", state4DescendTime_);
	variables->ApplyValue("Box Return", "startAngle", returnStartAngle_);
	variables->ApplyValue("Box Return", "speed", returnSpeed_);
	variables->ApplyValue("Box Return", "turnSpeed", returnTurnSpeed_);
	variables->ApplyValue("Box Return", "arrivalRange", returnArrivalRange_);

	variables->ApplyValue("State5", "formTime", state5FormTime_);
	variables->ApplyValue("State5", "chargeTime", state5ChargeTime_);
	variables->ApplyValue("State5", "turnTime", state5TurnTime_);
	variables->ApplyValue("State5", "windupTime", state5WindupTime_);
	variables->ApplyValue("State5", "rushAcceleration", state5RushAcceleration_);
	variables->ApplyValue("State5", "brakeDistance", state5BrakeDistance_);
	variables->ApplyValue("State5", "brakeEndSpeed", state5BrakeEndSpeed_);
	state5RushAcceleration_ = std::max(state5RushAcceleration_, 0.1f);
	state5BrakeDistance_ = std::max(state5BrakeDistance_, 0.0f);
	state5BrakeEndSpeed_ = std::max(state5BrakeEndSpeed_, 0.0f);
	variables->ApplyValue("State5", "returnTime", state5ReturnTime_);
	variables->ApplyValue("State5", "rotationSpeed", state5RotationSpeed_);
	variables->ApplyValue("State5", "shakeStrength", state5ShakeStrength_);
	variables->ApplyValue("State5", "shakeFrequency", state5ShakeFrequency_);
	variables->ApplyValue("State5", "windupDistance", state5WindupDistance_);
	variables->ApplyValue("State5", "exitMargin", state5ExitMargin_);
	variables->ApplyValue("State5", "radius", state5Radius_);
	variables->ApplyValue("State5", "leftRushPosition", state5LeftRushPosition_);
	variables->ApplyValue("State5", "rightRushPosition", state5RightRushPosition_);

}

#pragma endregion
