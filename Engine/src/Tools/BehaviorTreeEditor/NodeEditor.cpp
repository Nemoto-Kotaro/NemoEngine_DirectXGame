#ifdef USE_IMGUI
#include "NodeEditor.h"
#include "imnodes.h"
#include "imgui_stdlib.h"
#include "BTEditor.h"
#include <algorithm>

//============コンストラクタ============

namespace NemoEngine {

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


	LeafEditorNode::LeafEditorNode(IdGenerators gens) : EditorNode(gens) {}


	//============ヘルパー関数============

	void NodeTitleBar(const char* title) {
		ImNodes::BeginNodeTitleBar();
		ImGui::TextUnformatted(title);
		ImNodes::EndNodeTitleBar();
	}

	void outputPin(int pinID) {
		ImNodes::PushAttributeFlag(ImNodesAttributeFlags_EnableLinkDetachWithDragClick);
		ImNodes::BeginOutputAttribute(pinID);
		ImGui::Text("out");
		ImNodes::EndOutputAttribute();
	}

	void inputPin(int pinID) {
		ImNodes::PushAttributeFlag(ImNodesAttributeFlags_EnableLinkDetachWithDragClick);
		ImNodes::BeginInputAttribute(pinID);
		ImGui::Text("in");
		ImNodes::EndInputAttribute();
	}

	void TitleBarColor(uint32_t color) {
		ImNodes::PushColorStyle(ImNodesCol_TitleBar, color);
		int r = (color >> IM_COL32_R_SHIFT) & 0xFF;
		int g = (color >> IM_COL32_G_SHIFT) & 0xFF;
		int b = (color >> IM_COL32_B_SHIFT) & 0xFF;
		int a = (color >> IM_COL32_A_SHIFT) & 0xFF;

		r = std::min(r + 30, 255);
		g = std::min(g + 30, 255);
		b = std::min(b + 30, 255);

		ImU32 highlight = IM_COL32(r, g, b, a);

		ImNodes::PushColorStyle(ImNodesCol_TitleBarHovered, highlight);
		ImNodes::PushColorStyle(ImNodesCol_TitleBarSelected, highlight);
	}

	void EndColor() {
		ImNodes::PopColorStyle();
		ImNodes::PopColorStyle();
		ImNodes::PopColorStyle();
	}

	//============基底とルートノード============

	void RootEditorNode::Update() {
		TitleBarColor(rootColor_);
		ImNodes::BeginNode(nodeId);
		NodeTitleBar("Root");
		outputPin(outputPinId);

		ImNodes::EndNode();
		EndColor();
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

	//---更新---
	void SequenceEditorNode::Update() {
		TitleBarColor(compositeColor_);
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
		EndColor();
	}

	//---更新---
	void SelectorEditorNode::Update() {
		TitleBarColor(compositeColor_);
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
		EndColor();
	}


	//---更新---
	void RandomSelectorEditorNode::Update() {
		TitleBarColor(compositeColor_);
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
		EndColor();
	}



	//---更新---
	void WeightSelectorEditorNode::Update() {
		TitleBarColor(compositeColor_);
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
		EndColor();
	}


	//=============デコレータノード================

	bool DecoratorEditorNode::HasPin(int pinId) {
		if (inputPinId == pinId) { return true; };
		if (outputPinId == pinId) { return true; };
		return false;
	}


	//---更新---
	void InverterEditorNode::Update() {
		TitleBarColor(decoratorColor_);
		ImNodes::BeginNode(nodeId);
		NodeTitleBar("Inverter");

		inputPin(inputPinId);
		outputPin(outputPinId);

		ImNodes::EndNode();
		EndColor();
	}


	//---更新---
	void RepeatEditorNode::Update() {
		TitleBarColor(decoratorColor_);
		ImNodes::BeginNode(nodeId);
		NodeTitleBar("Repeat");

		inputPin(inputPinId);
		outputPin(outputPinId);

		ImGui::SetNextItemWidth(80.0f);
		ImGui::InputInt("Count", &repeatCount);

		ImNodes::EndNode();
		EndColor();
	}

	//---書きこみ書き出し---
	void RepeatEditorNode::SerializeExtra(nlohmann::json& json) {
		json["repeatCount"] = repeatCount;
	}

	void RepeatEditorNode::DeserializeExtra(const nlohmann::json& json) {
		repeatCount = json.value("repeatCount", 1);
	}

	//---更新---
	void CooldownEditorNode::Update() {
		TitleBarColor(decoratorColor_);
		ImNodes::BeginNode(nodeId);
		NodeTitleBar("Cooldown");

		inputPin(inputPinId);
		outputPin(outputPinId);

		ImGui::SetNextItemWidth(80.0f);
		ImGui::InputFloat("Time", &cooldownTime);

		ImNodes::EndNode();
		EndColor();
	}


	//---書きこみ書き出し---
	void CooldownEditorNode::SerializeExtra(nlohmann::json& json) {
		json["cooldownTime"] = cooldownTime;
	}

	void CooldownEditorNode::DeserializeExtra(const nlohmann::json& json) {
		cooldownTime = json.value("cooldownTime", 1.0f);
	}

	//---更新---
	void BlackboardConditionEditorNode::Update() {
		TitleBarColor(decoratorColor_);
		ImNodes::BeginNode(nodeId);
		NodeTitleBar("BlackboardCondition");

		inputPin(inputPinId);
		outputPin(outputPinId);

		ImGui::SetNextItemWidth(120.0f);
		ImGui::InputText("Key", &key);

		ImNodes::EndNode();
		EndColor();
	}


	//---書きこみ書き出し---
	void BlackboardConditionEditorNode::SerializeExtra(nlohmann::json& json) {
		json["key"] = key;
	}

	void BlackboardConditionEditorNode::DeserializeExtra(const nlohmann::json& json) {
		key = json.value("key", "");
	}


	//=============リーフノード================

	bool LeafEditorNode::HasPin(int pinId) {
		if (inputPinId == pinId) { return true; };
		return false;
	}

	//---更新---
	void ActionEditorNode::Update() {
		TitleBarColor(actionColor_);
		ImNodes::BeginNode(nodeId);
		NodeTitleBar("Action");

		inputPin(inputPinId);

		ImGui::SetNextItemWidth(150.0f);
		ImGui::InputText("Action", &actionId);

		ImNodes::EndNode();
		EndColor();
	}

	//---書きこみ書き出し---
	void ActionEditorNode::SerializeExtra(nlohmann::json& json) {
		json["id"] = actionId;
	}

	void ActionEditorNode::DeserializeExtra(const nlohmann::json& json) {
		actionId = json.value("id", "");
	}

	//---更新---
	void SubTreeEditorNode::Update() {
		TitleBarColor(subTreeColor_);
		ImNodes::BeginNode(nodeId);
		NodeTitleBar("SubTree");

		inputPin(inputPinId);

		ImGui::SetNextItemWidth(150.0f);
		ImGui::InputText(".json", &filePath);

		ImNodes::EndNode();
		EndColor();
	}

	//---書きこみ書き出し---
	void SubTreeEditorNode::SerializeExtra(nlohmann::json& json) {
		std::string path = filePath;

		// 末尾に.jsonがなければ追加
		if (path.size() < 5 || path.substr(path.size() - 5) != ".json") {
			path += ".json";
		}

		json["path"] = path;
	}

	void SubTreeEditorNode::DeserializeExtra(const nlohmann::json& json) {
		filePath = json.value("path", "");
	}



} // namespace NemoEngine
#endif // USE_IMGUI