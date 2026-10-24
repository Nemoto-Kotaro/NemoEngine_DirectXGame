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
	{ &Boss::StartState1, &Boss::UpdateState1 },
	{ &Boss::StartState2, &Boss::UpdateState2 },
	{ &Boss::StartState3, &Boss::UpdateState3 },
	{ &Boss::StartState4, &Boss::UpdateState4 },
	{ &Boss::StartState5, &Boss::UpdateState5 },
	{ &Boss::StartState6, &Boss::UpdateState6 },
};

void (Boss::* Boss::state1PhaseTable_[])(float) = {
	&Boss::SpreadState1,
	&Boss::MoveState1,
	&Boss::ReturnState1,
};


///==========================
// 処理関数
///==========================

void Boss::LerpBoxPositions(const std::array<Vector3, kBossBoxCount>& start, const std::array<Vector3, kBossBoxCount>& target, float motionTime, float motionTimer, EaseSelect easing) {
	const float progress = BossMotion::GetProgress(motionTime, motionTimer, easing);
	for (size_t i = 0; i < boxes_.size(); ++i) {
		boxes_[i].GetBaseTransform().translate = Vector3Math::Lerp(start[i], target[i], progress);
	}
}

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

	const std::array<Vector3, kBossBoxCount> positions = {
		Vector3{-0.65f, -0.65f, -0.65f}, Vector3{0.65f, -0.65f, -0.65f},
		Vector3{-0.65f, 0.65f, -0.65f}, Vector3{0.65f, 0.65f, -0.65f},
		Vector3{-0.65f, -0.65f, 0.65f}, Vector3{0.65f, -0.65f, 0.65f},
		Vector3{-0.65f, 0.65f, 0.65f}, Vector3{0.65f, 0.65f, 0.65f}
	};

	for (size_t i = 0; i < boxes_.size(); ++i) {
		boxes_[i].Initialize(positions[i]);
		boxHomeTransforms_[i] = boxes_[i].GetBaseTransform();
		boxes_[i].ApplyVisualTransform(GetTransform(), {});
	}

	(this->*stateTable_[static_cast<size_t>(state_)].start)();
}

void Boss::OnUpdate() {
	if (state_ == State::kRoot) ApplyGlobalVariables();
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
#endif

	for (auto& box : boxes_) { box.Draw(); }
}

///==========================
// Root
///==========================

void Boss::StartRoot() {}

void Boss::UpdateRoot() {}

// 登場演出
void Boss::StartIntro() {
	introTimer_ = 0.0f;
}

void Boss::UpdateIntro() {
	introTimer_ += GetDeltaTime();
	if (introTimer_ >= 1.0f) ChangeState(State::kState1);
}

///==========================
// State1
///==========================

//=======基本処理========

void Boss::ChangeState1Phase(State1Phase nextPhase, float remainingTime) {
	state1Phase_ = nextPhase;
	state1PhaseTimer_ = remainingTime;
	(this->*state1PhaseTable_[static_cast<size_t>(state1Phase_)])(state1PhaseTimer_);
}

void Boss::StartState1() {
	state1Phase_ = State1Phase::kSpread;
	state1PhaseTimer_ = 0.0f;
	state1StartTransform_ = baseTransform_;
	const float centerX = (state1LeftX_ + state1RightX_) * 0.5f;
	state1TargetX_ = baseTransform_.translate.x >= centerX ? state1LeftX_ : state1RightX_;
	for (size_t i = 0; i < boxes_.size(); ++i) {
		state1StartPositions_[i] = boxes_[i].GetBaseTransform().translate;
		const float angle = 2.0f * std::numbers::pi_v<float> *static_cast<float>(i) / static_cast<float>(boxes_.size());
		state1CirclePositions_[i] = { std::cos(angle) * state1Radius_, std::sin(angle) * state1Radius_, 0.0f };
		assert(std::abs(Vector3Math::Length(state1CirclePositions_[i]) - state1Radius_) < 0.001f);
	}
}

void Boss::UpdateState1() {
	state1PhaseTimer_ += GetDeltaTime();
	(this->*state1PhaseTable_[static_cast<size_t>(state1Phase_)])(state1PhaseTimer_);
}

//========更新処理中身========

void Boss::SpreadState1(float motionTimer) {
	const float startY = std::clamp(state1StartTransform_.translate.y, state1BottomY_, state1TopY_);
	baseTransform_.translate.y = BossMotion::Lerp(state1StartTransform_.translate.y, startY, state1SpreadTime_, motionTimer, { SINE, EASE_INOUT });
	LerpBoxPositions(state1StartPositions_, state1CirclePositions_, state1SpreadTime_, motionTimer, { SINE, EASE_OUT });
	if (motionTimer >= state1SpreadTime_) ChangeState1Phase(State1Phase::kMove, motionTimer - state1SpreadTime_);
}

