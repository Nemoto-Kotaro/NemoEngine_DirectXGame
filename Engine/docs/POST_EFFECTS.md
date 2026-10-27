# ポストエフェクト

`NemoEngine.h` をインクルードし、シーンの Update または Draw から毎フレーム呼ぶ。
呼び出し時に値をコピーする。呼ばなかったフレームには適用しない。

```cpp
NemoEngine::FogParameters fog;
fog.SetColor({0.35f, 0.4f, 0.45f});
fog.startDistance = 25.0f;
fog.endDistance = 80.0f;
fog.strength = 0.7f;
NemoEngine::ApplyPostEffect("Fog", fog);

NemoEngine::DepthOfFieldParameters depthOfField;
depthOfField.focusDistance = 20.0f;
depthOfField.focusRange = 5.0f;
depthOfField.blurDistance = 20.0f;
depthOfField.maxBlurRadius = 6.0f;
NemoEngine::ApplyPostEffect("DepthOfField", depthOfField);
```

色の初期値は従来と同じ {0.5f, 0.5f, 0.5f}。SetColor で変更できる。コンストラクターを持たないため、指示付き初期化も使える。
距離は、ワールドの原点ではなくカメラ前方からの距離。focusRange はピント距離の前後でぼかさない幅。
その範囲から blurDistance 離れると、最大 maxBlurRadius ピクセルのぼかしになる。
色はシェーダーが扱う線形RGB、strength は0～1。endDistance は startDistance より大きくする。

## 処理の流れ

1. ApplyPostEffect が PSO と設定値を Renderer に登録する。
2. 3D描画後、作業用テクスチャ2枚へ交互に出力し、呼び出し順で加工する。
3. Material::SetShaderParameters と既存の256バイト定数バッファ管理を使って設定値を渡す。
4. 加工結果に2DのUIを合成する。DebugのGameViewと通常表示には同じ結果が出る。
5. 次のフレーム開始時に登録を消す。

## エフェクトを追加する場合

- Shaders/PostProcess にピクセルシェーダーを追加する。
- resources/PipelineStates/PostProcess に描画設定JSONを追加する。Fog.pso.json を基に名前とシェーダーパスを変える。
- 共通の PostEffect ルートシグネチャを使う。Source=t0、Depth=t1、ShaderParameters=b0、Camera=b1。
- 設定構造体とHLSLのcbufferのメモリー配置を一致させる。上限は既存Materialと同じ256バイト。
- ApplyPostEffect の第1引数は描画設定JSONの name。Renderer の分岐追加は不要。

## 現在の制限

- 3D用カメラが1台の場合のみ適用する。複数台ではログを出して加工を省略する。
- 深度は深度を書き込む物体のもの。半透明のパーティクルなどは、その背後の深度で加工される。
- 被写界深度は単一画像の13点ぼかし。輪郭付近のにじみや、強いぼかしでのサンプル感がある。
- 作業用画像は通常の描画先と同じ解像度・色形式。HDRや多段縮小、深度の履歴は持たない。
