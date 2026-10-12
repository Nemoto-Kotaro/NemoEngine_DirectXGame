#pragma once
#include <NemoEngine/AI/BehaviorTree/BTNode/BTNode.h>
#include <NemoEngine/AI/BehaviorTree/BTComponent/BTComponent.h>
#include <vector>

namespace NemoEngine {

class CompositeNode : public BTNode {
public:

	void AddChild(std::unique_ptr<BTNode> child, float weight = 1.0f, const std::string& blackboardKey = "") {
		children_.emplace_back(WeightedChild{ std::move(child), weight, blackboardKey });
	}

	BTNode* GetChild(int index) {
		if (index < children_.size()) { return children_[index].node.get(); }
		return nullptr;
	}

	//子供の数
	uint32_t GetChildCount() const {
		return static_cast<uint32_t>(children_.size());
	}

protected:
	struct WeightedChild {
		std::unique_ptr<BTNode> node;
		float weight = 1.0f;
		std::string blackboardKey = "";//空ならBlackboard使わない
	};

	std::vector<WeightedChild> children_;
};



//シーケンス
//子供を順番に実行。成功で継続
class SequenceNode : public CompositeNode {
public:
	NodeState TickImpl(BTContext& context) override;
};



//セレクター
//子供を順番に実行。1つ成功したら終わる
class SelectorNode : public CompositeNode {
public:
	NodeState TickImpl(BTContext& context) override;
};


//ランダムセレクター
//ランダムな順番に実行
class RandomSelectorNode : public CompositeNode {
public:
	NodeState TickImpl(BTContext& context) override;
};


//ウェイトセレクター
//ウェイトの順番に実行
class WeightSelectorNode : public CompositeNode {
public:
	NodeState TickImpl(BTContext& context) override;
};

} // namespace NemoEngine