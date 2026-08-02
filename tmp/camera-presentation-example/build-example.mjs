import fs from "node:fs/promises";
import { Presentation, PresentationFile } from "@oai/artifact-tool";

const OUT = "C:/Users/kotar/source/repos/CG2/CG2_DirectXGame/output/lockon_camera_structure_example.pptx";
const W = 1280;
const H = 720;
const C = {
  bg: "#1E1E1E",
  panel: "#292929",
  panel2: "#333333",
  white: "#F4F4F4",
  muted: "#A6ABB2",
  yellow: "#FFC933",
  red: "#E87373",
  blue: "#7AA7E8",
  line: "#595959",
};

const deck = Presentation.create({ slideSize: { width: W, height: H } });

function addBox(slide, left, top, width, height, fill = C.panel, line = C.line, radius = "rounded-xl") {
  return slide.shapes.add({
    geometry: "roundRect",
    position: { left, top, width, height },
    fill,
    line: { style: "solid", fill: line, width: 1 },
    borderRadius: radius,
  });
}

function addText(slide, value, left, top, width, height, fontSize = 24, color = C.white, bold = false, alignment = "left") {
  const shape = slide.shapes.add({
    geometry: "textbox",
    position: { left, top, width, height },
    fill: "none",
    line: { style: "solid", fill: "none", width: 0 },
  });
  shape.text = value;
  shape.text.style = { fontSize, color, bold, alignment, fontFace: "Yu Gothic" };
  return shape;
}

function addLine(slide, left, top, width, height = 2, color = C.yellow) {
  return slide.shapes.add({
    geometry: "rect",
    position: { left, top, width, height },
    fill: color,
    line: { style: "solid", fill: color, width: 0 },
  });
}

function addDot(slide, label, left, top, color, size = 64) {
  slide.shapes.add({
    geometry: "ellipse",
    position: { left, top, width: size, height: size },
    fill: color,
    line: { style: "solid", fill: color, width: 0 },
  });
  addText(slide, label, left - 40, top + size + 8, size + 80, 26, 16, C.white, true, "center");
}

function addArrow(slide, left, top, width = 54, height = 34) {
  slide.shapes.add({
    geometry: "rightArrow",
    position: { left, top, width, height },
    fill: C.yellow,
    line: { style: "solid", fill: C.yellow, width: 0 },
  });
}

function addSlide(title, index, kicker = "LOCK-ON CAMERA STUDY") {
  const slide = deck.slides.add();
  slide.background.fill = C.bg;
  addText(slide, kicker, 72, 34, 420, 22, 13, C.yellow, true);
  addText(slide, title, 72, 68, 1080, 54, 38, C.white, true);
  addLine(slide, 72, 136, 1136, 2, C.line);
  addText(slide, String(index).padStart(2, "0"), 1160, 664, 48, 22, 14, C.muted, false, "right");
  return slide;
}

function addMediaFrame(slide, label, left = 650, top = 196, width = 558, height = 380) {
  addBox(slide, left, top, width, height, "#252525", C.line);
  addText(slide, label, left + 24, top + 22, width - 48, 32, 22, C.muted, true, "center");
  addText(slide, "ここに画像・GIFを配置", left + 24, top + height / 2 - 12, width - 48, 32, 18, C.muted, false, "center");
}

function addBulletBlock(slide, lines, left = 72, top = 196, width = 510) {
  let y = top;
  for (const line of lines) {
    slide.shapes.add({ geometry: "ellipse", position: { left, top: y + 9, width: 10, height: 10 }, fill: C.yellow, line: { style: "solid", fill: C.yellow, width: 0 } });
    addText(slide, line, left + 24, y, width - 24, 54, 23, C.white, false);
    y += 72;
  }
}

// 1
{
  const s = deck.slides.add();
  s.background.fill = C.bg;
  addText(s, "バトルアクションで\n戦いやすいカメラ", 72, 248, 760, 130, 54, C.white, true);
  addLine(s, 72, 410, 180, 6, C.yellow);
  addText(s, "SEKIRO風 1v1 ロックオンカメラの分析と実装", 72, 438, 720, 32, 22, C.muted, false);
  addText(s, "LE2A_19 ネモト コタロウ", 72, 626, 400, 24, 17, C.muted, false);
  addMediaFrame(s, "戦闘画面", 850, 166, 358, 354);
}

// 2
{
  const s = addSlide("戦いやすさは、カメラの構図で変わる", 2);
  addBulletBlock(s, ["敵の位置を見失わない", "プレイヤーの操作方向を判断しやすい", "戦闘中に急な画面変化を起こさない"]);
  addMediaFrame(s, "戦闘中の画面例");
}

