#pragma once
#ifdef USE_IMGUI
#include <string>
#include <vector>
#include <functional>
#include "imgui.h"
#include <NemoEngine/AI/BehaviorTree/BTNode/BTNodeType.h>
#include "nlohmann/json.hpp"

namespace NemoEngine {

class IdGenerator;

struct IdGenerators;

//============ノードの基礎==============
struct EditorNode {
	int nodeId;
	int inputPinId;

	EditorNode(IdGenerators gens);

	virtual void Update() = 0;
	virtual std::string GetType() = 0;
	virtual bool HasPin(int pinId) = 0;
	virtual void CollectPins(std::vector<int>& pins) = 0;
	virtual ~EditorNode() = default;
	virtual void SerializeExtra(nlohmann::json& json) {}
	virtual void DeserializeExtra(const nlohmann::json& json) {}
};

struct EditorLink {
	int linkId;
	int startPinId;
	int endPinId;
};

//============ルートノード==============
struct RootEditorNode : EditorNode {
	uint32_t rootColor_ = IM_COL32(204, 36, 0, 255);
	int outputPinId;
	RootEditorNode(IdGenerators gens);
	void Update() override;
	bool HasPin(int pinId) override;
	std::string GetType() override { return BTNodeTypeToString(BTNodeType::Root); }
	void CollectPins(std::vector<int>& pins) override {
		pins.push_back(outputPinId);
	};
};

//============コンポジットノード==============
struct CompositeEditorNode : EditorNode {
	struct CompositeOutputPin {
		int pinId;
		float weight = 1.0f;
		std::string blackboardKey = "";
	};

	uint32_t compositeColor_ = IM_COL32(0, 77, 140, 255);
	IdGenerator* idGenerator_;
	std::vector<CompositeOutputPin> outputPins;
	CompositeEditorNode(IdGenerators gens);

	bool HasPin(int pinId) override;
	void Update() override = 0;
	std::string GetType() override = 0;
	void CollectPins(std::vector<int>& pins) override {
		pins.push_back(inputPinId);
		for (CompositeOutputPin outputPin : outputPins) {
			pins.push_back(outputPin.pinId);
		}
	};
};

struct SequenceEditorNode : CompositeEditorNode {
	using CompositeEditorNode::CompositeEditorNode;

	void Update() override;
	std::string GetType() override { return BTNodeTypeToString(BTNodeType::Sequence); }
};

struct SelectorEditorNode : CompositeEditorNode {
	using CompositeEditorNode::CompositeEditorNode;

	void Update() override;
	std::string GetType() override { return BTNodeTypeToString(BTNodeType::Selector); }
};

struct RandomSelectorEditorNode : CompositeEditorNode {
	using CompositeEditorNode::CompositeEditorNode;

	void Update() override;
	std::string GetType() override { return BTNodeTypeToString(BTNodeType::RandomSelector); }
};

struct WeightSelectorEditorNode : CompositeEditorNode {
	using CompositeEditorNode::CompositeEditorNode;

	void Update() override;
	std::string GetType() override { return BTNodeTypeToString(BTNodeType::WeightSelector); }
};

//============デコレータ==============

struct DecoratorEditorNode :EditorNode {
	int outputPinId;
	uint32_t decoratorColor_ = IM_COL32(30, 4, 67, 255);

	DecoratorEditorNode(IdGenerators gens);

	bool HasPin(int pinId) override;
	void Update() override = 0;
	std::string GetType() override = 0;
	void CollectPins(std::vector<int>& pins) override {
		pins.push_back(inputPinId);
		pins.push_back(outputPinId);
	};
};

struct InverterEditorNode : DecoratorEditorNode {
	using DecoratorEditorNode::DecoratorEditorNode;

	void Update() override;
	std::string GetType() override { return BTNodeTypeToString(BTNodeType::Inverter); }
};

struct RepeatEditorNode : DecoratorEditorNode {
	using DecoratorEditorNode::DecoratorEditorNode;

	int repeatCount = 1;
	void Update() override;
	std::string GetType() override { return BTNodeTypeToString(BTNodeType::Repeat); }
	void SerializeExtra(nlohmann::json& json) override;
	void DeserializeExtra(const nlohmann::json& json)override;
};

struct CooldownEditorNode : DecoratorEditorNode {
	using DecoratorEditorNode::DecoratorEditorNode;

	float cooldownTime = 1.0f;
	void Update() override;
	std::string GetType() override { return BTNodeTypeToString(BTNodeType::Cooldown); }
	void SerializeExtra(nlohmann::json& json) override;
	void DeserializeExtra(const nlohmann::json& json)override;
};

struct BlackboardConditionEditorNode : DecoratorEditorNode {
	using DecoratorEditorNode::DecoratorEditorNode;
	std::string key = "";

	void Update() override;
	std::string GetType() override { return BTNodeTypeToString(BTNodeType::BlackboardCondition); }
	void SerializeExtra(nlohmann::json& json) override;
	void DeserializeExtra(const nlohmann::json& json)override;
};

//===========リーフノード==============


struct LeafEditorNode : EditorNode {
	LeafEditorNode(IdGenerators gens);

	bool HasPin(int pinId) override;
	void Update() override = 0;
	std::string GetType() override = 0;
	void CollectPins(std::vector<int>& pins) override {
		pins.push_back(inputPinId);
	};
};

struct ActionEditorNode : LeafEditorNode {
	using LeafEditorNode::LeafEditorNode;
	std::string actionId = "";

	uint32_t actionColor_ = IM_COL32(6, 67, 4, 255);
	void Update() override;
	std::string GetType() override { return BTNodeTypeToString(BTNodeType::Action); }
	void SerializeExtra(nlohmann::json& json) override;
	void DeserializeExtra(const nlohmann::json& json)override;
};

struct SubTreeEditorNode : LeafEditorNode {
	using LeafEditorNode::LeafEditorNode;
	std::string filePath = "";

	uint32_t subTreeColor_ = IM_COL32(113, 103, 0, 255);
	void Update() override;
	std::string GetType() override { return BTNodeTypeToString(BTNodeType::SubTree); }
	void SerializeExtra(nlohmann::json& json) override;
	void DeserializeExtra(const nlohmann::json& json)override;
};

#endif // USE_IMGUI

} // namespace NemoEngine