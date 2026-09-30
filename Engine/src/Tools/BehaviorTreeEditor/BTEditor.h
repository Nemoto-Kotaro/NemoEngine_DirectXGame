#pragma once
#ifdef USE_IMGUI

#include <string>
#include <vector>
#include <memory>
#include <unordered_set>
#include <NemoEngine/AI/BehaviorTree/BTNode/BTNodeType.h>
#include <NemoEngine/AI/BehaviorTree/BTNode/BTData.h>
#include <NemoEngine/AI/BehaviorTree/BTNode/BTNode.h>
#include "NodeEditor.h"
#include "imnodes.h"
#include "nlohmann/json.hpp"

namespace NemoEngine {

class BTComponent;
class BTRegistry;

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
	::ImNodesEditorContext* imnodesContext_ = nullptr;

	//参照先のファイル
	BTData* btFile_ = nullptr;

	//モード
	BTEditorMode editorMode_ = BTEditorMode::Edit;

	BTComponent* debugTarget_ = nullptr;

	std::string editorName_;
	std::vector<std::unique_ptr<EditorNode>> nodes_;
	std::vector<EditorLink> links_;

	IdGenerator nodeIdGenerator_;
	IdGenerator pinIdGenerator_;
	IdGenerator linkIdGenerator_;

	//最後に右クリされたノード
	int rightClickedNodeId_ = -1;

	//更新処理
	void UpdateEditNode();
	void UpdateDebugNode();


	IdGenerators GetGenerators() { return IdGenerators{ &nodeIdGenerator_, &pinIdGenerator_ }; }
	void CleanUpLinks(int deletedNodeId);

	//検索関数
	EditorNode* FindNodeByPinId(int pinId);
	EditorNode* FindChildNode(int outputPinId);


	//再帰的な書き出し
	nlohmann::json SerializeNode(EditorNode* node);

	//再帰的な読み込み
	EditorNode* DeserializeNode(const nlohmann::json& json, int parentOutputPinId);

	//BT本体とIDの紐づけ
	void DistributeIds(BTComponent* target);
	void DistributeIdsRecursive(BTNode* btNode, EditorNode* editorNode);

	//レジスターの参照
	BTRegistry* registry_ = nullptr;

	//targetからRootまで登っていく。
	std::vector<EditorNode*> GetPathToRoot(EditorNode* targetNode);

	bool isEditorOpen_ = true;

	void UpdateDebugRunning(BTNode* runningNode);
	void UpdateDebugNormal();
	void DrawNodes(const std::unordered_set<int>& highlightIds, ImU32 color);
	void DrawLinks(const std::unordered_set<int>& highlightIds, ImU32 color);

public:
	BTEditor();
	~BTEditor();

	void Update();

	std::unique_ptr<EditorNode> CreateNode(BTNodeType type);
	void deleteNode();
	void DrawNodeList();
	void DrawToolButtons();

	void AddLink(int startPinId, int endPinId);
	void RemoveLink(int linkId);

	void SaveToJson(const std::string& filePath);
	void LoadFromJson(const std::string& filePath);
	void SetBTFileData(BTData* btFileData) { btFile_ = btFileData; };
	void SetBTEditorName(const std::string& name) { editorName_ = name; };
	void SetBTRegistry(BTRegistry* registry) { registry_ = registry; };
	void EditorContextSet() { ImNodes::EditorContextSet(imnodesContext_); };
	BTEditorMode GetEditorMode() { return editorMode_; };

	const std::string& GetEditorName() { return editorName_; };
	bool GetEditorIsOpen() { return isEditorOpen_; };
	void SetEditorIsOpen(bool isOpen) { isEditorOpen_ = isOpen; };

	void StartDebugMode(BTComponent* target);
	void EndDebugMode();
};

#endif // USE_IMGUI

} // namespace NemoEngine
