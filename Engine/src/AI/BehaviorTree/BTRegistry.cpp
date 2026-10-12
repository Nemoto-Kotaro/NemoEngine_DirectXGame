#include <NemoEngine/AI/BehaviorTree/BTRegistry.h>

namespace NemoEngine {

void BTRegistry::Update() {
#ifdef USE_IMGUI
	if (isBTToolsOpen_) {
		if (selectedEditor_) {
			selectedEditor_->EditorContextSet();
			ImGui::Begin("BT Tools", &isBTToolsOpen_, ImGuiWindowFlags_NoBringToFrontOnFocus);
			std::string active = std::string("ActiveCanvas : ") + selectedEditor_->GetEditorName();
			ImGui::Text(active.c_str());


			switch (selectedEditor_->GetEditorMode()) {
				case BTEditorMode::Edit:
				ImGui::Text("EditorMode : Edit");
					break;
				case BTEditorMode::Debug:
				ImGui::Text("EditorMode : Monitor");
				break;
				default:
				break;
			}

			selectedEditor_->DrawNodeList();
			ImGui::Separator();
			selectedEditor_->DrawToolButtons(); // Save/Loadボタン

			ImGui::End();
		}
	}

	for (auto& editor : editorMap_) {
		if (editor.second) {
			editor.second->Update();
		}
	}

#endif // USE_IMGUI
}

void  BTRegistry::RegisterData(const std::string& name, const std::string& filePath) {
	if (dataMap_.contains(name)) {
#ifdef USE_IMGUI
		//ロードだけする
		editorMap_[name]->EditorContextSet();
		editorMap_[name]->LoadFromJson(filePath);
		editorMap_[name]->SetEditorIsOpen(true);
#endif // USE_IMGUI

	} else {
		//新しく作成
		std::unique_ptr<BTData> data = std::make_unique<BTData>();
		data->SetFilePath(filePath);
		dataMap_[name] = std::move(data);

#ifdef USE_IMGUI


		std::unique_ptr<BTEditor> editor = std::make_unique<BTEditor>();
		editor->SetBTEditorName(name);
		editor->SetBTFileData(dataMap_[name].get());
		editor->SetBTRegistry(this);
		editor->EditorContextSet();
		editor->LoadFromJson(filePath);
		editorMap_[name] = std::move(editor);
#endif // USE_IMGUI
	}
}

#ifdef USE_IMGUI
void BTRegistry::StartDebugMode(const std::string& editorName, BTComponent* target) {
	BTEditor* editor = GetEditor(editorName);
	if (editor) {
		editor->StartDebugMode(target);
	}
};

#endif // USE_IMGUI



} // namespace NemoEngine
