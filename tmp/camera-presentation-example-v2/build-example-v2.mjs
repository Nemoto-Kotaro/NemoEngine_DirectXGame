import fs from "node:fs/promises";
import { Presentation, PresentationFile } from "@oai/artifact-tool";

const OUT = "C:/Users/kotar/source/repos/CG2/CG2_DirectXGame/output/lockon_camera_structure_example_v2.pptx";
const TMP = "C:/Users/kotar/source/repos/CG2/CG2_DirectXGame/tmp/camera-presentation-example-v2";
const C = { bg: "#1E1E1E", panel: "#292929", panel2: "#37341F", white: "#F4F4F4", muted: "#A6ABB2", yellow: "#FFC933", blue: "#7AA7E8", red: "#E87373", line: "#595959" };
const deck = Presentation.create({ slideSize: { width: 1280, height: 720 } });

function text(s, value, left, top, width, height, size = 24, color = C.white, bold = false, alignment = "left") {
  const x = s.shapes.add({ geometry: "textbox", position: { left, top, width, height }, fill: "none", line: { style: "solid", fill: "none", width: 0 } });
  x.text = value;
  x.text.style = { fontSize: size, color, bold, alignment, fontFace: "Yu Gothic" };
  return x;
}
function box(s, left, top, width, height, fill = C.panel, line = C.line) {
  return s.shapes.add({ geometry: "roundRect", position: { left, top, width, height }, fill, line: { style: "solid", fill: line, width: 1 }, borderRadius: "rounded-xl" });
}
function line(s, left, top, width, height = 2, color = C.line) {
  return s.shapes.add({ geometry: "rect", position: { left, top, width, height }, fill: color, line: { style: "solid", fill: color, width: 0 } });
}
function dot(s, label, left, top, color, size = 60) {
  s.shapes.add({ geometry: "ellipse", position: { left, top, width: size, height: size }, fill: color, line: { style: "solid", fill: color, width: 0 } });
  text(s, label, left - 40, top + size + 7, size + 80, 24, 16, C.white, true, "center");
}
function arrow(s, left, top, width = 54, height = 32) {
  s.shapes.add({ geometry: "rightArrow", position: { left, top, width, height }, fill: C.yellow, line: { style: "solid", fill: C.yellow, width: 0 } });
}
function slide(title, n, kicker = "LOCK-ON CAMERA") {
  const s = deck.slides.add();
  s.background.fill = C.bg;
  text(s, kicker, 72, 34, 310, 20, 13, C.yellow, true);
  text(s, title, 72, 68, 1120, 54, 37, C.white, true);
  line(s, 72, 136, 1136);
  text(s, String(n).padStart(2, "0"), 1154, 664, 54, 22, 14, C.muted, false, "right");
  return s;
}
function media(s, label, left = 650, top = 196, width = 558, height = 380) {
  box(s, left, top, width, height, "#252525");
  text(s, label, left + 24, top + 22, width - 48, 30, 21, C.muted, true, "center");
  text(s, "ここに画像・GIFを配置", left + 24, top + height / 2 - 12, width - 48, 30, 18, C.muted, false, "center");
}
function bullets(s, values, left = 72, top = 204, width = 510) {
  values.forEach((value, i) => {
    const y = top + i * 76;
    s.shapes.add({ geometry: "ellipse", position: { left, top: y + 9, width: 10, height: 10 }, fill: C.yellow, line: { style: "solid", fill: C.yellow, width: 0 } });
    text(s, value, left + 26, y, width - 26, 54, 23, C.white, false);
  });
}
function divider(title, subtitle) {
  const s = deck.slides.add();
  s.background.fill = C.bg;
  line(s, 124, 196, 1032, 3);
  text(s, title, 124, 290, 1032, 70, 48, C.white, true, "center");
  text(s, subtitle, 124, 390, 1032, 34, 24, C.muted, false, "center");
  line(s, 124, 498, 1032, 3);
}

