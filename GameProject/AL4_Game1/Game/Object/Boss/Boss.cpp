#define NOMINMAX
#include "Boss.h"


#include <algorithm>
#include <cassert>
#include <cmath>
#include <numbers>
#include <limits>


#ifdef USE_IMGUI
#include <imgui.h>
#endif

using namespace NemoEngine;

///==========================
// 関数ポインタ
///==========================
const Boss::StateFunctions Boss::stateTable_[] = {
	{ &Boss::StartRoot, &Boss::UpdateRoot },
	{ &Boss::StartIntro, &Boss::UpdateIntro },
	{ &Boss::StartCircleRush, &Boss::UpdateCircleRush },
	{ &Boss::StartState2, &Boss::UpdateState2 },
	{ &Boss::StartState3, &Boss::UpdateState3 },
	{ &Boss::StartState4, &Boss::UpdateState4 },
	{ &Boss::StartState5, &Boss::UpdateState5 },
	{ &Boss::StartState6, &Boss::UpdateState6 },
};

void (Boss::* Boss::circleRushPhaseTable_[])(float) = {
	&Boss::SpreadCircleRush,
	&Boss::MoveCircleRush,
	&Boss::ReturnCircleRush,
};

void (Boss::* Boss::state2PhaseTable_[])(float) = {
	&Boss::FormState2,
	&Boss::ChaseVerticalState2,
	&Boss::PauseVerticalState2,
	&Boss::WindupVerticalState2,
	&Boss::SlashVerticalState2,
	&Boss::ReadyHorizontalState2,
	&Boss::ChaseHorizontalState2,
	&Boss::PauseHorizontalState2,
	&Boss::WindupHorizontalState2,
	&Boss::SlashHorizontalState2,
	&Boss::AfterSlashState2,
	&Boss::ReturnState2,
};

///==========================
// 基本処理
///==========================

void Boss::Initialize(const Vector3& position) {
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
		boxes_[i].Initialize({});
		boxHomeTransforms_[i] = boxes_[i].GetBaseTransform();
		boxReturnTargetIndices_[i] = i;
		circleRushLayout_.GetTransforms()[i] = boxHomeTransforms_[i];
	}
	GenerateCircleRushLayout();
	circleRushLayout_.Initialize("Circle Rush Layout", boxes_[0].GetModel());
	state2Layout_.GetTransforms() = circleRushLayout_.GetTransforms();
	state2Layout_.Initialize("State2", boxes_[0].GetModel());

	(this->*stateTable_[static_cast<size_t>(state_)].start)();
	GetTransform() = baseTransform_;
	for (auto& box : boxes_) box.ApplyVisualTransform(GetTransform(), {});
}

void Boss::OnUpdate() {
	if (state_ == State::kRoot) {
		ApplyGlobalVariables();
		circleRushLayout_.ApplyGlobalVariables();
		state2Layout_.ApplyGlobalVariables();
	}
	const size_t stateIndex = static_cast<size_t>(state_);
	if (stateIndex < std::size(stateTable_)) (this->*stateTable_[stateIndex].update)();

	GetTransform() = baseTransform_;
	for (auto& box : boxes_) {
		box.ApplyVisualTransform(GetTransform(), {});
		box.Update();
	}

	DebugImGui();
}

void Boss::OnDraw() {
#ifdef NEMO_DEV_TOOLS
	Transform centerTransform = GetTransform();
	centerTransform.scale = { 0.15f, 0.15f, 0.15f };
	DrawModel(GetModel(), centerTransform);
	Transform returnMarker;
	returnMarker.scale = {0.2f, 0.2f, 0.2f};
	for (const auto& position : returnPositions_) {
		returnMarker.translate = position;
		DrawModel(GetModel(), returnMarker);
	}
#endif

	for (auto& box : boxes_) { box.Draw(); }
	circleRushLayout_.DrawDebug(baseTransform_);
	state2Layout_.DrawDebug(baseTransform_);
}

///==========================
// Root
///==========================

void Boss::StartRoot() { UpdateRoot(); }

void Boss::UpdateRoot() {
	baseTransform_.translate = returnPositions_[static_cast<size_t>(returnPosition_)];
	UpdateHomeTransforms();
	for (size_t i = 0; i < boxes_.size(); ++i) boxes_[i].GetBaseTransform() = boxHomeTransforms_[boxReturnTargetIndices_[i]];
}

///==========================
// Intro
///==========================

