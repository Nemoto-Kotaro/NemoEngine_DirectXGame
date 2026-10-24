# Bossモーション

## 調整の流れ

1. Debug / Developmentで「Boss Motion」を開く。
2. 「Edit motion JSON」で編集対象を選ぶ。
3. 「Play from current Base」で、現在のBaseを開始値として単体再生する。
4. 各項目を変更する。Preview中は変更が即反映される。「Pause」「Preview time」で途中の姿勢も確認できる。
5. 「Save motion JSON」で保存する。別モーションを作る場合は名前を入力し「Duplicate selected as new JSON」を使う。
6. 「Boss settings / action order」で行動を追加し、Form / Move / ReturnのJSONを選択する。同じReturnを複数の行動で共用できる。
7. 「Play action」で一回実行。「Auto play」ではリスト順にループする。「Save settings JSON」で行動順も保存する。

JSON名は拡張子なしの半角英数字・`_`・`-`。パスの入力は不要。
初期状態は自動再生OFF。付属のform / move / returnは形成・維持・帰還を確認するための調整用データで、攻撃処理は含まない。

## データと座標

- `settings.json`：初期配置に使うモーション、Rootの待機時間、自動再生、行動順と各フェーズのJSON名。
- `motions/*.json`：一つのタイマーの再生時間、補間、Bossと8個のBoxの目標Transform、Shake、Wave。
- 設定時間は`motionTime` / `rootWaitTime`、boolは`isEnabled` / `isParented` / `isSmooth` / `isAutoPlay`。C++の計測値は`motionTimer_` / `rootTimer_`。
- 開始値はJSONに保存しない。再生開始時の現在のBaseTransformを取得する。
- 目標は選択した座標系での絶対値。Bossはワールド座標。BoxはParent ONならBoss基準、OFFならワールド座標。
- Parentの切替時は開始値を座標変換するので、Baseのワールド位置・姿勢・サイズを維持する。
- Boss / BoxのBaseTransformへ位置・回転・スケールを補間し、コピーした描画用TransformにだけShakeとWaveを加える。
- 親に接続したBoxにはBossの移動・回転・スケールと位置エフェクトが反映される。切り離したBoxには反映されない。
- ShakeとWaveは別々に有効化でき、両方を同時に使用可能。振幅は各軸の距離、周波数はHz、位相は度。
- 「Animate Base」をOFFにするとそのトラックのBaseを保持する。Shake / Waveは独立して有効。
- 回転入力は度、内部はQuaternionの最短経路補間。360度を指定するだけでは一周しない。
- 親子合成は既存エンジンのTRS合成を使用。非均等スケールと子の回転を組み合わせたシアー変形は扱わない。
- 中央の赤いCubeはDebug / Development限定。Releaseでは描画しない。

## 保存先

Debug / Developmentは元プロジェクトの`resources/Boss`を直接読み書きする。ウィンドウ上部に実際の保存先を表示。
Releaseやソースフォルダがない環境は実行場所の`resources/Boss`を読み込む。
実行フォルダへのコピーは既存のビルド後コピーを使用するので、Releaseで確認するときはビルドで更新する。
保存は一時ファイルへの書込が成功してから置換する。読込失敗時はログを出し、編集済みのデータは保持する。
「Reload all JSON」「Reset pose」は再生を停止し初期配置に戻す。未保存の編集を残す場合は先に保存する。

## 実装の入口

- `Boss`：Root / Action / Preview、行動順、8個のBoxの所有と更新、ImGui。
- `BossMotionPlayer`：現在値の記録、一つのタイマー、Baseの補間、位置エフェクトの計算。
- `Box`：BaseTransformと親子状態。描画用TransformはBossから毎フレーム適用する。

当たり判定の通知・ダメージ・共有HP・6種類の攻撃ロジックはこのモーション基盤には含めない。
既存BoxのAABBは固定サイズのまま。見た目の回転・スケールに追従する当たり判定は別途対応が必要。
自動テストはDeveloper Command Promptから`GameProject\AL4_Game1\Tests\RunBossMotionTests.cmd`で実行する。
