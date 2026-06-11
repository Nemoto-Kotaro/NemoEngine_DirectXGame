#include "BTRegistry.h"

void BTRegistry::Update() {
#ifdef USE_IMGUI
	for (auto& editor : editorMap_) {
		if (editor.second) {
			editor.second->Update();
		}
	}

#endif // USE_IMGUI
}

void  BTRegistry::RegisterData(const std::string& name, const std::string& filePath) {
	std::unique_ptr<BTData> data = std::make_unique<BTData>();
	data->SetFilePath(filePath);
	dataMap_[name] = std::move(data);

#ifdef USE_IMGUI
	std::unique_ptr<BTEditor> editor = std::make_unique<BTEditor>();
	editor->SetBTEditorName(name);
	editor->SetBTFileData(dataMap_[name].get());
	editorMap_[name] = std::move(editor);
#endif // USE_IMGUI
}


