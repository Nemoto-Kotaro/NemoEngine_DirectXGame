#pragma once
#include "Engine/AI/BehaviorTree/BehaviorTree.h"
#include "Engine/Logger/Logger.h"

class Enemy {
public:
    Enemy() : btComponent_(&blackboard_) {
        RegisterActions();
        btComponent_.LoadBT(NemoEngine::GetBehaviorTreeRegisterFilePath("Enemy"));
    }

    void Update() {
        // Blackboardに状態を書く
        blackboard_.SetValue("EnemyNear", IsEnemyNear());

        // BTを実行
        btComponent_.Tick();
    }

private:
    void RegisterActions() {
        btComponent_.RegisterAction("Attack", [this]() -> NodeState { return Attack(); });
        btComponent_.RegisterAction("Idle", [this]() -> NodeState { return Idle(); });
    }

   
    // AI判断
    bool IsEnemyNear() {
        bool reslut = true;
        if (NemoEngine::Random(0.0f,1.0f) < 0.5f) {
            reslut = false;
        }

        return reslut;
    }

    // アクション
    int count = 0;
    NodeState Attack() {
        if (count < 120) {
            count++;
            return NodeState::Running;
        }

        count = 0;
        Logger::Log("Attack!");
        return NodeState::Success;
    }


    NodeState Idle() {
        Logger::Log("Idle!");
        return NodeState::Success;
    }

    Blackboard blackboard_;
    BTComponent btComponent_;
};