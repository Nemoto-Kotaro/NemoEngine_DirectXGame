#pragma once
#include "BTNode/BTData.h"
#include <unordered_map>
#include <memory>

#ifdef USE_IMGUI
#include "BTEditor/BTEditor.h"
#endif // USE_IMGUI

class BTRegistry {
	BTEditor* selectedEditor_ = nullptr;
	bool isBTToolsOpen_ = false;
	std::unordered_map<std::string, std::unique_ptr<BTData>> dataMap_;

#ifdef USE_IMGUI
	std::unordered_map<std::string, std::unique_ptr<BTEditor>> editorMap_;
#endif // USE_IMGUI

public:
	void RegisterData(const std::string& name, const std::string& filePath);
	BTData* GetData(const std::string& name) { return dataMap_[name].get(); };

#ifdef USE_IMGUI
	// BTEditor* GetEditor(const std::string& name) {};
	void Update(); // 全EditorのUpdate()を呼ぶ

	void SetSelectedEditor(BTEditor* editor) { selectedEditor_ = editor; }
	void SetIsBTToolsOpen_(bool isOpen) { isBTToolsOpen_ = isOpen; };
	bool GetIsBTToolsOpen_() { return isBTToolsOpen_; };
	BTEditor* GetSelectedEditor() const { return selectedEditor_; }
#endif // USE_IMGUI
};

