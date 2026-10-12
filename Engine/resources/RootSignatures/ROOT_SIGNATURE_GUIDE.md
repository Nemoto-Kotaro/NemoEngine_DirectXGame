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

配列の順番が D3D12 の Root Parameter 番号になります。描画コードは各パラメータを `name` から検索するため、同じ用途のパラメータでも配列内の順番は固定ではありません。

| 項目 | 必須 | 指定値・意味 |
| --- | --- | --- |
| `name` | はい | 描画コードがバインド先を探す名前。3D通常描画は Material / Transform / Texture / Frame / ShaderParameters、2D通常描画は Material / Transform / Texture を使う。 |
| `type` | はい | `cbv` または `srv_table`。 |
| `register` | はい | HLSL のレジスタ番号。CBVなら `b0` の `0`、SRVなら `t0` の `0`。0以上の整数。 |
| `visibility` | いいえ | `all`（既定）、`vertex`、`pixel`。そのデータを使うシェーダ段階。 |
| `count` | `srv_table` のみ | SRV の連続個数。既定は `1`。例: `8` は `t0`〜`t7`。 |

`cbv` は定数バッファ、`srv_table` はテクスチャなどの SRV 用ディスクリプタテーブルです。

現在の `Default3D` は通常描画で `t0` のテクスチャを1枚だけ渡すため、`Texture` の `count` は `1` です。複数枚を使う Surface を追加する際は、必要な SRV を連続した領域に用意して描画側から渡す仕組みも合わせて設計してください。

## staticSamplers

固定サンプラです。シェーダの `SamplerState : register(s0)` と対応します。

| 項目 | 必須 | 指定値・意味 |
| --- | --- | --- |
| `name` | いいえ | 人が識別する名前。 |
| `register` | はい | HLSL の `s` レジスタ番号。0以上の整数。 |
| `filter` | いいえ | `linear`（既定）または `point`。 |
| `address` | いいえ | `wrap`（既定）または `clamp`。 |
| `visibility` | いいえ | `all`（既定）、`vertex`、`pixel`。 |

## 注意

- JSON の Root Signature と HLSL の `register(...)` は必ず一致させる。
- 3Dと2DではRoot Signatureを分けており、2DにはFrameの定数バッファを要求しない。
- `name` で順番の依存はなくなるが、新しい意味のデータを加えるときは、そのデータを設定する描画コードも必要になる。

## 3D Surface 固有の値（b3）

`Default3D` の `ShaderParameters` は、3D 描画一件ごとに用意される 256 バイトの CBV です。エンジンは中身を解釈せず、Material に設定した値をそのままコピーします。設定しなければ全バイトが 0 です。

```cpp
struct alignas(16) WaterParameters {
    float waveStrength;
    float speed;
    float padding[2];
};
material.SetShaderParameters(WaterParameters{0.5f, 2.0f, {0.0f, 0.0f}});
```

```hlsl
cbuffer WaterParameters : register(b3) {
    float waveStrength;
    float speed;
    float2 padding;
};
```

C++ と HLSL の各メンバの順序・サイズ・パディングを合わせてください。特に C++ の `bool` は HLSL の `bool` とサイズが異なるため、フラグには `uint32_t` を使います。256 バイトを超える値は設定できません。これは通常の 3D モデル／スプライト用の枠で、2D と Line にはまだ提供しません。
