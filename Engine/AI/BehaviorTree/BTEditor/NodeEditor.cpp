#ifdef USE_IMGUI
#include "NodeEditor.h"
#include "imnodes.h"
#include "imgui_stdlib.h"
#include "BTEditor.h"



//============コンストラクタ============

EditorNode::EditorNode(IdGenerators gens) {
	nodeId = gens.nodeGen->Generate();
	inputPinId = gens.pinGen->Generate();

}

RootEditorNode::RootEditorNode(IdGenerators gens) : EditorNode(gens) {
	outputPinId = gens.pinGen->Generate();
}


CompositeEditorNode::CompositeEditorNode(IdGenerators gens) : EditorNode(gens), idGenerator_(gens.pinGen) {
	CompositeOutputPin pin;
	pin.pinId = gens.pinGen->Generate();
	outputPins.emplace_back(pin);
}



DecoratorEditorNode::DecoratorEditorNode(IdGenerators gens) : EditorNode(gens) {
	outputPinId = gens.pinGen->Generate();
}


LeafEditorNode::LeafEditorNode(IdGenerators gens) : EditorNode(gens){}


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

//============基底とルートノード============

void RootEditorNode::Update() {
	ImNodes::BeginNode(nodeId);
	NodeTitleBar("Root");

	outputPin(outputPinId);

	ImNodes::EndNode();
}


bool RootEditorNode::HasPin(int pinId) {
	if (outputPinId == pinId) { return true; };
	return false;
}

//=============コンポジットノード================


bool CompositeEditorNode::HasPin(int pinId) {
	if (inputPinId == pinId) { return true; };
	for (CompositeOutputPin& pin : outputPins) {
		if (pin.pinId == pinId) { return true; };
	}

	return false;
}

//シーケンス
void SequenceEditorNode::Update() {
	ImNodes::BeginNode(nodeId);
	NodeTitleBar("Sequence");

	// Input
	inputPin(inputPinId);

	// Output（複数）
	for (CompositeOutputPin pin : outputPins) {
		outputPin(pin.pinId);
	}

	if (ImGui::Button("+")) {
		CompositeOutputPin pin;
		pin.pinId = idGenerator_->Generate();
		outputPins.emplace_back(pin);
	}

	ImGui::SameLine();
	if (ImGui::Button("-") && outputPins.size() > 1) {
		outputPins.pop_back();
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
	for (CompositeOutputPin pin : outputPins) {
		outputPin(pin.pinId);
	}

	if (ImGui::Button("+")) {
		CompositeOutputPin pin;
		pin.pinId = idGenerator_->Generate();
		outputPins.emplace_back(pin);
	}

	ImGui::SameLine();
	if (ImGui::Button("-") && outputPins.size() > 1) {
		outputPins.pop_back();
	}


	ImNodes::EndNode();
}


void RandomSelectorEditorNode::Update() {
	ImNodes::BeginNode(nodeId);
	NodeTitleBar("RandomSelector");

	inputPin(inputPinId);

	for (CompositeOutputPin& pin : outputPins) {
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
		CompositeOutputPin pin;
		pin.pinId = idGenerator_->Generate();
		outputPins.emplace_back(pin);
	}

	ImGui::SameLine();
	if (ImGui::Button("-") && outputPins.size() > 1) {
		outputPins.pop_back();
	}

	ImNodes::EndNode();
}



void WeightSelectorEditorNode::Update() {
	ImNodes::BeginNode(nodeId);
	NodeTitleBar("WeightSelector");

	inputPin(inputPinId);

	for (CompositeOutputPin& pin : outputPins) {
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
		CompositeOutputPin pin;
		pin.pinId = idGenerator_->Generate();
		outputPins.emplace_back(pin);
	}

	ImGui::SameLine();
	if (ImGui::Button("-") && outputPins.size() > 1) {
		outputPins.pop_back();
	}

	ImNodes::EndNode();
}


//=============デコレータノード================

bool DecoratorEditorNode::HasPin(int pinId) {
	if (inputPinId == pinId) { return true; };
	if (outputPinId == pinId) { return true; };
	return false;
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

void RepeatEditorNode::SerializeExtra(nlohmann::json& json) {
	json["repeatCount"] = repeatCount;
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

void CooldownEditorNode::SerializeExtra(nlohmann::json& json) {
	json["cooldownTime"] = cooldownTime;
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

void BlackboardConditionEditorNode::SerializeExtra(nlohmann::json& json) {
	json["key"] = key;
}

//=============リーフノード================

bool LeafEditorNode::HasPin(int pinId) {
	if (inputPinId == pinId) { return true; };
	return false;
}

void ActionEditorNode::Update() {
	ImNodes::BeginNode(nodeId);
	NodeTitleBar("Action");

	inputPin(inputPinId);

	ImGui::SetNextItemWidth(150.0f);
	ImGui::InputText("Action", &actionId);

	ImNodes::EndNode();
}

void ActionEditorNode::SerializeExtra(nlohmann::json& json) {
	json["id"] = actionId;
}


void SubTreeEditorNode::Update() {
	ImNodes::BeginNode(nodeId);
	NodeTitleBar("SubTree");

	inputPin(inputPinId);

	ImGui::SetNextItemWidth(150.0f);
	ImGui::InputText("File", &filePath);

	ImNodes::EndNode();
}

void SubTreeEditorNode::SerializeExtra(nlohmann::json& json) {
	json["path"] = filePath;
}

#endif // USE_IMGUI
