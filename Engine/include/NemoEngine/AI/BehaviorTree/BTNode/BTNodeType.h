#pragma once
#include <string>

namespace NemoEngine {

enum class BTNodeType {
    Root,
    Sequence,
    Selector,
    RandomSelector,
    WeightSelector,
    Inverter,
    Repeat,
    Cooldown,
    BlackboardCondition,
    Action,
    SubTree
};

// Enum → 文字列
inline std::string BTNodeTypeToString(BTNodeType type) {
    switch (type) {
        case BTNodeType::Root:                 return "Root";
        case BTNodeType::Sequence:             return "Sequence";
        case BTNodeType::Selector:             return "Selector";
        case BTNodeType::RandomSelector:       return "RandomSelector";
        case BTNodeType::WeightSelector:       return "WeightSelector";
        case BTNodeType::Inverter:             return "Inverter";
        case BTNodeType::Repeat:              return "Repeat";
        case BTNodeType::Cooldown:             return "Cooldown";
        case BTNodeType::BlackboardCondition:  return "BlackboardCondition";
        case BTNodeType::Action:               return "Action";
        case BTNodeType::SubTree:              return "SubTree";
        default:                               return "Unknown";
    }
}

// 文字列 → Enum
inline BTNodeType StringToBTNodeType(const std::string& str) {
    if (str == "Root")                return BTNodeType::Root;
    if (str == "Sequence")            return BTNodeType::Sequence;
    if (str == "Selector")            return BTNodeType::Selector;
    if (str == "RandomSelector")      return BTNodeType::RandomSelector;
    if (str == "WeightSelector")      return BTNodeType::WeightSelector;
    if (str == "Inverter")            return BTNodeType::Inverter;
    if (str == "Repeat")              return BTNodeType::Repeat;
    if (str == "Cooldown")            return BTNodeType::Cooldown;
    if (str == "BlackboardCondition") return BTNodeType::BlackboardCondition;
    if (str == "Action")              return BTNodeType::Action;
    if (str == "SubTree")             return BTNodeType::SubTree;

    return BTNodeType::Root; // デフォルト
}



} // namespace NemoEngine