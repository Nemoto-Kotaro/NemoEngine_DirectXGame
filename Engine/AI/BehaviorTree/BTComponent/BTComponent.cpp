#include "BTComponent.h"
#include "Engine/AI/BehaviorTree/BehaviorTree.h"

void BTComponent::LoadBT(const std::string& filePath) {
    std::unique_ptr<BTNode> root =BTLoader::BehaviorLoad(filePath, actionTable_);

    std::unique_ptr<RootNode> rootNode = std::make_unique<RootNode>();
    rootNode->SetChild(std::move(root));
    SetRoot(std::move(rootNode));
}