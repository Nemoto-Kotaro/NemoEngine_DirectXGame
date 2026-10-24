# AL4_Game1 — 2Dアクション基盤

## Bossの作り直し

以前のBoss・モーション・JSON編集機能は、`Reference/BossMotion_20261024`へ参考用に退避済み。
現在はBossの初期化・更新・描画と8個のBox、およびRoot・Intro・State1〜6のStart/Updateを実装している。
`Game/Object/Boss/BossMotion`は時間とイージングから補間を計算する補助クラス。`Lerp(start, target, motionTime, motionTimer, easing)`と`Slerp(...)`で結果を受け取り、State側でBaseTransformへ反映する。タイマーと開始値はState側で管理する。
`ChangeState`で変更先のStartを一度呼ぶ。ImGuiでRoot中にStateを選択できる。State2〜6は仮で即Rootへ戻る。JSON・Shake・波はまだ追加していない。BoxのBaseTransform・親子設定・描画用Transformの分離は復元済み。
State1は円状に展開し、上下に反射しながら横断した後、Boxをホーミングで初期配置へ戻す。帰還後のBoss位置から遠いBoxを優先し、空いている最寄りの戻り先を割り当てる。ImGuiの`Box Return`で初期角度（値×π）、速度、旋回速度、到着範囲を調整できる。角度0でXYの目標方向、0.5でZ方向。Zの符号は割り当て先から決める。
State1内部は`State1Phase`の`kSpread`・`kMove`・`kReturn`を関数ポインタ表で呼び分ける。段階変更時は余った時間を次へ引き継ぐ。
他のStateでも帰還後のBoss Transformを`AssignBoxReturnTargets`へ渡し、`StartBoxReturn()`を一度呼ぶ。`UpdateBoxReturn(deltaTime)`がtrueになるまで更新すれば帰還できる。初期方向と戻り先はBoss基準。切り離されたBoxはワールド座標で帰還し、到着後に再接続する。
Bossの調整値はGlobalVariablesの`State1 Circle Rush`（10項目）と`Box Return`（4項目）へ登録する。既存のBoss ImGuiで変更した値も同期され、`Global Variables`の各グループのSaveボタンで保存できる。保存先は実行時の`resources/GlobalVariables/`。起動時にJSONを読み、Boss初期化時とRoot中に反映する。
以降は1機能ずつコードを読み、理解を確認してから次の機能を追加する。

## 構成

- `Game/Scene`：床・プレイヤー・ボス・カメラの生成と更新、描画
- `Game/Object/Player`：左右移動、ジャンプ、一定の床Yによる接地
- `Game/Camera`：移植元の`margin`・`movableArea`による追従制限、戦闘構図への指数補間と`ScrollPush`
- `Game/Config`：エンジン起動設定
- `Game/Initialize`：エンジン既存の調整値読込
- `Tests`：Bossモーションの自動チェック

全構成でGameSceneから開始。左右矢印で移動、上矢印でジャンプ。
通常は`GamePhase::kStart`でX=-8から開始し、X=0以上へ進むと`kBossBattle`へ切り替わる。Bossは侵入時にIntroを開始し、1秒待機した後にState1へ進む。GameSceneは`Boss::IsIntroPlaying()`がtrueの間だけPlayer更新を止め、カメラ更新は続ける。カメラはCameraControllerの共通高さ（初期値4）を両フェーズで使い、上下にはプレイヤーを追従しない。Start中の横方向の追従猶予は左右0.35。
Start中のカメラは開始時のXより左へ戻らず、プレイヤーも開始時の画面左端より後ろへ出られない。Boss戦中はプレイヤーを追従せず、現在の表示範囲から上下左右にはみ出さないよう`Player::ScrollPush`で大きさを含めて位置と速度を補正する。戦闘構図への移行中も同じ制限を使う。
開発用の`GameScene::initialGamePhase_`を`kBossBattle`にすると、プレイヤーは`bossPlayerPosition_`、カメラはCameraControllerの戦闘構図から即開始する。`NEMO_DEV_TOOLS`がない構成は必ずStartから始まる。
ImGuiの`Camera`で共通高さ・Start/Bossのカメラ距離・Boss構図のX・追従/戦闘補間の強さ・左右の猶予幅を調整する。8項目はGlobalVariablesの`Camera`へ同期され、同グループのSaveボタンで保存できる。
プレイヤーと地形はエンジン標準のCubeを使い、デモ固有の素材には依存しない。
カメラの垂直画角は45度。エンジンのF3デバッグカメラはそのまま使える。

## 床

MapChipのCSVとマス判定は削除。床は全域で同じ高さ、段差・穴・左右の壁・天井なし。
床上面はGameSceneのgroundY_（初期値0.5）。プレイヤーの足元が床より下へ進んだら位置を戻し、落下速度を0にして接地する。
表示用の床はプレイヤーのX位置に追従するCube。カメラのマップ範囲制限は撤去した。

## 削除したもの

タイトル、敵、突進攻撃、ノックバック、死亡・ヒット・ガード・フェード演出、天球、
強制スクロール、ステージ管理と制限時間、デモモデル・画像・調整値。
共通エンジンとそのリソース・シェーダーは変更しない。

## 確認

`Tests/RunBossMotionTests.cmd`でBossモーションのテストを実行する。
移動速度は単位/秒、加速度は単位/秒²。減衰とカメラ追従も経過秒数に応じて計算する。
調整値のJSONキーは`acceleration`・`runSpeedLimit`。旧フレーム単位の値は使わない。
空中では横入力を反映しない仕様を維持。
実画面の起動確認は行わない。
