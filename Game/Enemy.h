#pragma once
#include "Engine/AI/BehaviorTree/BehaviorTree.h"
#include "Engine/Logger/Logger.h"

class Enemy {
public:
    Enemy() : btComponent_(&blackboard_) {
        RegisterActions();
        BuildBT();
    }

    void Update() {
        // Blackboardに状態を書く
        blackboard_.SetValue("EnemyNear", IsEnemyNear());

        // BTを実行
        btComponent_.Tick();
    }

private:
    void RegisterActions() {
        actionTable_["Attack"] = [this]() -> NodeState { return Attack(); };
        actionTable_["Idle"] = [this]() -> NodeState { return Idle(); };
    }

    void BuildBT() {
        std::unique_ptr<BTNode> root =
            BTLoader::BehaviorLoad("resources/AIAssets/BT.json", actionTable_);

        std::unique_ptr<RootNode> rootNode = std::make_unique<RootNode>();
        rootNode->SetChild(std::move(root));
        btComponent_.SetRoot(std::move(rootNode));
    }

    // AI判断
    bool IsEnemyNear() {
        // とりあえずfalse
        return false;
    }

    // アクション
    NodeState Attack() {
        // 攻撃処理

        Logger::Log("Attack!");

        return NodeState::Success;
    }

    NodeState Idle() {


        Logger::Log("Idle!");

        // 待機処理
        return NodeState::Success;
    }

    Blackboard blackboard_;
    BTComponent btComponent_;
    std::unordered_map<std::string, std::function<NodeState()>> actionTable_;
};