void Boss::StartIntro() {
	introTimer_ = 0.0f;
}

void Boss::UpdateIntro() {
	introTimer_ += GetDeltaTime();
	if (introTimer_ >= 1.0f) ChangeState(State::kCircleRush);
}

///==========================
// CircleRush
///==========================

//=======基本処理========

void Boss::GenerateCircleRushLayout() {
	for (size_t i = 0; i < boxes_.size(); ++i) {
		const float angle = 2.0f * std::numbers::pi_v<float> * static_cast<float>(i) / static_cast<float>(boxes_.size());
		circleRushLayout_.GetTransforms()[i].translate = {std::cos(angle) * circleRushRadius_, std::sin(angle) * circleRushRadius_, 0.0f};
	}
}

void Boss::ChangeCircleRushPhase(CircleRushPhase nextPhase, float remainingTime) {
	circleRushPhase_ = nextPhase;
	circleRushPhaseTimer_ = remainingTime;
	(this->*circleRushPhaseTable_[static_cast<size_t>(circleRushPhase_)])(circleRushPhaseTimer_);
}

void Boss::StartCircleRush() {
	const float travelWidth = returnPositions_[static_cast<size_t>(ReturnPosition::kRight)].x - returnPositions_[static_cast<size_t>(ReturnPosition::kLeft)].x;
	if (circleRushMoveTime_ <= 0.0f || travelWidth <= 0.0f) {
		Logger::Log("Boss::StartCircleRush: invalid travel time or return positions\n");
		ChangeState(State::kRoot);
		return;
	}

	circleRushPhase_ = CircleRushPhase::kSpread;
	circleRushPhaseTimer_ = 0.0f;
	circleRushStartTransform_ = baseTransform_;
	const float centerX = returnPositions_[static_cast<size_t>(ReturnPosition::kCenter)].x;
	circleRushVelocity_ = { travelWidth / circleRushMoveTime_, circleRushVerticalSpeed_, 0.0f };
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
	circleRushLayout_.Update(boxes_, circleRushSpreadTime_, motionTimer, {SINE, EASE_OUT});
	if (motionTimer >= circleRushSpreadTime_) ChangeCircleRushPhase(CircleRushPhase::kMove, motionTimer - circleRushSpreadTime_);
}

void Boss::MoveCircleRush(float motionTimer) {
	baseTransform_.translate += circleRushVelocity_ * (std::min)(GetDeltaTime(), motionTimer);
	baseTransform_.rotation = circleRushStartTransform_.rotation * QuaternionMath::RotateZ(circleRushRotationSpeed_ * std::numbers::pi_v<float> * motionTimer);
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
	} else if (position.y + radius >= battleArea_.max.y && circleRushVelocity_.y > 0.0f) {
		position.y = battleArea_.max.y - radius;
		circleRushVelocity_.y = -circleRushVelocity_.y;
	}

	if (position.x + radius >= battleArea_.min.x - circleRushBlink_ && position.x - radius <= battleArea_.max.x + circleRushBlink_) return;
	returnPosition_ = ReturnPosition::kRight;
	if (circleRushVelocity_.x < 0.0f) { returnPosition_ = ReturnPosition::kLeft; }
	BeginBoxReturn(returnPosition_, circleRushStartTransform_);
	circleRushReturnStartRotation_ = baseTransform_.rotation;
	ChangeCircleRushPhase(CircleRushPhase::kReturn, 0.0f);
}

void Boss::ReturnCircleRush(float motionTimer) {
	const bool hasAllReturned = UpdateBoxReturn((std::min)(GetDeltaTime(), motionTimer), circleRushReturnTime_, motionTimer);
	if (hasAllReturned && motionTimer >= circleRushReturnTime_) ChangeState(State::kRoot);
}

///==========================
// State2
///==========================

// 処理関数
void Boss::ClampState2VerticalHeight() {
	baseTransform_.translate.y = (std::max)(baseTransform_.translate.y, state2VerticalMinHeight_);
}

void Boss::WaitState2(float motionTime, float motionTimer, State2Phase nextPhase) {
	if (motionTimer >= motionTime) ChangeState2Phase(nextPhase, motionTimer - motionTime);
}

void Boss::WindupState2(float motionTimer, State2Phase nextPhase) {
	RotateState2(0.0f, state2WindupAngle_, state2WindupTime_, motionTimer, {SINE, EASE_OUT});
	WaitState2(state2WindupTime_, motionTimer, nextPhase);
}