// 1 - 5: context and target
{
  const s = deck.slides.add(); s.background.fill = C.bg;
  text(s, "バトルアクションで\n戦いやすいカメラ", 72, 242, 760, 138, 54, C.white, true);
  line(s, 72, 410, 180, 6, C.yellow);
  text(s, "SEKIRO風 1v1 ロックオンカメラの分析と実装", 72, 440, 720, 32, 22, C.muted);
  text(s, "LE2A_19 ネモト コタロウ", 72, 626, 400, 24, 17, C.muted);
  media(s, "戦闘画面", 850, 166, 358, 354);
}
{
  const s = slide("戦いやすさは、カメラの構図で変わる", 2);
  bullets(s, ["敵の位置を見失わない", "Playerの操作状況を判断しやすい", "戦闘中に急な画面変化を起こさない"]);
  media(s, "戦闘中の画面例");
}
{
  const s = slide("目標はSEKIROのような1対1のロックオンカメラ", 3);
  text(s, "見た目だけでなく、戦闘中の情報を保つカメラを目指す。", 72, 182, 510, 64, 25);
  bullets(s, ["敵とPlayerを同時に捉える", "距離で見下ろす角度を変える", "ロック開始・切替を滑らかにつなぐ"], 72, 282);
  media(s, "SEKIRO参考GIF");
}
{
  const s = slide("敵は上、Playerは下を維持する", 4);
  text(s, "上下関係を保ちながら、周囲も見渡せる構図を作る。", 72, 184, 510, 60, 25);
  box(s, 712, 182, 398, 420, "#252525");
  line(s, 910, 210, 2, 360);
  dot(s, "Enemy", 880, 258, C.red, 62);
  line(s, 770, 382, 278, 2, C.yellow);
  text(s, "画面中央", 932, 366, 100, 24, 15, C.muted);
  dot(s, "Player", 880, 474, C.blue, 62);
  text(s, "目標とする画面構図", 742, 624, 338, 24, 18, C.muted, true, "center");
}
{
  const s = slide("今回できたもの", 5);
  text(s, "自作エンジンに、構図を意識したロックオンカメラを実装した。", 72, 180, 510, 72, 25);
  bullets(s, ["Player基準の3D Follow", "敵を上側へ寄せる構図補正", "ロック開始・切替の補間"], 72, 292);
  media(s, "完成したロックオン動作GIF");
}