void Boss::MoveState1(float motionTimer) {
	const float remainingTime = motionTimer - state1MoveTime_;
	motionTimer = (std::min)(motionTimer, state1MoveTime_);
	baseTransform_.translate.x = BossMotion::Lerp(state1StartTransform_.translate.x, state1TargetX_, state1MoveTime_, motionTimer);
	const float startY = std::clamp(state1StartTransform_.translate.y, state1BottomY_, state1TopY_);
	// 往復分の距離で折り返し、フレーム内で境界を越えた分も反映する。
	const float height = state1TopY_ - state1BottomY_;
	const float verticalDistance = std::fmod(startY - state1BottomY_ + state1VerticalSpeed_ * motionTimer, height * 2.0f);
	baseTransform_.translate.y = state1BottomY_ + (verticalDistance <= height ? verticalDistance : height * 2.0f - verticalDistance);
	assert(baseTransform_.translate.y >= state1BottomY_ && baseTransform_.translate.y <= state1TopY_);
	baseTransform_.rotation = state1StartTransform_.rotation * QuaternionMath::RotateZ(state1RotationSpeed_ * motionTimer);
	for (size_t i = 0; i < boxes_.size(); ++i) boxes_[i].GetBaseTransform().translate = state1CirclePositions_[i];
	if (remainingTime < 0.0f) return;
	state1ReturnStartRotation_ = baseTransform_.rotation;
	Transform returnBossTransform = baseTransform_;
	returnBossTransform.rotation = state1StartTransform_.rotation;
	AssignBoxReturnTargets(returnBossTransform);
	StartBoxReturn();
	ChangeState1Phase(State1Phase::kReturn, remainingTime);
}

void Boss::ReturnState1(float motionTimer) {
	baseTransform_.rotation = BossMotion::Slerp(state1ReturnStartRotation_, state1StartTransform_.rotation, state1ReturnTime_, motionTimer, { SINE, EASE_INOUT });
	const bool hasAllReturned = UpdateBoxReturn((std::min)(GetDeltaTime(), motionTimer));
	if (hasAllReturned && motionTimer >= state1ReturnTime_) ChangeState(State::kRoot);
}

///==========================
// State2
///==========================

void Boss::StartState2() {}

void Boss::UpdateState2() { ChangeState(State::kRoot); }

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

void Boss::RegisterGlobalVariables() {
	auto* variables = GetGlobalVariables();
	variables->CreateGroup("State1 Circle Rush");
	variables->AddItem("State1 Circle Rush", "radius", state1Radius_);
	variables->AddItem("State1 Circle Rush", "spreadTime", state1SpreadTime_);
	variables->AddItem("State1 Circle Rush", "moveTime", state1MoveTime_);
	variables->AddItem("State1 Circle Rush", "returnRotationTime", state1ReturnTime_);
	variables->AddItem("State1 Circle Rush", "leftX", state1LeftX_);
	variables->AddItem("State1 Circle Rush", "rightX", state1RightX_);
	variables->AddItem("State1 Circle Rush", "bottomY", state1BottomY_);
	variables->AddItem("State1 Circle Rush", "topY", state1TopY_);
	variables->AddItem("State1 Circle Rush", "verticalSpeed", state1VerticalSpeed_);
	variables->AddItem("State1 Circle Rush", "rotationSpeed", state1RotationSpeed_);
	variables->CreateGroup("Box Return");
	variables->AddItem("Box Return", "initialAngle", returnInitialAngle_);
	variables->AddItem("Box Return", "speed", returnSpeed_);
	variables->AddItem("Box Return", "turnSpeed", returnTurnSpeed_);
	variables->AddItem("Box Return", "arrivalRange", returnArrivalRange_);
}

void Boss::ApplyGlobalVariables() {
	auto* variables = GetGlobalVariables();
	variables->ApplyValue("State1 Circle Rush", "radius", state1Radius_);
	variables->ApplyValue("State1 Circle Rush", "spreadTime", state1SpreadTime_);
	variables->ApplyValue("State1 Circle Rush", "moveTime", state1MoveTime_);
	variables->ApplyValue("State1 Circle Rush", "returnRotationTime", state1ReturnTime_);
	variables->ApplyValue("State1 Circle Rush", "leftX", state1LeftX_);
	variables->ApplyValue("State1 Circle Rush", "rightX", state1RightX_);
	variables->ApplyValue("State1 Circle Rush", "bottomY", state1BottomY_);
	variables->ApplyValue("State1 Circle Rush", "topY", state1TopY_);
	variables->ApplyValue("State1 Circle Rush", "verticalSpeed", state1VerticalSpeed_);
	variables->ApplyValue("State1 Circle Rush", "rotationSpeed", state1RotationSpeed_);
	variables->ApplyValue("Box Return", "initialAngle", returnInitialAngle_);
	variables->ApplyValue("Box Return", "speed", returnSpeed_);
	variables->ApplyValue("Box Return", "turnSpeed", returnTurnSpeed_);
	variables->ApplyValue("Box Return", "arrivalRange", returnArrivalRange_);
}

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

