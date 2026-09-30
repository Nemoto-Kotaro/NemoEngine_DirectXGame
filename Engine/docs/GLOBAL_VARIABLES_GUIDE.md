# GlobalVariables の使い方

`GlobalVariables` は、ゲーム中に ImGui で調整し、JSON に保存する **調整値専用** の仕組みです。ゲームの状態（HP、座標、現在のステート）を保存する用途には使いません。

## 既存の設計

調整値を持つクラスは、次の二つの関数を実装します。

```cpp
void Player::RegisterGlobalVariables() {
    auto* globals = NemoEngine::GetGlobalVariables();
    globals->CreateGroup(className);
    globals->AddItem(className, "kCharacterSpeed", kCharacterSpeed);
}

void Player::ApplyGlobalVariables() {
    auto* globals = NemoEngine::GetGlobalVariables();
    globals->ApplyValue(className, "kCharacterSpeed", kCharacterSpeed);
}
```

1. 起動時に `LoadFiles()` が `resources/GlobalVariables/*.json` を読む。
2. `RegisterGlobalVariables()` で、JSON にない値だけをコードの既定値で補う。
3. `ApplyGlobalVariables()` で、ストアの値をゲーム側メンバーへ反映する。
4. ImGui の **Save** でグループごとの JSON を保存する。

`CreatGroup()` は過去のコードのために残してあります。新規コードではスペルを直した `CreateGroup()` を使ってください。

## 改良点

- `ApplyValue()` はキー欠落・型不一致時に `false` を返し、対象の変数を変更しない。既定値が残る。
- `TryGetValue()` は `std::optional` で安全に取得できる。
- `AddItem()` は読み込み済みの正しい型の値を保持し、型が違う JSON 値だけ既定値へ戻す。
- JSON の破損・不正なグループ・未対応の値は、アサートで停止せずログに出して既定値を使う。
- 保存はグループごとに一回だけ行い、必要なディレクトリも作成する。

## ルール

- グループ名とキーは登録・適用で同じ定数を使う。
- `RegisterGlobalVariables()` を `ApplyGlobalVariables()` より先に呼ぶ。
- `int32_t`、`float`、`Vector3` 以外は登録できない。新しい型を増やす場合は JSON と ImGui の両方に対応を追加する。
- ImGui で変更した値を実行中に反映したい場合は、意図したタイミングで `ApplyGlobalVariables()` を再び呼ぶ。毎フレーム適用するか、リロード操作時だけ適用するかは各ゲーム側で選ぶ。