// 3
{
  const s = addSlide("目標はSEKIROのような1対1のロックオンカメラ", 3);
  addText(s, "見た目を再現するだけでなく、戦闘中の情報量を保つ。", 72, 180, 510, 68, 26, C.white, false);
  addBulletBlock(s, ["敵とプレイヤーを同時に捉える", "距離に応じて見下ろし方を変える", "ロック開始・切替を滑らかにつなぐ"], 72, 280);
  addMediaFrame(s, "SEKIRO参考GIF");
}

// 4
{
  const s = addSlide("敵は上、Playerは下を維持する", 4);
  addText(s, "この上下関係を維持しながら、周囲も見渡せることを目指す。", 72, 180, 500, 62, 24, C.white, false);
  addBox(s, 706, 184, 406, 420, "#252525", C.line);
  addLine(s, 909, 212, 2, 360, C.line);
  addDot(s, "Enemy", 876, 260, C.red, 66);
  addLine(s, 770, 384, 278, 2, C.yellow);
  addText(s, "画面中央", 934, 366, 100, 24, 15, C.muted, false);
  addDot(s, "Player", 876, 474, C.blue, 66);
  addText(s, "2D構図の目標", 738, 624, 340, 24, 18, C.muted, true, "center");
}

// 5
{
  const s = addSlide("今回できたもの", 5);
  addText(s, "分析した挙動を、自作エンジンの追従カメラへ実装した。", 72, 182, 500, 62, 26, C.white, false);
  addBulletBlock(s, ["Player基準のOrbit", "敵を上側へ寄せるPitch補正", "ロック開始・切替の補間"], 72, 290);
  addMediaFrame(s, "完成したロックオン動作GIF");
}

// 6
{
  const s = addSlide("既存のZ注目カメラを、戦闘向けに拡張する", 6);
  addText(s, "元の追従カメラに構図制御を足す方針とした。", 72, 182, 500, 52, 26, C.white, false);
  addBulletBlock(s, ["自由カメラのOrbit操作", "ロックオン対象の取得", "構図と補間の追加"], 72, 282);
  addMediaFrame(s, "変更前 / ベースカメラGIF");
}

// 7
{
  const s = deck.slides.add();
  s.background.fill = C.bg;
  addLine(s, 124, 196, 1032, 3, C.line);
  addText(s, "SEKIROカメラを分析する", 124, 290, 1032, 70, 50, C.white, true, "center");
  addText(s, "観察した挙動を、実装できる要求へ分解する。", 124, 390, 1032, 34, 24, C.muted, false, "center");
  addLine(s, 124, 498, 1032, 3, C.line);
}

// 8
{
  const s = addSlide("分析①：敵とPlayerには上下の役割がある", 8, "ANALYSIS 01");
  addBulletBlock(s, ["敵は画面上側に置かれる", "Playerは下側から操作状況を見せる", "二者を画面内に残すことが戦いやすさにつながる"]);
  addMediaFrame(s, "SEKIROの構図が分かる場面");
}

// 9
{
  const s = addSlide("構図を、画面上のZoneとして定義する", 9, "DESIGN 01");
  addText(s, "敵の画面座標を評価し、外れた量をカメラ補正へ使う。", 72, 180, 500, 70, 25, C.white, false);
  addBox(s, 700, 178, 438, 400, "#252525", C.line);
  addBox(s, 754, 224, 330, 190, "#31312A", C.yellow);
  addBox(s, 806, 270, 226, 98, "#3B3A2C", C.yellow);
  addText(s, "Hard Zone", 770, 238, 150, 24, 17, C.yellow, true);
  addText(s, "Soft Zone", 824, 285, 150, 24, 17, C.yellow, true);
  addDot(s, "Enemy", 902, 300, C.red, 56);
  addDot(s, "Player", 902, 472, C.blue, 56);
  addText(s, "敵の位置をZoneで評価", 720, 610, 398, 24, 18, C.muted, true, "center");
}

// 10
{
  const s = addSlide("分析②：敵が遠いほど、周囲を見渡す角度になる", 10, "ANALYSIS 02");
  addBulletBlock(s, ["近距離では二者を見下ろす", "遠距離ではカメラを低くする", "固定距離でもPitchを変えることで見え方を調整できる"]);
  addMediaFrame(s, "近距離 / 遠距離の比較GIF");
}

