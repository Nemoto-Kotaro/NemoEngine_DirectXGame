# PSO の作り方

`3D/`、`2D/`、`PostProcess/` 以下の `.pso.json` は起動時に再帰的に読み込まれます。直下の旧フラット配置は読み込みません。3D用の新しい PSO は用途に合う階層へ JSON を追加し、Surface の実装でその PSO と頂点形式・AlphaMode・BlendMode の組み合わせを明示します。ゲーム側の Material は PSO 名ではなく Surface を指定します。2D用と画面合成用のPSOは別の描画経路で使います。

例: `3D/Surface/HalfLambert/UV/Blend/Add.pso.json` は「3D、Half-Lambert、UVあり、Blend、Add」を表します。JSON 内の `name` も `HalfLambert.UV.Blend.Add` とし、Renderer から参照します。シェーダーへのパスはプロジェクトルートからの相対パスです。

## 最小例

```json
{
  "name": "MyEffect",
  "rootSignature": "Default3D",
  "shader": { "vertex": "Shaders/3D/Common/Object3d.VS.hlsl", "pixel": "Shaders/3D/Effects/MyEffect.PS.hlsl" }
}
```

未指定時は `Object3D`、triangle、opaque queue、背面カリング、solid、opaque blend、read_write depth になります。

ゲーム側で選ぶ例（`model` はロード済みのモデル）:

```cpp
for (auto& subMesh : model.subMeshes_) {
    const auto layout = subMesh.meshHandle.GetVertexLayout();
    if (layout == NemoEngine::VertexLayout::PositionUVNormal) {
        subMesh.material.SetSurface(NemoEngine::SurfaceUV::HalfLambert);
    } else {
        subMesh.material.SetSurface(NemoEngine::SurfaceNoUV::HalfLambert);
    }
    const auto& surface = layout == NemoEngine::VertexLayout::PositionUVNormal
        ? NemoEngine::GetSurface(NemoEngine::SurfaceUV::HalfLambert)
        : NemoEngine::GetSurface(NemoEngine::SurfaceNoUV::HalfLambert);
    if (surface.Supports(layout, NemoEngine::AlphaMode::kBlend)) {
        subMesh.material.alphaMode = NemoEngine::AlphaMode::kBlend;
        subMesh.material.blendMode = NemoEngine::BlendMode::kNormal;
    }
}
```

使用可能なenum値は `SurfaceTypes.h` の `kSurfaceUVChoices` / `kSurfaceNoUVChoices` にも列挙しています。`SetSurface` 後はSurface固有の既定AlphaModeです。現在の Half-Lambert は UVありに Opaque / Masked / Blend、UVなしに Opaque / Blend を用意し、Blend はどちらも Normal / Add / Subtract / Multiply / Screen を選べます。UVなしの Masked はありません。Lambert と Unlit は現行HLSLに `clip` があるため、UVありの Masked のみです。デバッグワイヤーは `DrawDebugWire` で別に提出します。攻撃予告のPSOとシェーダーはエフェクト用資産として残していますが、現時点で専用の提出APIはありません。

| 項目 | 必須 | 指定値・意味 |
| --- | --- | --- |
| `name` | はい | PSOの一意な名前。Surface の実装や内部描画パスから参照する。 |
| `rootSignature` | はい | `resources/RootSignatures` の `name`。シェーダのレジスタ定義と一致させる。 |
| `shader.vertex` | はい | 頂点シェーダへのプロジェクト相対パス。エントリポイントは `main`、プロファイルは `vs_6_0`。 |
| `shader.pixel` | はい | ピクセルシェーダへのプロジェクト相対パス。エントリポイントは `main`、プロファイルは `ps_6_0`。 |
| `inputLayout` | いいえ | `Object3D`（既定、位置・UV・法線）、`PositionNormal`（位置・法線）、または `Line`。Meshの頂点データ形式と一致させる。 |
| `primitive` | いいえ | `triangle`（既定）、`line`、`point`。 |
| `renderQueue` | いいえ | `opaque`（既定）・`transparent`・`2d`・`screen`。後者2つは通常の3D描画一覧に入らない。 |
| `rasterizer.cull` | いいえ | `back`（既定）、`front`、`none`。 |
| `rasterizer.fill` | いいえ | `solid`（既定）または `wireframe`。 |
| `blend` | いいえ | `opaque`（既定）、`alpha`（Normal）、`add`、`subtract`、`multiply`、`screen`。 |
| `depth` | いいえ | `read_write`（既定）、`read_only`、`disabled`。 |

## 組み合わせの目安

| 描画目的 | renderQueue | blend | depth |
| --- | --- | --- | --- |
| 通常の3Dモデル | `opaque` | `opaque` | `read_write` |
| 半透明モデル・スプライト | `transparent` | `alpha` | `read_only` |
| 2Dスプライト・UI | `2d` | `alpha` | `disabled` |
| 合成・画面表示 | `screen` | `opaque` | `disabled` |

Normal は `src × srcAlpha + dest × (1 - srcAlpha)`、Add は `src × srcAlpha + dest`、Subtract は `dest - src × srcAlpha` です。Multiply は `src × dest`、Screen は `src + dest × (1 - src)` です。後者2つの RGB 合成には現在 `srcAlpha` を使いません。すべて GPU の描画先の範囲にクランプされます。

`Skeleton` は当たり判定の確認用PSOです。通常の三角形メッシュを、両面・半透明・ワイヤーフレームで描画します。

HLSLは `Shaders/3D`、`Shaders/2D`、`Shaders/PostProcess` に分けています。3D内は `Common`（共有の型・頂点シェーダー）、`Surface`（モデル表面）、`Effects`（空間に重ねる表現）、`Line`（線描画）に分類し、未実装の `Shadow` と `Particles` は空のまま用意しています。2D内は `Sprite` と未実装の `Particles` に分類しています。フォルダー分けは描画順を決めるものではありません。2D描画時は頂点形式に応じて `Sprite2D` または `ModelNoUV2D` を選び、3DのHLSLは再利用しません。

## 注意

- `name` の重複、存在しない Root Signature、Surface が参照する存在しない PSO は起動時にエラーになります。
- `Object3D` はUVありMesh、`PositionNormal` はUVなしMesh専用です。`meshHandle.GetVertexLayout()`を確認して対応する方のenumを選んでください。異なる形式のSurfaceを指定すると描画時にエラーになります。
- `Material::SetSurface` でSurfaceを選ぶと、そのSurfaceの既定AlphaModeに戻ります。対応しないAlphaModeは既定値に、対応しないBlendModeはNormalにフォールバックします。UVなしでBlendを指定してもUVなし用Opaqueにフォールバックします。
- 3Dの通常描画では Material / Transform / Texture / Frame / ShaderParameters、2Dの通常描画では Material / Transform / Texture という名前のパラメータが必要です。配列内の順番は問いません。
