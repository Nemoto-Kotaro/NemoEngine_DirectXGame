#pragma once
#include <NemoEngine/AI/BehaviorTree/BTNode/BTNode.h>
#include <string>
#include <functional>


//子供は単一(子供への修飾ノードなので)
namespace NemoEngine {

class DecoratorNode : public BTNode {
public:
	void SetChild(std::unique_ptr<BTNode> child) {
		child_ = std::move(child);
	}

	BTNode* GetChild() { return child_.get(); }

protected:
	std::unique_ptr<BTNode> child_;
};

///=============================
/// デコレータ(修飾)
///=============================

//結果を逆転するノード
class InverterNode : public DecoratorNode {
public:
	NodeState TickImpl(BTContext& context) override;
};

//下のアクションを繰り返すノード
class RepeatNode : public DecoratorNode {
public:
	RepeatNode(int repeatCount) : repeatCount_(repeatCount) {}

	NodeState TickImpl(BTContext& context) override;

private:
	int repeatCount_ = 1;
	int currentCount_ = 0;
};


///=============================
/// ガード(条件で下のノードを見ない)
///=============================

//クールダウンノード
class CooldownNode : public DecoratorNode {
public:
	CooldownNode(float cooldownTime) : cooldownTime_(cooldownTime) {}

	NodeState TickImpl(BTContext& context) override;

private:
	float cooldownTime_ = 0.0f;
	float nextTime_ = 0.0f;
};

//ブラックボードの値を見て判断するノード
class BlackboardConditionNode : public DecoratorNode {
public:
	BlackboardConditionNode(
		const std::string& key,
		std::function<bool(Blackboard*)> condition) :
		key_(key),
		condition_(condition) {
	}

	NodeState TickImpl(BTContext& context) override;

private:
	std::string key_;
	std::function<bool(Blackboard*)> condition_;
};

} // namespace NemoEngine