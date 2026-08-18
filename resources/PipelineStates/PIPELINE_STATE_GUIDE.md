# PSO の作り方

このフォルダの `.json` は起動時にすべて読み込まれます。新しい PSO は JSON を1つ追加し、`Material::psoName` に同じ `name` を設定するだけで利用できます。

## 最小例

```json
{
  "name": "MyEffect",
  "rootSignature": "Default3D",
  "shader": { "vertex": "Shaders/Object3d.VS.hlsl", "pixel": "Shaders/MyEffect.PS.hlsl" }
}
```

未指定時は `Object3D`、triangle、opaque queue、背面カリング、solid、opaque blend、read_write depth になります。

| 項目 | 必須 | 指定値・意味 |
| --- | --- | --- |
| `name` | はい | PSOの一意な名前。Material の `psoName` で指定する。 |
| `rootSignature` | はい | `resources/RootSignatures` の `name`。シェーダのレジスタ定義と一致させる。 |
| `shader.vertex` | はい | 頂点シェーダへのプロジェクト相対パス。エントリポイントは `main`、プロファイルは `vs_6_0`。 |
| `shader.pixel` | はい | ピクセルシェーダへのプロジェクト相対パス。エントリポイントは `main`、プロファイルは `ps_6_0`。 |
| `inputLayout` | いいえ | `Object3D`（既定、位置・UV・法線）、`PositionNormal`（位置・法線）、または `Line`。Meshの頂点データ形式と一致させる。 |
| `primitive` | いいえ | `triangle`（既定）、`line`、`point`。 |
| `renderQueue` | いいえ | `opaque`（既定）または `transparent`。transparent はカメラから遠い順に描画する。 |
| `rasterizer.cull` | いいえ | `back`（既定）、`front`、`none`。 |
| `rasterizer.fill` | いいえ | `solid`（既定）または `wireframe`。 |
| `blend` | いいえ | `opaque`（既定）または `alpha`。alpha は通常の SrcAlpha / InvSrcAlpha 合成。 |
| `depth` | いいえ | `read_write`（既定）、`read_only`、`disabled`。 |

## 組み合わせの目安

| 描画目的 | renderQueue | blend | depth |
| --- | --- | --- | --- |
| 通常の3Dモデル | `opaque` | `opaque` | `read_write` |
| 半透明モデル・スプライト | `transparent` | `alpha` | `read_only` |
| 深度を無視するUI | `opaque` | `alpha` | `disabled` |

`Skeleton` は当たり判定の確認用PSOです。通常の三角形メッシュを、両面・半透明・ワイヤーフレームで描画します。

## 注意

- `name` の重複、存在しない Root Signature、存在しない `psoName` は起動時または描画時にエラーになります。
- `Object3D` はUVありMesh、`PositionNormal` はUVなしMesh専用です。異なる形式のMeshに指定すると描画時にエラーになります。
- 新しい Root Signature を使う場合、通常描画コードが設定する Material / Transform / Texture / Frame のスロット構成と一致している必要があります。
