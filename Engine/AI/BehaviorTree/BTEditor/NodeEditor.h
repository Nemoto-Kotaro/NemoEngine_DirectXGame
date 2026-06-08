#pragma once
#ifdef USE_IMGUI
#include <string>
#include <vector>
#include <functional>
#include "imgui.h"
#include "Engine/AI/BehaviorTree/BTNode/BTNodeType.h"

class IdGenerator;

//============ノードの基礎==============
struct EditorNode {
    int nodeId;
    int inputPinId;
    ImVec2 position = ImVec2(0.0f, 0.0f);

    EditorNode(IdGenerator* gen);

    virtual void Update() = 0;
    virtual std::string GetType() = 0;
    virtual ~EditorNode() = default;
};

struct EditorLink {
    int linkId;
    int startPinId;
    int endPinId;
};

//============ルートノード==============
struct RootEditorNode : EditorNode {
    int outputPinId;
    RootEditorNode(IdGenerator* gen);
    void Update() override;
    std::string GetType() override { return BTNodeTypeToString(BTNodeType::Root); }
};

//============コンポジットノード==============
struct SequenceEditorNode : EditorNode {
    IdGenerator* idGenerator_;
    std::vector<int> outputPinIds;
    SequenceEditorNode(IdGenerator* gen);
    void Update() override;
    std::string GetType() override { return BTNodeTypeToString(BTNodeType::Sequence); }
};

struct SelectorEditorNode : EditorNode {
    IdGenerator* idGenerator_;
    std::vector<int> outputPinIds;
    SelectorEditorNode(IdGenerator* gen);
    void Update() override;
    std::string GetType() override { return BTNodeTypeToString(BTNodeType::Selector); }
};

struct RandomSelectorEditorNode : EditorNode {
    struct RandomSelectorOutputPin {
        int pinId;
        float weight = 1.0f;
        std::string blackboardKey = "";
    };
    IdGenerator* idGenerator_;
    std::vector<RandomSelectorOutputPin> outputPins;
    RandomSelectorEditorNode(IdGenerator* gen);
    void Update() override;
    std::string GetType() override { return BTNodeTypeToString(BTNodeType::RandomSelector); }
};

//============デコレータ==============
struct InverterEditorNode : EditorNode {
    int outputPinId;
    InverterEditorNode(IdGenerator* gen);
    void Update() override;
    std::string GetType() override { return BTNodeTypeToString(BTNodeType::Inverter); }
};

struct RepeatEditorNode : EditorNode {
    int outputPinId;
    int repeatCount = 1;
    RepeatEditorNode(IdGenerator* gen);
    void Update() override;
    std::string GetType() override { return BTNodeTypeToString(BTNodeType::Repeat); }
};

struct CooldownEditorNode : EditorNode {
    int outputPinId;
    float cooldownTime = 1.0f;
    CooldownEditorNode(IdGenerator* gen);
    void Update() override;
    std::string GetType() override { return BTNodeTypeToString(BTNodeType::Cooldown); }
};

struct BlackboardConditionEditorNode : EditorNode {
    int outputPinId;
    std::string key = "";
    BlackboardConditionEditorNode(IdGenerator* gen);
    void Update() override;
    std::string GetType() override { return BTNodeTypeToString(BTNodeType::BlackboardCondition); }
};

//===========リーフノード==============
struct ActionEditorNode : EditorNode {
    std::string actionId = "";
    ActionEditorNode(IdGenerator* gen);
    void Update() override;
    std::string GetType() override { return BTNodeTypeToString(BTNodeType::Action); }
};

struct SubTreeEditorNode : EditorNode {
    std::string filePath = "";
    SubTreeEditorNode(IdGenerator* gen);
    void Update() override;
    std::string GetType() override { return BTNodeTypeToString(BTNodeType::SubTree); }
};

#endif // USE_IMGUI