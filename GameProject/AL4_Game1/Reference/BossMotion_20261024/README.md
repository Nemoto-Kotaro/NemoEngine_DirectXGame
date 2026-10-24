# 作り直し前のBoss実装（参考専用）

このフォルダは作り直し前のコード・JSON・テストの退避先です。
ビルド対象にも、実行時resourcesのコピー対象にも含めません。
コピー元と退避先のファイル内容が一致することを確認してから、作業用の実装を外しています。

- `Game/Object/Boss.h` / `Boss.cpp`：以前のBoss管理とImGui。
- `Game/System/BossMotion.h` / `BossMotion.cpp`：以前のモーション・時間・JSON処理。
- `Game/Object/Box.h` / `Box.cpp`：BaseTransformと親子管理を含む以前のBox。
- `Game/Scene/GameScene.h` / `GameScene.cpp`：以前のシーン接続。
- `resources/Boss`：調整済みJSONと以前の操作説明。
- `Tests`：以前のモーションテスト。
- `AL4_Game1.vcxproj` / `.filters`：退避時のプロジェクト登録内容。

退避したコードをそのまま戻すのではなく、必要な部分だけ参照します。
以降は1機能ずつ処理の流れとコードを読み、理解を確認してから次へ進めます。

退避時点では作業用のBoss.h / Boss.cppを空にし、Boxは初期化・描画・既存コライダーだけに戻しました。
現在の作業用コードの状態は、プロジェクト直下のREADME.mdを参照してください。
