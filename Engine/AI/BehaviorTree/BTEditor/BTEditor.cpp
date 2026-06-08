#ifdef USE_IMGUI
#include "BTEditor.h"
#include "imgui.h"
#include "imnodes.h"
#include "Engine/NemoEngine.h"


BTEditor::BTEditor() {
    nodes_.emplace_back(std::make_unique<RootEditorNode>(&idGenerator_));
}

void BTEditor::Update() {
    ImGui::Begin("BT Editor");
    DrawNodeList();
    ImGui::End();

    // Canvasパネル
    ImGui::Begin("BT Canvas");
    ImNodes::BeginNodeEditor();
    for (std::unique_ptr<EditorNode>& node : nodes_) {
        node->Update();
    }

  /*  for (EditorLink& link : links_) {
        ImNodes::Link(link.linkId, link.startPinId, link.endPinId);
    }*/

    ImNodes::EndNodeEditor();

    //ノードの削除処理
    deleteNode();

    //// 接続検知
    //int startPinId, endPinId;
    //if (ImNodes::IsLinkCreated(&startPinId, &endPinId)) {
    //    AddLink(startPinId, endPinId);
    //}
    //int deletedLinkId;
    //if (ImNodes::IsLinkDestroyed(&deletedLinkId)) {
    //    RemoveLink(deletedLinkId);
    //}

    ImGui::End();
}

void BTEditor::AddNode(BTNodeType type) {
    switch (type) {
        case BTNodeType::Root:
        return;

        case BTNodeType::Sequence:
        nodes_.emplace_back(std::make_unique<SequenceEditorNode>(&idGenerator_));
        break;

        case BTNodeType::Selector:
        nodes_.emplace_back(std::make_unique<SelectorEditorNode>(&idGenerator_));
        break;

        case BTNodeType::RandomSelector:
        nodes_.emplace_back(std::make_unique<RandomSelectorEditorNode>(&idGenerator_));
        break;

        case BTNodeType::Inverter:
        nodes_.emplace_back(std::make_unique<InverterEditorNode>(&idGenerator_));
        break;

        case BTNodeType::Repeat:
        nodes_.emplace_back(std::make_unique<RepeatEditorNode>(&idGenerator_));
        break;

        case BTNodeType::Cooldown:
        nodes_.emplace_back(std::make_unique<CooldownEditorNode>(&idGenerator_));
        break;

        case BTNodeType::BlackboardCondition:
        nodes_.emplace_back(std::make_unique<BlackboardConditionEditorNode>(&idGenerator_));
        break;

        case BTNodeType::Action:
        nodes_.emplace_back(std::make_unique<ActionEditorNode>(&idGenerator_));
        break;

        case BTNodeType::SubTree:
        nodes_.emplace_back(std::make_unique<SubTreeEditorNode>(&idGenerator_));
        break;

        default:
        break;
    }
}

void BTEditor::DrawNodeList() {
    ImGui::Text("Nodes");
    ImGui::Separator();

    // 追加できるノード一覧
    if (ImGui::Button("Sequence")) {
        AddNode(BTNodeType::Sequence);
    }
    if (ImGui::Button("Selector")) {
        AddNode(BTNodeType::Selector);
    }
    if (ImGui::Button("RandomSelector")) {
        AddNode(BTNodeType::RandomSelector);
    }
    ImGui::Separator();
    if (ImGui::Button("Inverter")) {
        AddNode(BTNodeType::Inverter);
    }
    if (ImGui::Button("Repeat")) {
        AddNode(BTNodeType::Repeat);
    }
    if (ImGui::Button("Cooldown")) {
        AddNode(BTNodeType::Cooldown);
    }
    if (ImGui::Button("BlackboardCondition")) {
        AddNode(BTNodeType::BlackboardCondition);
    }
    ImGui::Separator();
    if (ImGui::Button("Action")) {
        AddNode(BTNodeType::Action);
    }
    if (ImGui::Button("SubTree")) {
        AddNode(BTNodeType::SubTree);
    }
}



void  BTEditor::deleteNode() {
    if (NemoEngine::IsKeyTrigger(DIK_BACKSPACE)) {
        std::vector<int> selectedNodes;
        selectedNodes.resize(ImNodes::NumSelectedNodes());
        if (!selectedNodes.empty()) {
            ImNodes::GetSelectedNodes(selectedNodes.data());
            for (int selectedId : selectedNodes) {
                if (nodes_.front()->nodeId == selectedId) continue;
                nodes_.erase(
                    std::remove_if(nodes_.begin(), nodes_.end(),
                        [selectedId](const std::unique_ptr<EditorNode>& node) {
                    return node->nodeId == selectedId;
                }),
                    nodes_.end()
                );
            }
        }
    }

    int hoveredNodeId = -1;
    if (ImNodes::IsNodeHovered(&hoveredNodeId) && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
        ImGui::OpenPopup("NodeContextMenu");
        rightClickedNodeId_ = hoveredNodeId; // 右クリックしたノードIDを記憶
    }

    if (ImGui::BeginPopup("NodeContextMenu")) {
        if (ImGui::MenuItem("Delete")) {
            if (nodes_.front()->nodeId != rightClickedNodeId_) {
                nodes_.erase(
                    std::remove_if(nodes_.begin(), nodes_.end(),
                        [this](const std::unique_ptr<EditorNode>& node) {
                    return node->nodeId == rightClickedNodeId_;
                }),
                    nodes_.end()
                );
            }
        }
        ImGui::EndPopup();
    }
}


#endif // USE_IMGUI