bool Boss::UpdateBoxReturn(float deltaTime) {
	bool hasAllReturned = true;
	for (size_t i = 0; i < boxes_.size(); ++i) {
		Box& box = boxes_[i];
		const Transform& home = boxHomeTransforms_[boxReturnTargetIndices_[i]];
		Vector3 target;
		if (box.IsParented()) {
			target = home.translate;
		} else {
			target = (baseTransform_ * home).translate;
		}
		if (!BossMotion::Homing(box.GetBaseTransform().translate, boxReturnHeadings_[i], target, returnSpeed_, returnTurnSpeed_, returnArrivalRange_, deltaTime)) {
			hasAllReturned = false;
			continue;
		}

		box.GetBaseTransform() = home;
		box.SetParented(true);
	}

	return hasAllReturned;
}


///==========================
// デバッグ
///==========================

void Boss::DebugImGui() {
#ifdef USE_IMGUI
	auto* variables = GetGlobalVariables();


	if (ImGui::Begin("Boss Debug")) {
		//=============State===============
		const char* stateNames[] = { "Root", "Intro", "State1", "State2", "State3", "State4", "State5", "State6" };

		ImGui::BeginDisabled(state_ != State::kRoot);
		for (size_t i = 0; i < std::size(stateNames); ++i) {
			if (ImGui::Button(stateNames[i])) ChangeState(static_cast<State>(i));
		}
		ImGui::EndDisabled();

		ImGui::Text("Current State: %s", stateNames[static_cast<size_t>(state_)]);


		//=============行動1===============
		if (ImGui::CollapsingHeader("State1 Circle Rush")) {
			ImGui::BeginDisabled(state_ != State::kRoot);
			if (ImGui::DragFloat("Radius", &state1Radius_, 0.05f, 0.1f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("State1 Circle Rush", "radius", state1Radius_);
			if (ImGui::DragFloat("Spread Time", &state1SpreadTime_, 0.05f, 0.05f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("State1 Circle Rush", "spreadTime", state1SpreadTime_);
			if (ImGui::DragFloat("Move Time", &state1MoveTime_, 0.05f, 0.05f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("State1 Circle Rush", "moveTime", state1MoveTime_);
			if (ImGui::DragFloat("Return Rotation Time", &state1ReturnTime_, 0.05f, 0.05f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("State1 Circle Rush", "returnRotationTime", state1ReturnTime_);
			if (ImGui::DragFloat("Left X", &state1LeftX_, 0.1f, -100.0f, state1RightX_ - 0.1f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("State1 Circle Rush", "leftX", state1LeftX_);
			if (ImGui::DragFloat("Right X", &state1RightX_, 0.1f, state1LeftX_ + 0.1f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("State1 Circle Rush", "rightX", state1RightX_);
			if (ImGui::DragFloat("Bottom Y (Boss center)", &state1BottomY_, 0.1f, -100.0f, state1TopY_ - 0.1f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("State1 Circle Rush", "bottomY", state1BottomY_);
			if (ImGui::DragFloat("Top Y (Boss center)", &state1TopY_, 0.1f, state1BottomY_ + 0.1f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("State1 Circle Rush", "topY", state1TopY_);
			if (ImGui::DragFloat("Vertical Speed", &state1VerticalSpeed_, 0.1f, 0.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("State1 Circle Rush", "verticalSpeed", state1VerticalSpeed_);
			if (ImGui::DragFloat("Rotation Speed (rad/s)", &state1RotationSpeed_, 0.1f)) variables->SetValue("State1 Circle Rush", "rotationSpeed", state1RotationSpeed_);
			ImGui::EndDisabled();
		}

		if (ImGui::CollapsingHeader("Box Return")) {
			ImGui::BeginDisabled(state_ != State::kRoot);
			if (ImGui::SliderFloat("Return Initial Angle (x PI)", &returnInitialAngle_, 0.0f, 1.0f, "%.2f")) variables->SetValue("Box Return", "initialAngle", returnInitialAngle_);
			if (ImGui::DragFloat("Return Speed", &returnSpeed_, 0.1f, 0.1f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("Box Return", "speed", returnSpeed_);
			if (ImGui::DragFloat("Return Turn Speed (rad/s)", &returnTurnSpeed_, 0.1f, 0.1f, 30.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("Box Return", "turnSpeed", returnTurnSpeed_);
			if (ImGui::DragFloat("Arrival Range", &returnArrivalRange_, 0.01f, 0.01f, 1.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("Box Return", "arrivalRange", returnArrivalRange_);
			ImGui::EndDisabled();
		}
	}



	ImGui::End();
#endif
}

