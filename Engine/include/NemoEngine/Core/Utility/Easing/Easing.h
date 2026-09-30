#pragma once

//イージングの種類
enum EasingType {
	NONE,
	SINE,
	QUAD,
	CUBIC,
	QUART,
	QUINT,
	EXPO,
	CIRC,
	BACK,
	ELASTIC,
	BOUNCE
};

//イン,アウト,インアウトの選択
enum EasingMode {
	EASE_IN,
	EASE_OUT,
	EASE_INOUT,
};

// ImGuiなどで編集・保持するためのイージング設定。
struct EaseSelect {
	EasingType type = NONE;
	EasingMode mode = EASE_INOUT;
};

/// <summary>
/// イージングの種類をもつクラス
/// 種類に応じたイージング処理をできる
/// </summary>
class Easing {
public:
	Easing() = default;
	Easing(EasingType type, EasingMode mode)
		: type_(type), mode_(mode) {}

	/// <summary>
	/// 現在設定されているイージングを適用
	/// </summary>
	/// <param name="t">0.0f～1.0fの補間値</param>
	/// <returns>イージング適用後の補間値</returns>
	float Evaluate(float t) const;

	/// <summary>
	/// ImGui上でイージングの種類とモードを選択
	/// </summary>
	void ImGuiSelect();

	/// <summary>
	/// イージングの種類を設定
	/// </summary>
	void SetType(EasingType type) { type_ = type; }

	/// <summary>
	/// イージングのモードを設定
	/// </summary>
	void SetMode(EasingMode mode) { mode_ = mode; }

private:
	EasingType type_ = EasingType::NONE;
	EasingMode mode_ = EasingMode::EASE_INOUT;
};



//イージング
//Ease::で呼び出し
namespace Ease {
	float InSine(float t);
	float OutSine(float t);
	float InOutSine(float t);
	float InQuad(float t);
	float OutQuad(float t);
	float InOutQuad(float t);
	float InCubic(float t);
	float OutCubic(float t);
	float InOutCubic(float t);
	float InQuart(float t);
	float OutQuart(float t);
	float InOutQuart(float t);
	float InQuint(float t);
	float OutQuint(float t);
	float InOutQuint(float t);
	float InExpo(float t);
	float OutExpo(float t);
	float InOutExpo(float t);
	float InCirc(float t);
	float OutCirc(float t);
	float InOutCirc(float t);
	float InBack(float t);
	float OutBack(float t);
	float InOutBack(float t);
	float InElastic(float t);
	float OutElastic(float t);
	float InOutElastic(float t);
	float InBounce(float t);
	float OutBounce(float t);
	float InOutBounce(float t);
}
