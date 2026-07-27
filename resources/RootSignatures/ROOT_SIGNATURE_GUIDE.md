# Root Signature の作り方

このフォルダの `.json` は起動時にすべて読み込まれます。`name` は PSO 側の `rootSignature` が参照する一意の名前です。

## 最小例

```json
{
  "name": "Example",
  "parameters": [
    { "name": "Material", "type": "cbv", "register": 0, "visibility": "pixel" }
  ],
  "staticSamplers": []
}
```

## parameters

配列の順番が D3D12 の Root Parameter 番号になります。現在の標準描画コードは `Default3D` と同じ順番、すなわち Material=0、Transform=1、Texture=2、Frame=3 を前提にしています。

| 項目 | 必須 | 指定値・意味 |
| --- | --- | --- |
| `name` | はい | 人が識別する名前。現在は説明用だが、将来スロット名としても使う。 |
| `type` | はい | `cbv` または `srv_table`。 |
| `register` | はい | HLSL のレジスタ番号。CBVなら `b0` の `0`、SRVなら `t0` の `0`。0以上の整数。 |
| `visibility` | いいえ | `all`（既定）、`vertex`、`pixel`。そのデータを使うシェーダ段階。 |
| `count` | `srv_table` のみ | SRV の連続個数。既定は `1`。例: `8` は `t0`〜`t7`。 |

`cbv` は定数バッファ、`srv_table` はテクスチャなどの SRV 用ディスクリプタテーブルです。

## staticSamplers

固定サンプラです。シェーダの `SamplerState : register(s0)` と対応します。

| 項目 | 必須 | 指定値・意味 |
| --- | --- | --- |
| `name` | いいえ | 人が識別する名前。 |
| `register` | はい | HLSL の `s` レジスタ番号。0以上の整数。 |
| `filter` | いいえ | `linear`（既定）または `point`。 |
| `address` | いいえ | 現在は `wrap` のみ対応。明示しておくと意図が分かりやすい。 |
| `visibility` | いいえ | `all`（既定）、`vertex`、`pixel`。 |

## 注意

- JSON の Root Signature と HLSL の `register(...)` は必ず一致させる。
- 新しい Root Signature を追加しても、既存の通常描画に使うなら `Default3D` と同じ4スロットの並びを維持する。
- それ以外の並びを使う描画機能は、対応する Root Parameter を設定する専用の描画コードも必要になる。