// 11
{
  const s = addSlide("距離から基準Pitchを作り、構図補正を重ねる", 11, "DESIGN 02");
  addText(s, "距離で決める基準Pitchに、Enemy Zoneの補正を加える。", 72, 180, 500, 70, 25, C.white, false);
  addDot(s, "Player", 680, 470, C.blue, 64);
  addDot(s, "Enemy", 980, 274, C.red, 64);
  addLine(s, 712, 502, 300, 2, C.yellow);
  addText(s, "敵との距離", 785, 514, 150, 24, 18, C.muted, false, "center");
  addText(s, "近い：Pitch大\n遠い：Pitch小", 770, 330, 180, 58, 20, C.white, true, "center");
  addText(s, "基準Pitch + Zone補正", 704, 610, 410, 28, 22, C.yellow, true, "center");
}

// 12
{
  const s = addSlide("分析③：ロック開始・切替では急にカメラが変わらない", 12, "ANALYSIS 03");
  addBulletBlock(s, ["ロック開始時に視点を急変させない", "対象変更時にも自然に向きを変える", "カメラ位置と回転を別々に滑らかにする"]);
  addMediaFrame(s, "ロック開始 / ターゲット切替GIF");
}

// 13
{
  const s = addSlide("目標Transformを作り、実カメラを追従させる", 13, "DESIGN 03");
  const xs = [150, 495, 840];
  const labels = ["理想カメラ\nTransform", "位置・回転を\n補間", "実際に描画する\nカメラ"];
  labels.forEach((label, i) => {
    addBox(s, xs[i], 300, 230, 126, i === 1 ? "#38341F" : C.panel, i === 1 ? C.yellow : C.line);
    addText(s, label, xs[i] + 18, 332, 194, 64, 23, C.white, true, "center");
    if (i < 2) addArrow(s, xs[i] + 252, 345, 66, 34);
  });
  addText(s, "状態が切り替わっても、実カメラは連続して動く。", 180, 506, 900, 32, 24, C.muted, false, "center");
}

// 14
{
  const s = deck.slides.add();
  s.background.fill = C.bg;
  addLine(s, 124, 196, 1032, 3, C.line);
  addText(s, "分析結果からカメラ構造を設計する", 124, 290, 1032, 70, 46, C.white, true, "center");
  addText(s, "構図・距離・滑らかさを、別の役割として分ける。", 124, 390, 1032, 34, 24, C.muted, false, "center");
  addLine(s, 124, 498, 1032, 3, C.line);
}

// 15
{
  const s = addSlide("実装の要求を3つに分けた", 15, "CAMERA DESIGN");
  const items = [
    ["Player基準", "操作キャラの位置を安定させる", C.blue],
    ["Enemy構図", "敵を上側へ寄せる", C.red],
    ["滑らかさ", "状態が変わっても連続させる", C.yellow],
  ];
  items.forEach((item, i) => {
    const x = 130 + i * 350;
    s.shapes.add({ geometry: "ellipse", position: { left: x + 94, top: 248, width: 146, height: 146 }, fill: item[2], line: { style: "solid", fill: item[2], width: 0 } });
    addText(s, item[0], x + 14, 295, 306, 34, 24, C.bg, true, "center");
    addText(s, item[1], x, 442, 334, 58, 20, C.white, false, "center");
  });
}

// 16
{
  const s = addSlide("全体は4段階のカメラ処理として構成した", 16, "STRUCTURE");
  const labels = ["3D Follow\nOrbit Center", "Orbit\nYaw / Pitch", "構図補正\nZone評価", "最終補間\n実カメラ"];
  labels.forEach((label, i) => {
    const x = 85 + i * 292;
    addBox(s, x, 290, 220, 128, i === 2 ? "#38341F" : C.panel, i === 2 ? C.yellow : C.line);
    addText(s, label, x + 14, 330, 192, 58, 22, C.white, true, "center");
    if (i < 3) addArrow(s, x + 224, 338, 54, 32);
  });
  addText(s, "各段階の役割を分けることで、調整箇所を明確にした。", 140, 504, 1000, 32, 24, C.muted, false, "center");
}

// 17
{
  const s = addSlide("3D Followが、Playerを基準にOrbit Centerを作る", 17, "IMPLEMENTATION 01");
  addText(s, "Playerの急な移動をそのままカメラへ渡さず、3D空間で追従する。", 72, 180, 500, 76, 24, C.white, false);
  addDot(s, "Player", 770, 454, C.blue, 68);
  addDot(s, "Orbit Center", 902, 414, C.yellow, 68);
  addDot(s, "Camera", 1012, 226, C.white, 60);
  addLine(s, 840, 484, 92, 2, C.yellow);
  addLine(s, 932, 414, 106, 2, C.line);
  addText(s, "SmoothDamp", 770, 536, 270, 28, 18, C.muted, false, "center");
}

