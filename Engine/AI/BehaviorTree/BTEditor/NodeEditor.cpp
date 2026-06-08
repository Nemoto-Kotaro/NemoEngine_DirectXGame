#ifdef USE_IMGUI
#include "NodeEditor.h"
#include "imnodes.h"
#include "imgui_stdlib.h"
#include "BTEditor.h"



//============コンストラクタ============

EditorNode::EditorNode(IdGenerator* gen) {
	nodeId = gen->Generate();
	inputPinId = gen->Generate();
}

RootEditorNode::RootEditorNode(IdGenerator* gen) : EditorNode(gen) {
	outputPinId = gen->Generate();
}

SequenceEditorNode::SequenceEditorNode(IdGenerator* gen) : EditorNode(gen), idGenerator_(gen) {
	outputPinIds.emplace_back(gen->Generate());
}

SelectorEditorNode::SelectorEditorNode(IdGenerator* gen) : EditorNode(gen), idGenerator_(gen) {
	outputPinIds.emplace_back(gen->Generate());
}

RandomSelectorEditorNode::RandomSelectorEditorNode(IdGenerator* gen) : EditorNode(gen), idGenerator_(gen) {
	RandomSelectorOutputPin pin;
	pin.pinId = gen->Generate();
	outputPins.emplace_back(pin);
}

InverterEditorNode::InverterEditorNode(IdGenerator* gen) : EditorNode(gen) {
	outputPinId = gen->Generate();
}

RepeatEditorNode::RepeatEditorNode(IdGenerator* gen) : EditorNode(gen) {
	outputPinId = gen->Generate();
}

CooldownEditorNode::CooldownEditorNode(IdGenerator* gen) : EditorNode(gen) {
	outputPinId = gen->Generate();
}

BlackboardConditionEditorNode::BlackboardConditionEditorNode(IdGenerator* gen) : EditorNode(gen) {
	outputPinId = gen->Generate();
}

ActionEditorNode::ActionEditorNode(IdGenerator* gen) : EditorNode(gen) {}

SubTreeEditorNode::SubTreeEditorNode(IdGenerator* gen) : EditorNode(gen) {}

//============ヘルパー関数============

void NodeTitleBar(const char* title) {
	ImNodes::BeginNodeTitleBar();
	ImGui::TextUnformatted(title);
	ImNodes::EndNodeTitleBar();
}

void outputPin(int pinID) {
	ImNodes::BeginOutputAttribute(pinID);
	ImGui::Text("out");
	ImNodes::EndOutputAttribute();
}

void inputPin(int pinID) {
	ImNodes::BeginInputAttribute(pinID);
	ImGui::Text("in");
	ImNodes::EndInputAttribute();
}

//============ルートノード============

void RootEditorNode::Update() {
	ImNodes::BeginNode(nodeId);
	NodeTitleBar("Root");

	outputPin(outputPinId);

	ImNodes::EndNode();
}

//=============コンポジットノード================

//シーケンス
void SequenceEditorNode::Update() {
	ImNodes::BeginNode(nodeId);
	NodeTitleBar("Sequence");

	// Input
	inputPin(inputPinId);

	// Output（複数）
	for (int pinId : outputPinIds) {
		outputPin(pinId);
	}

	// 追加ボタン
	if (ImGui::Button("+")) {
		outputPinIds.emplace_back(idGenerator_->Generate());
	}
	ImGui::SameLine();
	if (ImGui::Button("-") && outputPinIds.size() > 1) {
		// 最後のピンを削除（最低1つは残す）
		outputPinIds.pop_back();
	}


	ImNodes::EndNode();
}


//セレクター
void SelectorEditorNode::Update() {
	ImNodes::BeginNode(nodeId);
	NodeTitleBar("Selector");

	// Input
	inputPin(inputPinId);

	// Output（複数）
	for (int pinId : outputPinIds) {
		outputPin(pinId);
	}

	// 追加ボタン
	if (ImGui::Button("+")) {
		outputPinIds.emplace_back(idGenerator_->Generate());
	}

	ImGui::SameLine();
	if (ImGui::Button("-") && outputPinIds.size() > 1) {
		// 最後のピンを削除（最低1つは残す）
		outputPinIds.pop_back();
	}


	ImNodes::EndNode();
}


void RandomSelectorEditorNode::Update() {
	ImNodes::BeginNode(nodeId);
	NodeTitleBar("RandomSelector");

	inputPin(inputPinId);

	for (RandomSelectorOutputPin& pin : outputPins) {
		ImNodes::BeginOutputAttribute(pin.pinId);
		ImGui::Text("out");
		ImGui::SameLine();
		ImGui::SetNextItemWidth(50.0f);
		ImGui::InputFloat("##weight", &pin.weight);
		ImGui::SameLine();
		ImGui::SetNextItemWidth(100.0f);
		ImGui::InputText("##key", &pin.blackboardKey);
		ImNodes::EndOutputAttribute();
	}

	if (ImGui::Button("+")) {
		RandomSelectorOutputPin pin;
		pin.pinId = idGenerator_->Generate();
		outputPins.emplace_back(pin);
	}
	ImGui::SameLine();
	if (ImGui::Button("-") && outputPins.size() > 1) {
		outputPins.pop_back();
	}

	ImNodes::EndNode();
}

void InverterEditorNode::Update() {
	ImNodes::BeginNode(nodeId);
	NodeTitleBar("Inverter");

	inputPin(inputPinId);
	outputPin(outputPinId);

	ImNodes::EndNode();
}

void RepeatEditorNode::Update() {
	ImNodes::BeginNode(nodeId);
	NodeTitleBar("Repeat");

	inputPin(inputPinId);
	outputPin(outputPinId);

	ImGui::SetNextItemWidth(80.0f);
	ImGui::InputInt("Count", &repeatCount);

	ImNodes::EndNode();
}

void CooldownEditorNode::Update() {
	ImNodes::BeginNode(nodeId);
	NodeTitleBar("Cooldown");

	inputPin(inputPinId);
	outputPin(outputPinId);

	ImGui::SetNextItemWidth(80.0f);
	ImGui::InputFloat("Time", &cooldownTime);

	ImNodes::EndNode();
}

void BlackboardConditionEditorNode::Update() {
	ImNodes::BeginNode(nodeId);
	NodeTitleBar("BlackboardCondition");

	inputPin(inputPinId);
	outputPin(outputPinId);

	ImGui::SetNextItemWidth(120.0f);
	ImGui::InputText("Key", &key);

	ImNodes::EndNode();
}

void ActionEditorNode::Update() {
	ImNodes::BeginNode(nodeId);
	NodeTitleBar("Action");

	inputPin(inputPinId);

	ImGui::SetNextItemWidth(150.0f);
	ImGui::InputText("Action", &actionId);

	ImNodes::EndNode();
}

void SubTreeEditorNode::Update() {
	ImNodes::BeginNode(nodeId);
	NodeTitleBar("SubTree");

	inputPin(inputPinId);

	ImGui::SetNextItemWidth(150.0f);
	ImGui::InputText("File", &filePath);

	ImNodes::EndNode();
}

#endif // USE_IMGUI