// 6 - 12: analysis and its immediate design response
divider("SEKIROカメラを分析する", "観察した挙動を、実装できる要求へ分解する。");
{
  const s = slide("分析①：敵とPlayerには上下の役割がある", 7, "ANALYSIS 01");
  bullets(s, ["敵は画面上側に置かれる", "Playerは下側から操作状況を見せる", "二者を画面内に残すことが戦いやすさにつながる"]);
  media(s, "SEKIROの構図が分かる場面");
}
{
  const s = slide("設計①：Enemyだけを2D Zoneで評価する", 8, "DESIGN 01");
  text(s, "Playerは3D空間で追従し、Enemyの画面位置だけを構図の指標にする。", 72, 180, 510, 76, 24);
  box(s, 700, 178, 438, 400, "#252525");
  box(s, 754, 224, 330, 190, "#31312A", C.yellow);
  box(s, 806, 270, 226, 98, "#3B3A2C", C.yellow);
  text(s, "Hard Zone", 778, 238, 150, 24, 17, C.yellow, true);
  text(s, "Soft Zone", 824, 285, 150, 24, 17, C.yellow, true);
  dot(s, "Enemy", 902, 302, C.red, 56);
  dot(s, "Player", 902, 472, C.blue, 56);
  text(s, "Enemyの位置をZoneで評価", 720, 610, 398, 24, 18, C.muted, true, "center");
}
{
  const s = slide("分析②：敵が遠いほど、周囲を見渡す角度になる", 9, "ANALYSIS 02");
  bullets(s, ["近距離では二者を上から捉える", "遠距離では周囲を見渡しやすい", "カメラの距離ではなく、見下ろす角度が変化する"]);
  media(s, "近距離 / 遠距離の比較GIF");
}
{
  const s = slide("設計②：距離に応じて見下ろす角度を調整する", 10, "DESIGN 02");
  text(s, "敵との距離から基準角度を作り、Enemy Zoneの補正を重ねる。", 72, 180, 510, 76, 24);
  dot(s, "Player", 686, 470, C.blue, 64);
  dot(s, "Enemy", 978, 274, C.red, 64);
  line(s, 718, 502, 292, 2, C.yellow);
  text(s, "敵との距離", 790, 515, 150, 24, 18, C.muted, false, "center");
  text(s, "近い：見下ろす角度 大\n遠い：見下ろす角度 小", 758, 334, 220, 56, 20, C.white, true, "center");
  text(s, "基準角度 + Zone補正", 714, 612, 400, 28, 22, C.yellow, true, "center");
}
{
  const s = slide("分析③：ロック開始・切替では急にカメラが変わらない", 11, "ANALYSIS 03");
  bullets(s, ["ロック開始で視点を急変させない", "対象変更時にも自然に向きを変える", "カメラ位置と回転を別々に滑らかにする"]);
  media(s, "ロック開始 / ターゲット切替GIF");
}
{
  const s = slide("設計③：目標Transformを作り、実カメラを追従させる", 12, "DESIGN 03");
  const xs = [150, 495, 840];
  ["理想カメラ\nTransform", "位置・回転を\n補間", "実際に描画する\nカメラ"].forEach((value, i) => {
    box(s, xs[i], 300, 230, 126, i === 1 ? C.panel2 : C.panel, i === 1 ? C.yellow : C.line);
    text(s, value, xs[i] + 18, 332, 194, 64, 23, C.white, true, "center");
    if (i < 2) arrow(s, xs[i] + 252, 345, 66, 34);
  });
  text(s, "状態が切り替わっても、実カメラは連続して動く。", 180, 506, 900, 32, 24, C.muted, false, "center");
}