void Boss::SlashState2(float targetAngle, float motionTimer) {
	RotateState2(state2WindupAngle_, targetAngle, state2SlashTime_, motionTimer, {QUAD, EASE_IN});
}

void Boss::RotateState2(float startAngle, float targetAngle, float motionTime, float motionTimer, EaseSelect easing) {
	const float angle = BossMotion::Lerp(startAngle, targetAngle, motionTime, motionTimer, easing);
	baseTransform_.rotation = state2SwingBaseRotation_ * QuaternionMath::RotateZ(angle * std::numbers::pi_v<float>);
}

void Boss::UpdateState2Facing() {
	state2FacingRotation_ = state2StartTransform_.rotation;
	if (playerTransform_ && playerTransform_->translate.x < baseTransform_.translate.x) state2FacingRotation_ *= QuaternionMath::RotateY(std::numbers::pi_v<float>);
}

Vector3 Boss::GetState2SwordTip() const {
	Vector3 tip;
	float longest = 0.0f;
	for (const auto& box : state2Layout_.GetTransforms()) {
		const Vector3 center = box.translate * baseTransform_.scale;
		const float radius = Box::GetScaledRadius(box.scale * baseTransform_.scale);
		const Vector3 end = center + Vector3Math::NormalizeWithFallback(center, {1.0f, 0.0f, 0.0f}) * radius;
		const float length = Vector3Math::LengthSq(end);
		if (length > longest) {
			tip = end;
			longest = length;
		}
	}
	return tip;
}

bool Boss::ChaseState2(const Vector3& target) {
	Vector3& position = baseTransform_.translate;
	const float distance = Vector3Math::Distance(position, target);
	if (distance <= state2ArrivalRange_) {
		position = target;
		return true;
	}
	const float progress = (std::min)(state2ChaseSpeed_ * GetDeltaTime() / distance, 1.0f);
	position = Vector3Math::Lerp(position, target, progress);
	if (Vector3Math::Distance(position, target) > state2ArrivalRange_) return false;
	position = target;
	return true;
}

void Boss::ChangeState2Phase(State2Phase nextPhase, float remainingTime) {
	state2Phase_ = nextPhase;
	state2PhaseTimer_ = remainingTime;
	(this->*state2PhaseTable_[static_cast<size_t>(state2Phase_)])(state2PhaseTimer_);
}

// 初期化・更新
void Boss::StartState2() {
	state2Phase_ = State2Phase::kForm;
	state2PhaseTimer_ = 0.0f;
	state2StartTransform_ = baseTransform_;
	UpdateState2Facing();
	state2SwingBaseRotation_ = state2FacingRotation_;
	state2Layout_.Start(boxes_);
}

void Boss::UpdateState2() {
	state2PhaseTimer_ += GetDeltaTime();
	(this->*state2PhaseTable_[static_cast<size_t>(state2Phase_)])(state2PhaseTimer_);
}

// 各Phase
void Boss::FormState2(float motionTimer) {
	state2Layout_.Update(boxes_, state2FormTime_, motionTimer, {SINE, EASE_OUT});
	baseTransform_.rotation = BossMotion::Slerp(state2StartTransform_.rotation, state2FacingRotation_, state2FormTime_, motionTimer, {SINE, EASE_INOUT});
	if (motionTimer < state2FormTime_) return;
	ChangeState2Phase(State2Phase::kChaseVertical, motionTimer - state2FormTime_);
}

void Boss::ChaseVerticalState2(float) {
	ClampState2VerticalHeight();
	UpdateState2Facing();
	state2SwingBaseRotation_ = state2FacingRotation_;
	baseTransform_.rotation = state2SwingBaseRotation_;
	if (playerTransform_) {
		const Quaternion slashRotation = state2FacingRotation_ * QuaternionMath::RotateZ(state2VerticalAngle_ * std::numbers::pi_v<float>);
		Vector3 target = playerTransform_->translate - QuaternionMath::RotateVector(slashRotation, GetState2SwordTip());
		target.y = (std::max)(target.y, state2VerticalMinHeight_);
		target.z = baseTransform_.translate.z;
		if (!ChaseState2(target)) return;
	}
	ChangeState2Phase(State2Phase::kPauseVertical, 0.0f);
}

void Boss::PauseVerticalState2(float motionTimer) {
	ClampState2VerticalHeight();
	WaitState2(state2AimPauseTime_, motionTimer, State2Phase::kWindupVertical);
}

