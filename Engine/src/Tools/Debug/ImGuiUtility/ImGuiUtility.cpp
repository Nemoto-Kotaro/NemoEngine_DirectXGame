#include <NemoEngine/Tools/Debug/ImGuiUtility/ImGuiUtility.h>
#ifdef USE_IMGUI
#include <string>
#include <numbers>

namespace NemoEngine {

	namespace ImGuiUtility {


		ImVec2 ImGuiCurrentWindowSizeFromAspect(float aspect) {
			ImVec2 avail = ImGui::GetContentRegionAvail();
			ImVec2 size;

			float availAspect = avail.x / avail.y;

			if (availAspect > aspect) {
				// 横が余る → 縦基準
				size.y = avail.y;
				size.x = avail.y * aspect;
			} else {
				// 縦が余る → 横基準
				size.x = avail.x;
				size.y = avail.x / aspect;
			}

			return size;
		}



		void EditTransform2D(Transform2D& transform, const char* text) {
			std::string translateLabel = std::string(text) + "Translate";
			std::string rotationLabel = std::string(text) + "Rotate (x PI)";
			std::string scaleLabel = std::string(text) + "Scale";

			ImGui::DragFloat2(translateLabel.c_str(), &transform.position.x, 0.5f);
			float rotation = transform.rotation / std::numbers::pi_v<float>;
			if (ImGui::SliderFloat(rotationLabel.c_str(), &rotation, -2.0f, 2.0f)) transform.rotation = rotation * std::numbers::pi_v<float>;
			ImGui::DragFloat2(scaleLabel.c_str(), &transform.scale.x, 0.5f);
		}

		void EditUVTransform2D(Transform2D& transform, const char* text) {
			std::string translateLabel = std::string(text) + "UVTranslate";
			std::string rotationLabel = std::string(text) + "UVRotate (x PI)";
			std::string scaleLabel = std::string(text) + "UVScale";

			ImGui::DragFloat2(translateLabel.c_str(), &transform.position.x, 0.01f);
			float rotation = transform.rotation / std::numbers::pi_v<float>;
			if (ImGui::SliderFloat(rotationLabel.c_str(), &rotation, -2.0f, 2.0f)) transform.rotation = rotation * std::numbers::pi_v<float>;
			ImGui::DragFloat2(scaleLabel.c_str(), &transform.scale.x, 0.01f);
		}

		void EditTransform(Transform& transform, Vector3& editEuler, const char* text, float editSpeed) {

			std::string translateLabel = std::string(text) + "Translate";
			std::string rotationLabel = std::string(text) + "Rotate (x PI)";
			std::string scaleLabel = std::string(text) + "Scale";

			ImGui::DragFloat3(translateLabel.c_str(), &transform.translate.x, editSpeed);

			Vector3 rotation = editEuler / std::numbers::pi_v<float>;
			if (ImGui::DragFloat3(rotationLabel.c_str(), &rotation.x, editSpeed)) {
				editEuler = rotation * std::numbers::pi_v<float>;
				transform.rotation = QuaternionMath::FromEuler(editEuler);
			};

			ImGui::DragFloat3(scaleLabel.c_str(), &transform.scale.x, editSpeed);
		}


		void EditMaterial(Material& material, const char* text) {
			std::string colorLabel = std::string(text) + "Color";
			std::string lightingLabel = std::string(text) + "enableLighting";

			if (ImGui::CollapsingHeader(text)) {
				EditUVTransform2D(material.uvTransform, text);
				ImGui::ColorEdit4(colorLabel.c_str(), &material.color.x);
				bool enableLighting = material.enableLighting != 0;
				if (ImGui::Checkbox(lightingLabel.c_str(), &enableLighting)) {
					material.enableLighting = enableLighting ? true : false;
				}
			}
		}

		bool EditEasing(EaseSelect& easing, const char* text) {
			constexpr const char* kTypeNames[] = {
				"None", "Sine", "Quad", "Cubic", "Quart", "Quint", "Expo", "Circ", "Back", "Elastic", "Bounce"
			};
			constexpr const char* kModeNames[] = { "In", "Out", "InOut" };

			ImGui::PushID(text);
			ImGui::SeparatorText(text);
			int type = static_cast<int>(easing.type);
			int mode = static_cast<int>(easing.mode);
			const bool isChanged =
				ImGui::Combo("Type", &type, kTypeNames, IM_ARRAYSIZE(kTypeNames)) |
				ImGui::Combo("Mode", &mode, kModeNames, IM_ARRAYSIZE(kModeNames));
			if (isChanged) {
				easing.type = static_cast<EasingType>(type);
				easing.mode = static_cast<EasingMode>(mode);
			}
			ImGui::PopID();
			return isChanged;
		}

	}

} // namespace NemoEngine
#endif // USE_IMGUI
