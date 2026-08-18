#include "Boss.h"

using namespace NemoEngine;

void Boss::Initialize() {
	komaModel_ = ModelLoad("resources/Models/Boss/koma.obj");
	komaHeadModel_ = ModelLoad("resources/Models/Boss/komaHead.obj");

	// プレイヤーの正面に置く。後でボス出現演出の開始位置にも使う。
	worldTransform_.translate = { 0.0f, 0.0f, 8.0f };
	SetStackTransforms();
}

void Boss::Draw() {
	for (Transform& transform : komaTransforms_) {
		DrawModel(komaModel_, transform);
	}
	DrawModel(komaHeadModel_, headTransform_);
}

void Boss::SetStackTransforms() {
	// 通常コマのOBJは中心原点なので、最下段の底面が groundY (= worldTransform_.translate.y) に触れるように置く。
	for (size_t i = 0; i < kKomaCount; ++i) {
		komaTransforms_[i] = Transform::Identity();
		komaTransforms_[i].translate = worldTransform_.translate;
		komaTransforms_[i].translate.y += kKomaHalfHeight + kKomaHeight * static_cast<float>(i);
	}

	// 頭コマは下端位置が通常コマと揃うように作られている。
	// そのため最上段コマの上面に、頭コマの下端をぴったり置く。
	headTransform_ = Transform::Identity();
	headTransform_.translate = worldTransform_.translate;
	headTransform_.translate.y += kKomaHeight * static_cast<float>(kKomaCount) + kHeadBottomFromOrigin;
}
