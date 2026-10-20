# AL3ゲーム機能の移植

AL4_Game1内で完結するように、AL3_KamataEngine3D/DirectXGameのゲーム固有処理をNemoEngineへ移植。
旧エンジン、Library、シェーダー、数学・乱数・入力・描画・GlobalVariablesの独自実装は移植していない。NemoEngine本体の変更なし。

## 処理の流れ

GameSceneがstageDatas.csvを読む → fieldsのCSVからブロック・プレイヤー・敵を配置する → Playerが入力と地形衝突で移動量を決定する → GameSceneがエンジンのAABB判定で敵との接触を確認する → ヒット・ガード・死亡演出を再生する。

Game/GameplayにはPlayer、MapChipField、通常敵と盾持ち敵、カメラ制御、StageManager、Fade、Effectを配置。
描画はModel/Transform、回転はQuaternion、入力と調整値はNemoEngineの既存APIを使う。
旧HitEffect・GuardEffect・DeathParticlesはEffectにまとめ、天球はシーンから既存Modelで描画する。
デバッグカメラはBaseScene標準のF3を使用する。

## 操作

- 左右矢印：移動
- 上矢印：ジャンプ
- Space：突進攻撃／タイトルから開始
- Development・DebugのGameウィンドウ：Reload、追従／強制スクロール切替
- F3：既存エンジンのデバッグカメラ

Development・Debugはゲームから、Releaseはタイトルから開始。死亡後はタイトルへ戻る。

## リソース

resources/に移植元のフォルダー名・ファイル名・内部配置を維持してコピー。
モデルのロード指定はNemoEngineのファイルパス形式へ変更。一部MTLの絶対パスは同じフォルダーの画像名へ修正。
エンジン標準の白テクスチャ・axis・フォント・シェーダー等は既存のビルド後コピーを使う。

## 確認と制約

- Tests/MapChipFieldTests.vcxprojをDebug|x64でビルドすると、自動チェックも実行する。
- CSVの全2,000マスの座標往復、マップ範囲外・NaN・ファイル未検出、ステージ指定の異常値を確認する。
- 元ゲームの移動・攻撃・敵・エフェクトの値は60FPS基準を維持。低FPSでは進行が遅くなる。
- ステージ一覧はfield01・field02・field03だが、移植元に存在するCSVはfield01のみ。欠けたステージは新規作成せず、一覧もそのまま残している。現状はfield01を使う。
- ステージのtimeLimitは元コードでもゲーム進行に未使用なので、制限時間の新機能は追加していない。
- 実画面の起動・操作確認はユーザー指定で行わない。