void Boss::WindupVerticalState2(float motionTimer) {
	ClampState2VerticalHeight();
	WindupState2(motionTimer, State2Phase::kSlashVertical);
}

void Boss::SlashVerticalState2(float motionTimer) {
	ClampState2VerticalHeight();
	SlashState2(state2VerticalAngle_, motionTimer);
	if (motionTimer < state2SlashTime_) return;
	state2ReadyStartRotation_ = baseTransform_.rotation;
	state2SwingBaseRotation_ = state2FacingRotation_ * QuaternionMath::RotateX(std::numbers::pi_v<float> * 0.5f);
	ChangeState2Phase(State2Phase::kReadyHorizontal, motionTimer - state2SlashTime_);
}

void Boss::ReadyHorizontalState2(float motionTimer) {
	baseTransform_.rotation = BossMotion::Slerp(state2ReadyStartRotation_, state2SwingBaseRotation_, state2ReadyTime_, motionTimer, {SINE, EASE_INOUT});
	WaitState2(state2ReadyTime_, motionTimer, State2Phase::kChaseHorizontal);
}

void Boss::ChaseHorizontalState2(float) {
	UpdateState2Facing();
	state2SwingBaseRotation_ = state2FacingRotation_ * QuaternionMath::RotateX(std::numbers::pi_v<float> * 0.5f);
	baseTransform_.rotation = state2SwingBaseRotation_;
	if (playerTransform_) {
		Vector3 target = playerTransform_->translate;
		if (target.x < baseTransform_.translate.x) {
			target.x += state2HorizontalDistance_;
		} else {
			target.x -= state2HorizontalDistance_;
		}
		target.z = baseTransform_.translate.z;
		if (!ChaseState2(target)) return;
	}
	ChangeState2Phase(State2Phase::kPauseHorizontal, 0.0f);
}

void Boss::PauseHorizontalState2(float motionTimer) {
	WaitState2(state2AimPauseTime_, motionTimer, State2Phase::kWindupHorizontal);
}

void Boss::WindupHorizontalState2(float motionTimer) {
	WindupState2(motionTimer, State2Phase::kSlashHorizontal);
}

void Boss::SlashHorizontalState2(float motionTimer) {
	SlashState2(state2HorizontalAngle_, motionTimer);
	if (motionTimer < state2SlashTime_) return;
	ChangeState2Phase(State2Phase::kAfterSlash, motionTimer - state2SlashTime_);
}

void Boss::AfterSlashState2(float motionTimer) {
	if (motionTimer < state2AfterSlashTime_) return;
	ReturnPosition destination = GetNearestReturnPosition();
	if (playerTransform_) destination = GetBehindReturnPosition(playerTransform_->translate);
	BeginBoxReturn(destination, state2StartTransform_);
	ChangeState2Phase(State2Phase::kReturn, motionTimer - state2AfterSlashTime_);
}

void Boss::ReturnState2(float motionTimer) {
	const bool hasAllReturned = UpdateBoxReturn((std::min)(GetDeltaTime(), motionTimer), state2ReturnTime_, motionTimer);
	if (hasAllReturned) ChangeState(State::kRoot);
}

///==========================
// State3
///==========================

void Boss::StartState3() {}

void Boss::UpdateState3() { ChangeState(State::kRoot); }

///==========================
// State4
///==========================

void Boss::StartState4() {}

void Boss::UpdateState4() { ChangeState(State::kRoot); }

///==========================
// State5
///==========================

void Boss::StartState5() {}

void Boss::UpdateState5() { ChangeState(State::kRoot); }

///==========================
// State6
///==========================

void Boss::StartState6() {}

void Boss::UpdateState6() { ChangeState(State::kRoot); }

///==========================
// 共通処理
///==========================

//=========Stateの遷移==========

void Boss::ChangeState(State nextState) {
	const size_t stateIndex = static_cast<size_t>(nextState);
	if (stateIndex >= std::size(stateTable_)) {
		Logger::Log("Boss::ChangeState: not find State\n");
		return;
	}

	if (state_ == nextState) return;
	state_ = nextState;
	(this->*stateTable_[stateIndex].start)();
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
		if (Vector3Math::Dot(toPlayer, toReturn) >= 0.0f) continue;
		const float distance = Vector3Math::DistanceSq(baseTransform_.translate, returnPositions_[i]);
		if (distance < nearestDistance) {
			result = static_cast<ReturnPosition>(i);
			nearestDistance = distance;
		}
	}
	return result;
}

