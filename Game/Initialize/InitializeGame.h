#pragma once
#include "Engine/Assets/Model/Model.h"
#include "Engine/Audio/Sound/Sound.h"
#include <string>

///ゲーム側特殊な事情で必要な初期化処理を書きこむ
///あまり美しくはないのでここに書く量は少ないほどいい
void InitializeGame();

// 同じゲームリソースをシーンごとに読み直さないための共有読み込み。
const NemoEngine::Model& LoadGameModel(const std::string& filePath);
const NemoEngine::Sound& LoadGameSound(const std::string& filePath);
