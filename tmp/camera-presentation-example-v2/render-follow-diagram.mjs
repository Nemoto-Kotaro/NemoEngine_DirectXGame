import fs from "node:fs/promises";
import { Presentation } from "@oai/artifact-tool";

const svgPath = "C:/Users/kotar/source/repos/CG2/CG2_DirectXGame/output/player-3d-follow-explainer.svg";
const pngPath = "C:/Users/kotar/source/repos/CG2/CG2_DirectXGame/output/player-3d-follow-explainer.png";
const svg = await fs.readFile(svgPath);
const deck = Presentation.create({ slideSize: { width: 1920, height: 1080 } });
const slide = deck.slides.add();
slide.images.add({
  blob: svg.buffer.slice(svg.byteOffset, svg.byteOffset + svg.byteLength),
  contentType: "image/svg+xml",
  alt: "Player 3D Follow diagram",
  fit: "contain",
  position: { left: 0, top: 0, width: 1920, height: 1080 },
});
const png = await deck.export({ slide, format: "png", scale: 1 });
await fs.writeFile(pngPath, new Uint8Array(await png.arrayBuffer()));
