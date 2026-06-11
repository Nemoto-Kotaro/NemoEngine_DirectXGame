#pragma once
#include "BehaviorTree/BehaviorTree.h"


class AISystem {
private:
	BTRegistry btRegistry_;
public:
	BTRegistry* GetBTRegistry() { return &btRegistry_; };
	void Update();
};

