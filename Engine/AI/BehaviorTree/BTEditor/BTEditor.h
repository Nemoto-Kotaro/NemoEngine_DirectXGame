#pragma once
#ifdef USE_IMGUI

#include <string>
#include <vector>
#include <memory>
#include "Engine/AI/BehaviorTree/BTNode/BTNodeType.h"
#include "Engine/AI/BehaviorTree/BTNode/BTData.h"
#include "NodeEditor.h"
#include "nlohmann/json.hpp"

class BTComponent;
struct ImNodesEditorContext;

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

enum class BTEditorMode {
	Edit,  // 編集モード
	Debug  // 監視モード
};

class BTEditor {
private:
	ImNodesEditorContext* imnodesContext_ = nullptr;

	//参照先のファイル
	BTData* btFile_ = nullptr;

	//モード
	BTEditorMode editorMode_ = BTEditorMode::Edit;

	bool isBTToolsOpen_ = true;
	std::string editorName_;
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

	//再帰的な書き出し
	nlohmann::json SerializeNode(EditorNode* node);

	//再帰的な読み込み
	EditorNode* DeserializeNode(const nlohmann::json& json, int parentOutputPinId);
public:
	BTEditor();
	~BTEditor();

	void Update();

	std::unique_ptr<EditorNode> CreateNode(BTNodeType type);
	void deleteNode();
	void DrawNodeList();

	void AddLink(int startPinId, int endPinId);
	void RemoveLink(int linkId);

	void SaveToJson(const std::string& filePath);
	void LoadFromJson(const std::string& filePath);
	void SetBTFileData(BTData* btFileData) { btFile_ = btFileData; };
	void SetBTEditorName(const std::string& name) { editorName_ = name; };

	void StartDebugMode(BTComponent* target);
	void EndDebugMode();
};

#endif // USE_IMGUI