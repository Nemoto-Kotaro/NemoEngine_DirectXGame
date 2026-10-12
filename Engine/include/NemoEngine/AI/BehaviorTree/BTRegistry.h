#pragma once
#include "BTNode/BTData.h"
#include <unordered_map>
#include <memory>

#ifdef USE_IMGUI
#include "Tools/BehaviorTreeEditor/BTEditor.h"
#endif // USE_IMGUI
namespace NemoEngine {

class BTComponent;

class BTRegistry {	
#ifdef USE_IMGUI
	BTEditor* selectedEditor_ = nullptr;
	bool isBTToolsOpen_ = true;
#endif // USE_IMGUI

	std::unordered_map<std::string, std::unique_ptr<BTData>> dataMap_;

#ifdef USE_IMGUI
	std::unordered_map<std::string, std::unique_ptr<BTEditor>> editorMap_;
#endif // USE_IMGUI

public:
	void RegisterData(const std::string& name, const std::string& filePath);
	BTData* GetData(const std::string& name) { return dataMap_[name].get(); };

	void Update(); // 全EditorのUpdate()を呼ぶ

#ifdef USE_IMGUI
	BTEditor* GetEditor(const std::string& name) { return editorMap_[name].get(); };
	void StartDebugMode(const std::string& editorName, BTComponent* target);

	void SetSelectedEditor(BTEditor* editor) { selectedEditor_ = editor; }
	void SetIsBTToolsOpen_(bool isOpen) { isBTToolsOpen_ = isOpen; };
	bool GetIsBTToolsOpen_() { return isBTToolsOpen_; };
	BTEditor* GetSelectedEditor() const { return selectedEditor_; }
#endif // USE_IMGUI
};



} // namespace NemoEngine
