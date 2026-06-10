#pragma once
#ifdef USE_IMGUI

#include <string>
#include <vector>
#include <memory>
#include "Engine/AI/BehaviorTree/BTNode/BTNodeType.h"
#include "NodeEditor.h"
#include "nlohmann/json.hpp"

//IDを渡すだけのクラス
class IdGenerator {
public:
	int Generate() { return nextId_++; }

private:
	int nextId_ = 1;
};


//渡す用のクラス
struct IdGenerators {
	IdGenerator* nodeGen;
	IdGenerator* pinGen;
};

class BTEditor {
private:
	std::string name_;
	std::vector<std::unique_ptr<EditorNode>> nodes_;
	std::vector<EditorLink> links_;

	IdGenerator nodeIdGenerator_;
	IdGenerator pinIdGenerator_;
	IdGenerator linkIdGenerator_;

	//最後に右クリされたノード
	int rightClickedNodeId_ = -1;

	IdGenerators GetGenerators() { return IdGenerators{ &nodeIdGenerator_, &pinIdGenerator_ }; }
	void CleanUpLinks(int deletedNodeId);
	EditorNode* FindNodeByPinId(int pinId);
	EditorNode* FindChildNode(int outputPinId);
	nlohmann::json SerializeNode(EditorNode* node);
public:
	BTEditor();

	void Update();

	void AddNode(BTNodeType type);
	void deleteNode();
	void DrawNodeList();

	void AddLink(int startPinId, int endPinId);
	void RemoveLink(int linkId);

	void SaveToJson();
	void LoadFromJson();

};

#endif // USE_IMGUI