// 18
{
  const s = addSlide("Enemy Zoneが、Pitchによる縦構図を調整する", 18, "PITCH CONTROL");
  addText(s, "Enemyが上側の範囲から外れた量を、Pitch補正へ変換する。", 72, 180, 520, 74, 24, C.white, false);
  addBox(s, 706, 188, 416, 390, "#252525", C.line);
  addBox(s, 756, 230, 316, 168, "#31312A", C.yellow);
  addBox(s, 804, 270, 220, 88, "#3B3A2C", C.yellow);
  addDot(s, "Enemy", 870, 246, C.red, 54);
  addText(s, "外れた量", 720, 460, 96, 24, 17, C.muted, false);
  addArrow(s, 818, 456, 58, 30);
  addText(s, "Pitch補正", 888, 460, 130, 24, 18, C.yellow, true);
}

// 19
{
  const s = addSlide("Yawは敵を中央へ戻す方向へ滑らかに追従する", 19, "IMPLEMENTATION 03");
  addText(s, "敵が横へ動いても、Orbit Yawを補間して中央側へ収束させる。", 72, 180, 500, 74, 24, C.white, false);
  addBox(s, 704, 204, 412, 330, "#252525", C.line);
  addLine(s, 910, 230, 2, 250, C.line);
  addDot(s, "Enemy", 1000, 310, C.red, 54);
  addArrow(s, 946, 334, 54, 30);
  addText(s, "中央へ\nゆっくり収束", 742, 548, 336, 48, 20, C.yellow, true, "center");
}

// 20
{
  const s = addSlide("ロック状態ごとの要求も、同じ最終補間へつなぐ", 20, "STATE TRANSITION");
  addBox(s, 120, 238, 250, 140, C.panel, C.line);
  addText(s, "自由カメラ\n入力からOrbitを作る", 140, 280, 210, 58, 22, C.white, true, "center");
  addBox(s, 120, 430, 250, 140, C.panel, C.line);
  addText(s, "ロックオン\n構図からOrbitを作る", 140, 472, 210, 58, 22, C.white, true, "center");
  addArrow(s, 414, 289, 74, 32);
  addArrow(s, 414, 481, 74, 32);
  addBox(s, 540, 322, 260, 148, "#38341F", C.yellow);
  addText(s, "desired\nTransform", 564, 364, 212, 58, 24, C.white, true, "center");
  addArrow(s, 838, 380, 74, 32);
  addBox(s, 948, 322, 202, 148, C.panel, C.line);
  addText(s, "実カメラ\nSmoothDamp / Slerp", 970, 364, 158, 58, 19, C.white, true, "center");
}

// 21
{
  const s = addSlide("実装結果：構図を保ちながら、戦闘状況を追える", 21, "RESULT");
  addText(s, "構図・距離・切替の3点を、実機で確認する。", 72, 180, 500, 56, 25, C.white, false);
  addMediaFrame(s, "完成GIF：構図 / 距離 / 切替", 650, 188, 558, 390);
  addBulletBlock(s, ["敵とPlayerを同時に捉える", "遠距離で周囲を見渡せる", "切替時も急なスナップを抑える"], 72, 292);
}

// 22
{
  const s = addSlide("まとめ：観察した挙動を、調整可能な構造へ分けた", 22, "CONCLUSION");
  addBulletBlock(s, ["画面上の構図をZoneとして定義した", "距離とZoneからPitchを調整した", "最終Transformの補間で状態遷移をつないだ"], 72, 204);
  addBox(s, 662, 206, 510, 286, "#252525", C.line);
  addText(s, "今後の課題", 686, 236, 460, 32, 26, C.yellow, true, "center");
  addText(s, "壁との衝突\nジャンプ・高低差\n構図が成立しない場合の例外処理", 706, 302, 420, 116, 24, C.white, false, "center");
  addText(s, "カメラは、戦いやすさを作るゲームプレイの一部である。", 118, 576, 1038, 34, 24, C.muted, false, "center");
}

await fs.mkdir("C:/Users/kotar/source/repos/CG2/CG2_DirectXGame/output", { recursive: true });
const pptx = await PresentationFile.exportPptx(deck);
await pptx.save(OUT);

for (const [i, slide] of deck.slides.items.entries()) {
  const blob = await deck.export({ slide, format: "png", scale: 1 });
  await fs.writeFile(`C:/Users/kotar/source/repos/CG2/CG2_DirectXGame/tmp/camera-presentation-example/slide-${String(i + 1).padStart(2, "0")}.png`, new Uint8Array(await blob.arrayBuffer()));
}
const montage = await deck.export({ format: "webp", montage: true, scale: 1 });
await fs.writeFile("C:/Users/kotar/source/repos/CG2/CG2_DirectXGame/tmp/camera-presentation-example/montage.webp", new Uint8Array(await montage.arrayBuffer()));
