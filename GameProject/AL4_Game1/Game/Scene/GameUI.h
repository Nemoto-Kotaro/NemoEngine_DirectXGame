#pragma once
#include <NemoEngine/Assets/Sprite/Sprite.h>
#include <array>

// 画像の配置と描画。
class UI {
public:
    struct Layout {
        NemoEngine::Vector3 position;
        NemoEngine::Vector3 size;
        float scale = 1.0f;
    };

    void Initialize(const std::string& texturePath);
    void Initialize(NemoEngine::Texture texture);
    void Draw(const Layout* parent = nullptr);
    Layout& GetLayout() { return layout_; }
    NemoEngine::Sprite& GetSprite() { return sprite_; }

protected:
    Layout layout_{};
    NemoEngine::Sprite sprite_;
};

// 残量と、ダメージ後に遅れて減る表示。
class GaugeUI : public UI {
public:
    struct Settings {
        NemoEngine::Vector3 color;
        NemoEngine::Vector3 damageColor;
        NemoEngine::Vector3 backgroundColor;
        float damageWaitTime = 0.25f;
        float damageSpeed = 0.5f;
    };

    void Initialize();
    void Update(float ratio, bool isDamageTrailEnabled = true);
    void Draw(const Layout& panel, NemoEngine::Vector2 referenceSize);
    Settings& GetSettings() { return settings_; }

private:
    Settings settings_{};
    float ratio_ = 1.0f;
    float damageRatio_ = 1.0f;
    float damageWaitTimer_ = 0.0f;
};

// このゲームで使うUIの組み合わせ、配置調整、保存。
class GameUI {
public:
    void Initialize();
    void Update(float playerHp, float bossHp, float charge, bool isBossVisible);
    void Draw();

private:
    using Layout = UI::Layout;
    enum ImageIndex { kPlayerPanel, kBossPanel, kBossName, kControls, kImageCount };
    enum GaugeIndex { kPlayerHp, kBossHp, kCharge, kGaugeCount };
    enum class VariableMode { kRegister, kApply, kWrite };
    void GlobalVariables(VariableMode mode);
    void DebugImGui();

    std::array<UI, kImageCount> images_;
    std::array<GaugeUI, kGaugeCount> gauges_;
#ifdef USE_IMGUI
    std::array<NemoEngine::Texture, 4> comparisonTextures_;
#endif
    bool isBossVisible_ = false;
};
