#pragma once
#ifdef USE_IMGUI

#include <string>
#include <vector>
#include <memory>
#include "Engine/AI/BehaviorTree/BTNode/BTNodeType.h"
#include "NodeEditor.h"

//IDを渡すだけのクラス
class IdGenerator {
public:
	int Generate() { return nextId_++; }

private:
	int nextId_ = 1;
};

class BTEditor {
private:
	std::string name_;
	std::vector<std::unique_ptr<EditorNode>> nodes_;
	std::vector<EditorLink> links_;

	IdGenerator idGenerator_;

	//最後に右クリされたノード
	int rightClickedNodeId_ = -1;
public:
	BTEditor();

	void Update();

	void AddNode(BTNodeType type);
	void DrawNodeList();

	void AddLink(int startPinId, int endPinId);
	void RemoveLink(int linkId);

	void SaveToJson();
	void LoadFromJson();

	void deleteNode();
};

#endif // USE_IMGUI