// 13 - 20: integrated architecture, results, and conclusion
divider("分析結果からカメラ構造を設計する", "構図・距離・滑らかさを、別の役割として分ける。");
{
  const s = slide("構図には優先順位をつける", 14, "CAMERA DESIGN");
  const items = [["Player基準", "画面上の位置を安定させる", C.blue], ["Enemy構図", "上側へ寄せる", C.red], ["滑らかさ", "状態が変わっても連続させる", C.yellow]];
  items.forEach((item, i) => {
    const x = 130 + i * 350;
    s.shapes.add({ geometry: "ellipse", position: { left: x + 94, top: 248, width: 146, height: 146 }, fill: item[2], line: { style: "solid", fill: item[2], width: 0 } });
    text(s, item[0], x + 14, 295, 306, 34, 24, C.bg, true, "center");
    text(s, item[1], x, 442, 334, 58, 20, C.white, false, "center");
  });
}
{
  const s = slide("全体は4段階のカメラ処理として構成した", 15, "STRUCTURE");
  ["3D Follow\nOrbit Center", "Orbit\nYaw / 見下ろす角度", "構図補正\nZone評価", "最終補間\n実カメラ"].forEach((value, i) => {
    const x = 85 + i * 292;
    box(s, x, 290, 220, 128, i === 2 ? C.panel2 : C.panel, i === 2 ? C.yellow : C.line);
    text(s, value, x + 14, 330, 192, 58, 21, C.white, true, "center");
    if (i < 3) arrow(s, x + 224, 338, 54, 32);
  });
  text(s, "各段階の役割を分けることで、調整箇所を明確にした。", 140, 504, 1000, 32, 24, C.muted, false, "center");
}
{
  const s = slide("3D Followが、Playerを基準にOrbit Centerを作る", 16, "IMPLEMENTATION 01");
  text(s, "Playerの急な移動をそのままカメラへ渡さず、3D空間で滑らかに追従する。", 72, 180, 520, 76, 24);
  dot(s, "Player", 770, 454, C.blue, 68);
  dot(s, "Orbit Center", 902, 414, C.yellow, 68);
  dot(s, "Camera", 1012, 226, C.white, 60);
  line(s, 840, 484, 92, 2, C.yellow);
  line(s, 932, 414, 106, 2, C.line);
  text(s, "SmoothDamp", 770, 536, 270, 28, 18, C.muted, false, "center");
}
{
  const s = slide("Enemy Zoneが、縦構図を調整する", 17, "IMPLEMENTATION 02");
  text(s, "Enemyが上側の範囲から外れた量を、見下ろす角度の補正へ変換する。", 72, 180, 520, 76, 24);
  box(s, 706, 188, 416, 390, "#252525");
  box(s, 756, 230, 316, 168, "#31312A", C.yellow);
  box(s, 804, 270, 220, 88, "#3B3A2C", C.yellow);
  dot(s, "Enemy", 870, 246, C.red, 54);
  text(s, "外れた量", 730, 460, 96, 24, 17, C.muted);
  arrow(s, 818, 456, 58, 30);
  text(s, "見下ろす角度を補正", 888, 460, 180, 24, 18, C.yellow, true);
}
{
  const s = slide("Yawは敵を中央へ戻す方向へ滑らかに追従する", 18, "YAW CONTROL");
  text(s, "敵が横へ移動しても、Orbit Yawを補間して中央側へ収束させる。", 72, 180, 510, 74, 24);
  box(s, 704, 204, 412, 330, "#252525");
  line(s, 910, 230, 2, 250);
  dot(s, "Enemy", 1000, 310, C.red, 54);
  arrow(s, 946, 334, 54, 30);
  text(s, "中央へ\nゆっくり収束", 742, 548, 336, 48, 20, C.yellow, true, "center");
}
{
  const s = slide("実装結果：構図を保ちながら、戦闘状況を追える", 19, "RESULT");
  text(s, "構図・距離・切替の3点を、実機で確認する。", 72, 180, 510, 56, 25);
  bullets(s, ["敵とPlayerを同時に捉える", "遠距離で周囲を見渡せる", "切替時も急なスナップを抑える"], 72, 292);
  media(s, "完成GIF：構図 / 距離 / 切替", 650, 188, 558, 390);
}
{
  const s = slide("まとめ：観察した挙動を、調整可能な構造へ分けた", 20, "CONCLUSION");
  bullets(s, ["Enemyの画面位置をZoneとして定義した", "距離に応じて見下ろす角度を調整した", "最終Transformの補間で状態遷移をつないだ"], 72, 204);
  box(s, 662, 206, 510, 286, "#252525");
  text(s, "今後の課題", 686, 236, 460, 32, 26, C.yellow, true, "center");
  text(s, "壁との衝突\nジャンプ・高低差\n構図が成立しない場合の例外処理", 706, 302, 420, 116, 24, C.white, false, "center");
  text(s, "カメラは、戦いやすさを作るゲームプレイの一部である。", 118, 576, 1038, 34, 24, C.muted, false, "center");
}

await fs.mkdir("C:/Users/kotar/source/repos/CG2/CG2_DirectXGame/output", { recursive: true });
const pptx = await PresentationFile.exportPptx(deck);
await pptx.save(OUT);
for (const [i, s] of deck.slides.items.entries()) {
  const png = await deck.export({ slide: s, format: "png", scale: 1 });
  await fs.writeFile(`${TMP}/slide-${String(i + 1).padStart(2, "0")}.png`, new Uint8Array(await png.arrayBuffer()));
}
