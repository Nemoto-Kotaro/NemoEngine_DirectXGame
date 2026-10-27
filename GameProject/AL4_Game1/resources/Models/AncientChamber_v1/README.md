# Ancient Chamber v1

今回のゲーム用に作成したオリジナルの背景素材です。外部配布モデルは使用していません。

## 使うファイル

- `AncientChamber.blend`: 編集用。Blender 5.0で作成。
- `Background.obj`: 柱と奥の建造物を配置済みの一体版。
- `PlatformStrip.obj`: 大きな床板を並べた一体版。
- `Pillar.obj`, `PillarMiddle.obj`, `PillarFar.obj`: 手前・中間・遠景の柱。原点は柱の足元、基本の高さ23。
- `FloorSlab.obj`: 幅4、奥行き4、上面Y=0、底面Y=-1の床板。
- `WallPanel.obj`, `RearPlatform.obj`, `Staircase.obj`: 個別に置ける壁、台座、階段。
- `Backdrop.obj`, `Monolith.obj`, `EnergyLine.obj`: 色面、中央構造物、細い光の単位モデル。
- `Chamber.mtl`: 生成した遺跡OBJの共通マテリアル。同じフォルダに置く。
- `GroundPlane.obj`, `GroundPlane.mtl`, `GroundPlane.png`: 追加した500×500の地面。原点に配置。テクスチャの20倍リピートはOBJのUVに反映済み。
- `Preview.png`: Blenderでの配置プレビュー。
- `CreateAssets.py`: Blenderのバックグラウンド実行用の再生成スクリプト。

## エンジン内

`GameEnvironment`は一体版ではなく単体モデルを共有して仮配置します。
`Environment`ウィンドウで個体を選択し、位置・回転・スケール・表示を編集できます。
回転は1が半回転。`Save Environment`で既存GlobalVariablesの`Environment.json`へ保存します。
保存値はReleaseでも初期化時に読み込みます。

Y上向き。背景の基準Xは6、床上面は現在のgroundYに合わせています。
現在の床は`FloorSlab`ではなく既存の`TileBlock`を使用します。上面をgroundYに揃えて横45個（列-32～12）を連結しています。1個の幅は`Block Floor Multiplier`で指定します。描画時にカメラの側面4平面で球カリングします。
`Block Floor Multiplier`で倍率を一括変更できます。間隔も連動し、床上面を基準に拡縮します。`Save Environment`で倍率と変更後の各ブロック配置をまとめて保存します。
`Block Floor Depth (Z)`で足場全体を前後に移動できます。変更したZ位置は倍率変更の基準にもなり、同じSaveボタンで保存されます。
`Background Height Offset`でTitleとGround Planeを除く全背景を上下できます。`Ground Plane Height`は新しい地面専用の高さです。どちらも個別配置に加算され、`Save Environment`で保存します。
床板や背景の移動は見た目だけで、プレイヤーの床判定は従来のgroundYのままです。

## 表現上の制限

遺跡素材の面の明暗と遠景の淡い色はマテリアルに含めており、Lightingを無効にしています。床のTileBlockは通常のLightingを使います。
光の線も明るい色のモデルで、実際の発光・ブルームは使用していません。フォグと被写界深度はGameSceneのポストエフェクトで設定します。
Blenderで一般的なOBJとして見るとXが反転します。NemoEngineの読み込み時のX反転に合わせて出力しています。
当たり判定や動く仕掛けは素材に含みません。
