#pragma once
#include <NemoEngine/AI/BehaviorTree/BehaviorTree.h>


namespace NemoEngine {

class AISystem {
private:
	BTRegistry btRegistry_;
public:
	BTRegistry* GetBTRegistry() { return &btRegistry_; };
	void Update();
};



} // namespace NemoEngine
