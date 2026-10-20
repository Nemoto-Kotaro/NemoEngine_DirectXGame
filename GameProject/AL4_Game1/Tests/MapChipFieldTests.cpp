#include "Game/Gameplay/MapChipField.h"
#include "Game/Gameplay/StageManager.h"
#include <cassert>
#include <cmath>
#include <fstream>
#include <filesystem>
#include <iostream>
#include <limits>
#include <stdexcept>

int main(int argc, char** argv) {
    assert(argc == 2);
    const auto resources = std::filesystem::absolute(argv[1]);
    MapChipField map;
    map.LoadMapChipCsv((resources / "fields/field01.csv").string());
    int players = 0, enemies = 0, blocks = 0;
    for (uint32_t y = 0; y < map.GetNumBlockVertical(); ++y) {
        for (uint32_t x = 0; x < map.GetNumBlockHorizontal(); ++x) {
            auto position = map.GetMapChipPositionByIndex(x, y);
            auto index = map.GetMapChipIndexSetByPosition(position);
            assert(index.xIndex == x && index.yIndex == y);
            auto rect = map.GetRectByIndex(x, y);
            assert(rect.left < position.x && position.x < rect.right);
            assert(rect.bottom < position.y && position.y < rect.top);
            auto type = map.GetMapChipTypeByIndex(x, y);
            players += type == MapChipType::kPlayer;
            enemies += type == MapChipType::kEnemy;
            blocks += type == MapChipType::kBlock;
            if (type == MapChipType::kEnemy) { assert(map.GetMapChipSubIDByIndex(x, y) <= 1); }
        }
    }
    assert(players == 1 && enemies > 0 && blocks > 0);
    for (NemoEngine::Vector3 position : {NemoEngine::Vector3{-0.51f, 0, 0}, {0, -0.51f, 0},
         {99.5f, 0, 0}, {0, 19.5f, 0}, {std::numeric_limits<float>::quiet_NaN(), 0, 0}}) {
        auto index = map.GetMapChipIndexSetByPosition(position);
        assert(map.GetMapChipTypeByIndex(index.xIndex, index.yIndex) == MapChipType::kBlank);
    }
    assert(map.GetMapChipTypeByIndex(UINT32_MAX, UINT32_MAX) == MapChipType::kBlank);
    assert(map.GetMapChipSubIDByIndex(UINT32_MAX, UINT32_MAX) == 255);
    bool rejected = false;
    try { map.LoadMapChipCsv("missing-map.csv"); } catch (const std::runtime_error&) { rejected = true; }
    assert(rejected);
    map.LoadMapChipCsv((resources / "fields/field01.csv").string());
    std::filesystem::current_path(resources.parent_path());
    StageManager stages;
    stages.StageLoadCSV();
    assert(stages.GetCurrentStageData().name == "field01");
    stages.SetCurrentStageIndexByName("field01");
    rejected = false;
    try { stages.SetCurrentStageIndex(-1); } catch (const std::out_of_range&) { rejected = true; }
    assert(rejected);
    rejected = false;
    try { stages.GetStageData(100); } catch (const std::out_of_range&) { rejected = true; }
    assert(rejected);
    rejected = false;
    try { stages.SetCurrentStageIndexByName("missing"); } catch (const std::runtime_error&) { rejected = true; }
    assert(rejected);
    stages.StageLoadCSV();
    assert(stages.GetCurrentStageData().name == "field01");
    std::cout << "Map checks passed: 2000 coordinate round trips, boundary/missing-file checks; "
              << enemies << " enemies, " << blocks << " blocks\n";
}
