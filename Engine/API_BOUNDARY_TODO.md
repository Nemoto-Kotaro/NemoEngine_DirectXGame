# NemoEngine 公開 API 境界の整理メモ

このファイルは、`Engine/include/NemoEngine` に一旦配置したものの、公開 API と内部実装がまだ混在しているファイルを集約する。

今回はファイル配置だけを整理している。以下の項目は自動的に設計変更せず、1件ずつ理由を理解しながら解消する。

## 完了条件

- [x] Game Project のEngine用インクルードパスは `Engine/include` だけでビルドできる
- [ ] 公開ヘッダーから `Engine/src` のヘッダーを include しない
- [ ] 公開ヘッダーへ Windows、DirectX 12、XAudio2 の型を露出しない
- [x] Game は Manager、Renderer、GraphicsDevice、SceneManager などの内部クラスを直接使わない
- [ ] 公開ヘッダーは、それ単体を include してコンパイルできる

## 優先順

### 1. GraphicsComponent.h（完了）

対象: `include/NemoEngine/Graphics/GraphicsComponent/GraphicsComponent.h`

- [x] `EngineSettings` と `WindowSize` を独立した公開ヘッダーへ移す
- [x] `RenderDimension` を独立した公開描画型へ移す
- [x] 未使用だった `RenderLayer` を削除する
- [x] `MaterialData`、`MeshResource`、`MaterialResource`、`ShaderCompilerContext` を `src` 側へ移す
- [x] `MaterialLoadData` をAssetsのOBJ/MTL読み込み用内部型へ移す
- [x] `GraphicsComponent.h`を廃止し、D3D12、DXGI、DXC、Windowsへの不要な依存を消す

### 2. AssetsHandle.h

対象: `include/NemoEngine/Assets/AssetsHandle/AssetsHandle.h`

- `Texture` が `D3D12_GPU_DESCRIPTOR_HANDLE` を直接公開している
- `MeshHandle` が内部の `MeshResource*` を保持している
- `Material` と `PrimitiveType` を独立した公開型へ分ける
- Texture と Mesh は ID または不透明 Handle として公開する

### 3. Model.h / Sprite.h

対象:

- `include/NemoEngine/Assets/Model/Model.h`
- `include/NemoEngine/Assets/Sprite/Sprite.h`

- [x] `GraphicsComponent.h` への依存を外す
- D3D12 への残りの依存を外す
- `subMeshes_` などの内部データをどこまで Game に公開するか決める
- Material の個別変更に必要な最小 API を設計する

### 4. Sound.h / SoundInstance.h

対象:

- `include/NemoEngine/Audio/Sound/Sound.h`
- `include/NemoEngine/Audio/Sound/SoundInstance.h`

- `WAVEFORMATEX`、`BYTE`、`IXAudio2SourceVoice` を公開ヘッダーから隠す
- Pimpl または前方宣言した共有 Data を使う
- Game にはロード済み音声と再生操作だけを公開する

### 5. Input.h

対象: `include/NemoEngine/Platform/Input/Input.h`

- `MouseButton` と `PadButton` を `InputTypes.h` へ分離する
- `Input` 実装クラスを `src/Platform/Input` へ移す
- Windows、DirectInput、XInput 型を公開ヘッダーから外す
- 公開列挙値を XInput の定数へ直接依存させない

### 6. Camera / DirectionalLight / BaseScene

対象:

- `include/NemoEngine/Graphics/Camera/Camera.h`
- `include/NemoEngine/Graphics/Lighting/DirectionalLight/DirectionalLight.h`
- `include/NemoEngine/Scene/BaseScene/BaseScene.h`

- Camera のデバッグ軸用 Model を公開クラス本体から分離する
- [x] DirectionalLight から D3D12、内部ShaderData、GraphicsComponent依存を外す
- BaseScene が DebugCamera、Camera、Light を値で所有する設計を再検討する
- Camera と Light の所有方式が決まるまでは、大きな設計変更を保留する

### 7. NemoEngine.h

対象: `include/NemoEngine/NemoEngine.h`

- [x] 内部の `SceneManager.h` includeを公開`BaseScene.h`へ置き換える
- [x] ImGui、ImGuiUtility、DebugUtilityをUmbrella Headerから外す
- [ ] GlobalVariablesを常に公開入口へ含める必要があるか整理する
- 利用者向け関数と型だけをまとめる Umbrella Header にする
- 内部 Manager 取得ではなく、目的別の公開関数を提供する

### 8. Behavior Tree Runtime

対象: `include/NemoEngine/AI/BehaviorTree`

- Runtime の公開 API と Node 構築・JSON 読み込み実装を分離する
- `nlohmann/json.hpp` を `BTComponent.h` から外す
- Public の `BehaviorTree.h` と `BTRegistry.h` が `src/Tools/BehaviorTreeEditor` を参照している
- Editor 用コードは Runtime の公開ヘッダーから分離する

### 9. Debug / Utility

対象:

- `include/NemoEngine/Tools/Debug`
- `include/NemoEngine/Core/Logger/Logger.h`
- `include/NemoEngine/Core/Utility/Easing/Easing.h`

- GlobalVariables の利用 API と JSON 保存・ImGui 編集を分離する
- Logger の stream、履歴コンテナなどを cpp 側へ隠す
- Easing の計算機能と `ImGuiSelect()` を分離する
- DebugUtility の Windows / D3D12 型は原則 `src` 側へ置く

### 10. CollisionInformation.h

対象: `include/NemoEngine/Physics/Collision/CollisionInformation.h`

- Engine の公開型が Game 側のグローバル `Collider` を前方宣言している
- Engine 側の Collider 契約を作るか、CollisionInfo を Game 側へ置くか決める
- Engine から Game への逆依存にならない形にする

## 現在の暫定ルール

- `include/NemoEngine`: Game が現在必要とするヘッダーと、その依存ヘッダー
- `src`: Engine 内部実装、Manager、Platform 実装、Graphics Backend、Editor 実装
- 問題のある公開ヘッダーも、使用中なら無理に `src` へ隠さず、このファイルへ理由を記録する
- 1項目を直すごとに Debug x64 と Release x64 をビルドする
- API を直したら、この一覧の該当項目を更新する