void Boss::BeginBoxReturn(ReturnPosition position, Transform target) {
	// Boxはワールド座標に残し、Boss基点だけを帰還先へ移す。
	for (auto& box : boxes_) box.DetachFromParent(baseTransform_);
	returnPosition_ = position;
	target.translate = returnPositions_[static_cast<size_t>(position)];
	baseTransform_ = target;
	AssignBoxReturnTargets(baseTransform_);
	StartBoxReturn();
}

void Boss::UpdateHomeTransforms() {
	for (size_t i = 0; i < boxHomeTransforms_.size(); ++i) {
		Vector3 position = normalBoxHalfSize_;
		if ((i & 1) == 0) position.x = -position.x;
		if ((i & 2) == 0) position.y = -position.y;
		if ((i & 4) == 0) position.z = -position.z;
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
		if (bossDistances[a] == bossDistances[b]) return a < b;
		return bossDistances[a] > bossDistances[b];
	});

	std::array<bool, kBossBoxCount> isUsed{};

	for (size_t i = 0; i < order.size(); ++i) {
		size_t boxIndex = order[i];
		size_t targetIndex = 0;
		float nearestDistance = std::numeric_limits<float>::max();
		for (size_t j = 0; j < targetPositions.size(); ++j) {
			if (isUsed[j]){ continue;}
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
	const float angle = returnInitialAngle_ * std::numbers::pi_v<float>;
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

//帰還位置の選択

///==========================
// デバッグ
///==========================

void Boss::DebugImGui() {
#ifdef USE_IMGUI
	auto* variables = GetGlobalVariables();


	if (ImGui::Begin("Boss Debug")) {
		//=============State===============
		const char* stateNames[] = { "Root", "Intro", "CircleRush", "State2", "State3", "State4", "State5", "State6" };

		ImGui::BeginDisabled(state_ != State::kRoot);
		for (size_t i = 0; i < std::size(stateNames); ++i) {
			if (ImGui::Button(stateNames[i])) ChangeState(static_cast<State>(i));
		}
		ImGui::EndDisabled();

		ImGui::Text("Current State: %s", stateNames[static_cast<size_t>(state_)]);

		if (ImGui::CollapsingHeader("Normal")) {
			ImGui::BeginDisabled(state_ != State::kRoot);
			if (ImGui::DragFloat3("Return Left", &returnPositions_[0].x, 0.1f)) variables->SetValue("Boss Normal", "returnLeft", returnPositions_[0]);
			if (ImGui::DragFloat3("Return Center", &returnPositions_[1].x, 0.1f)) variables->SetValue("Boss Normal", "returnCenter", returnPositions_[1]);
			if (ImGui::DragFloat3("Return Right", &returnPositions_[2].x, 0.1f)) variables->SetValue("Boss Normal", "returnRight", returnPositions_[2]);
			if (ImGui::DragFloat3("Box Half Size", &normalBoxHalfSize_.x, 0.05f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("Boss Normal", "boxHalfSize", normalBoxHalfSize_);
			ImGui::EndDisabled();
		}


		//=============行動1===============
		if (ImGui::CollapsingHeader("Circle Rush")) {
			ImGui::BeginDisabled(state_ != State::kRoot);
			if (ImGui::DragFloat("Radius", &circleRushRadius_, 0.05f, 0.1f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("Circle Rush", "radius", circleRushRadius_);
			if (ImGui::DragFloat("Blink (exit margin)", &circleRushBlink_, 0.1f, 0.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("Circle Rush", "blink", circleRushBlink_);
			if (ImGui::DragFloat("Spread Time", &circleRushSpreadTime_, 0.05f, 0.05f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("Circle Rush", "spreadTime", circleRushSpreadTime_);
			if (ImGui::DragFloat("Base Travel Time (speed)", &circleRushMoveTime_, 0.05f, 0.05f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("Circle Rush", "moveTime", circleRushMoveTime_);
			if (ImGui::DragFloat("Return Rotation Time", &circleRushReturnTime_, 0.05f, 0.05f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("Circle Rush", "returnRotationTime", circleRushReturnTime_);
			if (ImGui::DragFloat("Vertical Speed", &circleRushVerticalSpeed_, 0.1f, 0.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("Circle Rush", "verticalSpeed", circleRushVerticalSpeed_);
			if (ImGui::DragFloat("Rotation Speed (x PI/s)", &circleRushRotationSpeed_, 0.01f)) variables->SetValue("Circle Rush", "rotationSpeed", circleRushRotationSpeed_);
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

		if (ImGui::CollapsingHeader("State2")) {
			ImGui::BeginDisabled(state_ != State::kRoot);
			if (ImGui::DragFloat("Form Time", &state2FormTime_, 0.05f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("State2", "formTime", state2FormTime_);
			if (ImGui::DragFloat("Return Time", &state2ReturnTime_, 0.05f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("State2", "returnTime", state2ReturnTime_);
			if (ImGui::DragFloat("Windup Time", &state2WindupTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("State2", "windupTime", state2WindupTime_);
			if (ImGui::DragFloat("Slash Time", &state2SlashTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("State2", "slashTime", state2SlashTime_);
			if (ImGui::DragFloat("Horizontal Ready Time", &state2ReadyTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("State2", "readyTime", state2ReadyTime_);
			if (ImGui::DragFloat("After Slash Time", &state2AfterSlashTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("State2", "afterSlashTime", state2AfterSlashTime_);
			if (ImGui::DragFloat("Vertical Min Height (Boss Y)", &state2VerticalMinHeight_, 0.1f)) variables->SetValue("State2", "verticalMinHeight", state2VerticalMinHeight_);
			if (ImGui::DragFloat("Chase Speed", &state2ChaseSpeed_, 0.1f, 0.1f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("State2", "chaseSpeed", state2ChaseSpeed_);
			if (ImGui::DragFloat("Chase Arrival Range", &state2ArrivalRange_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("State2", "arrivalRange", state2ArrivalRange_);
			if (ImGui::DragFloat("Aim Pause Time", &state2AimPauseTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("State2", "aimPauseTime", state2AimPauseTime_);
			if (ImGui::DragFloat("Horizontal Chase Distance", &state2HorizontalDistance_, 0.1f, 0.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("State2", "horizontalDistance", state2HorizontalDistance_);
			if (ImGui::DragFloat("Windup Angle (x PI)", &state2WindupAngle_, 0.01f)) variables->SetValue("State2", "windupAngle", state2WindupAngle_);
			if (ImGui::DragFloat("Vertical Slash Angle (x PI)", &state2VerticalAngle_, 0.01f)) variables->SetValue("State2", "verticalAngle", state2VerticalAngle_);
			if (ImGui::DragFloat("Horizontal Slash Angle (x PI)", &state2HorizontalAngle_, 0.01f)) variables->SetValue("State2", "horizontalAngle", state2HorizontalAngle_);
			state2Layout_.DebugImGui();
			ImGui::EndDisabled();
		}

		if (ImGui::CollapsingHeader("Box Return")) {
			ImGui::BeginDisabled(state_ != State::kRoot);
			if (ImGui::SliderFloat("Return Initial Angle (x PI)", &returnInitialAngle_, 0.0f, 1.0f, "%.2f")) variables->SetValue("Box Return", "initialAngle", returnInitialAngle_);
			if (ImGui::DragFloat("Return Speed", &returnSpeed_, 0.1f, 0.1f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("Box Return", "speed", returnSpeed_);
			if (ImGui::DragFloat("Return Turn Speed (x PI/s)", &returnTurnSpeed_, 0.01f, 0.01f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("Box Return", "turnSpeed", returnTurnSpeed_);
			if (ImGui::DragFloat("Arrival Range", &returnArrivalRange_, 0.01f, 0.01f, 1.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("Box Return", "arrivalRange", returnArrivalRange_);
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
	variables->CreateGroup("Boss Normal");
	variables->AddItem("Boss Normal", "returnLeft", returnPositions_[0]);
	variables->AddItem("Boss Normal", "returnCenter", returnPositions_[1]);
	variables->AddItem("Boss Normal", "returnRight", returnPositions_[2]);
	variables->AddItem("Boss Normal", "boxHalfSize", normalBoxHalfSize_);
	variables->CreateGroup("Circle Rush");
	variables->AddItem("Circle Rush", "radius", circleRushRadius_);
	variables->AddItem("Circle Rush", "blink", circleRushBlink_);
	variables->AddItem("Circle Rush", "spreadTime", circleRushSpreadTime_);
	variables->AddItem("Circle Rush", "moveTime", circleRushMoveTime_);
	variables->AddItem("Circle Rush", "returnRotationTime", circleRushReturnTime_);
	variables->AddItem("Circle Rush", "verticalSpeed", circleRushVerticalSpeed_);
	variables->AddItem("Circle Rush", "rotationSpeed", circleRushRotationSpeed_);
	variables->CreateGroup("State2");
	variables->AddItem("State2", "formTime", state2FormTime_);
	variables->AddItem("State2", "returnTime", state2ReturnTime_);
	variables->AddItem("State2", "windupTime", state2WindupTime_);
	variables->AddItem("State2", "slashTime", state2SlashTime_);
	variables->AddItem("State2", "readyTime", state2ReadyTime_);
	variables->AddItem("State2", "afterSlashTime", state2AfterSlashTime_);
	variables->AddItem("State2", "verticalMinHeight", state2VerticalMinHeight_);
	variables->AddItem("State2", "chaseSpeed", state2ChaseSpeed_);
	variables->AddItem("State2", "arrivalRange", state2ArrivalRange_);
	variables->AddItem("State2", "aimPauseTime", state2AimPauseTime_);
	variables->AddItem("State2", "horizontalDistance", state2HorizontalDistance_);
	variables->AddItem("State2", "windupAngle", state2WindupAngle_);
	variables->AddItem("State2", "verticalAngle", state2VerticalAngle_);
	variables->AddItem("State2", "horizontalAngle", state2HorizontalAngle_);
	variables->CreateGroup("Box Return");
	variables->AddItem("Box Return", "initialAngle", returnInitialAngle_);
	variables->AddItem("Box Return", "speed", returnSpeed_);
	variables->AddItem("Box Return", "turnSpeed", returnTurnSpeed_);
	variables->AddItem("Box Return", "arrivalRange", returnArrivalRange_);
}

void Boss::ApplyGlobalVariables() {
	auto* variables = GetGlobalVariables();
	variables->ApplyValue("Boss Normal", "returnLeft", returnPositions_[0]);
	variables->ApplyValue("Boss Normal", "returnCenter", returnPositions_[1]);
	variables->ApplyValue("Boss Normal", "returnRight", returnPositions_[2]);
	variables->ApplyValue("Boss Normal", "boxHalfSize", normalBoxHalfSize_);
	variables->ApplyValue("Circle Rush", "radius", circleRushRadius_);
	variables->ApplyValue("Circle Rush", "blink", circleRushBlink_);
	variables->ApplyValue("Circle Rush", "spreadTime", circleRushSpreadTime_);
	variables->ApplyValue("Circle Rush", "moveTime", circleRushMoveTime_);
	variables->ApplyValue("Circle Rush", "returnRotationTime", circleRushReturnTime_);
	variables->ApplyValue("Circle Rush", "verticalSpeed", circleRushVerticalSpeed_);
	variables->ApplyValue("Circle Rush", "rotationSpeed", circleRushRotationSpeed_);
	variables->ApplyValue("State2", "formTime", state2FormTime_);
	variables->ApplyValue("State2", "returnTime", state2ReturnTime_);
	variables->ApplyValue("State2", "windupTime", state2WindupTime_);
	variables->ApplyValue("State2", "slashTime", state2SlashTime_);
	variables->ApplyValue("State2", "readyTime", state2ReadyTime_);
	variables->ApplyValue("State2", "afterSlashTime", state2AfterSlashTime_);
	variables->ApplyValue("State2", "verticalMinHeight", state2VerticalMinHeight_);
	variables->ApplyValue("State2", "chaseSpeed", state2ChaseSpeed_);
	variables->ApplyValue("State2", "arrivalRange", state2ArrivalRange_);
	variables->ApplyValue("State2", "aimPauseTime", state2AimPauseTime_);
	variables->ApplyValue("State2", "horizontalDistance", state2HorizontalDistance_);
	variables->ApplyValue("State2", "windupAngle", state2WindupAngle_);
	variables->ApplyValue("State2", "verticalAngle", state2VerticalAngle_);
	variables->ApplyValue("State2", "horizontalAngle", state2HorizontalAngle_);
	variables->ApplyValue("Box Return", "initialAngle", returnInitialAngle_);
	variables->ApplyValue("Box Return", "speed", returnSpeed_);
	variables->ApplyValue("Box Return", "turnSpeed", returnTurnSpeed_);
	variables->ApplyValue("Box Return", "arrivalRange", returnArrivalRange_);
}
