from PIL import Image, ImageDraw, ImageFont

W, H = 1920, 1080
OUT = r"C:\Users\kotar\source\repos\CG2\CG2_DirectXGame\output\player-3d-follow-explainer.png"

BG = "#12151A"
SURFACE = "#1D222A"
PANEL = "#171B21"
LINE = "#4C5665"
TEXT = "#F4F6F8"
MUTED = "#AEB8C6"
YELLOW = "#FFC933"
BLUE = "#8EC5FF"
PINK = "#F4B7BE"
GHOST = "#4D5868"

font_regular = r"C:\Windows\Fonts\meiryo.ttc"
font_bold = r"C:\Windows\Fonts\meiryob.ttc"

def f(size, bold=False):
    return ImageFont.truetype(font_bold if bold else font_regular, size)

def center(draw, xy, value, font, fill):
    x0, y0, x1, y1 = draw.textbbox((0, 0), value, font=font)
    x, y = xy
    draw.text((x - (x1 - x0) / 2, y - (y1 - y0) / 2), value, font=font, fill=fill)

def rounded(draw, rect, radius, fill, outline=None, width=2):
    draw.rounded_rectangle(rect, radius=radius, fill=fill, outline=outline, width=width)

def arrow(draw, p1, p2, color, width=6, head=18):
    draw.line([p1, p2], fill=color, width=width)
    x1, y1 = p1
    x2, y2 = p2
    dx, dy = x2 - x1, y2 - y1
    length = max((dx * dx + dy * dy) ** 0.5, 1)
    ux, uy = dx / length, dy / length
    px, py = -uy, ux
    base = (x2 - ux * head, y2 - uy * head)
    draw.polygon([p2, (base[0] + px * head * 0.55, base[1] + py * head * 0.55), (base[0] - px * head * 0.55, base[1] - py * head * 0.55)], fill=color)

def person(draw, x, y, color, scale=1.0):
    r = int(28 * scale)
    draw.ellipse((x-r, y-r*2-14*scale, x+r, y-14*scale), fill=color)
    rounded(draw, (x-int(38*scale), y, x+int(38*scale), y+int(72*scale)), int(20*scale), color)
    draw.line((x-int(38*scale), y+int(24*scale), x-int(58*scale), y+int(44*scale)), fill=color, width=int(16*scale))
    draw.line((x+int(38*scale), y+int(24*scale), x+int(58*scale), y+int(44*scale)), fill=color, width=int(16*scale))

def camera(draw, x, y, color, alpha=None):
    rounded(draw, (x-42, y-30, x+28, y+30), 10, color)
    draw.polygon([(x+28, y-20), (x+64, y-36), (x+64, y+36), (x+28, y+20)], fill=color)
    draw.ellipse((x-17, y-13, x+9, y+13), fill=SURFACE)

im = Image.new("RGB", (W, H), BG)
draw = ImageDraw.Draw(im)

# Surface
rounded(draw, (70, 58, 1850, 1020), 30, SURFACE, LINE, 2)
draw.text((130, 115), "Player 3D Follow：位置の追従と画面構図を分ける", font=f(48, True), fill=TEXT)
draw.text((132, 183), "Playerのワールド座標を滑らかに追従するOrbit Centerを作り、その周りでカメラ位置を決める。", font=f(24), fill=MUTED)
draw.line((132, 244, 1788, 244), fill=LINE, width=2)

# Left panel: screen result
draw.text((170, 300), "① 画面上の役割：Playerを下側へ置く", font=f(29, True), fill=TEXT)
draw.text((170, 347), "カメラの向きはPlayer Anchorから決める", font=f(22), fill=MUTED)
rounded(draw, (165, 390, 835, 885), 22, PANEL, LINE, 2)
center(draw, (500, 435), "SCREEN COMPOSITION", f(20, True), MUTED)

# Screen inner frame
rounded(draw, (270, 480, 730, 800), 8, "#101319", "#657080", 2)
draw.line((310, 732, 690, 732), fill=YELLOW, width=3)
for x in range(310, 691, 26):
    draw.line((x, 732, x+12, 732), fill=YELLOW, width=3)
center(draw, (500, 764), "Player Anchor", f(22, True), YELLOW)
person(draw, 500, 621, BLUE, 1.18)
rounded(draw, (566, 570, 702, 614), 22, BLUE)
center(draw, (634, 592), "Player", f(19, True), "#12151A")
center(draw, (500, 844), "画面上のPlayer位置を決める", f(22), MUTED)

# Divider
draw.line((955, 292, 955, 900), fill=LINE, width=2)

# Right panel: 3D follow
draw.text((1020, 300), "② 3D空間の役割：Orbit Centerが追従する", font=f(29, True), fill=TEXT)
draw.text((1020, 347), "Playerが先に移動し、Orbit CenterとCameraが少し遅れて同じ方向へ動く", font=f(22), fill=MUTED)

# ground lines
for y, col in [(794, "#3B4552"), (834, "#303842"), (874, "#29303A")]:
    draw.line((1040, y, 1760, y), fill=col, width=2)

# old center / old camera
draw.ellipse((1175, 694, 1255, 774), fill=GHOST, outline="#8490A0", width=2)
center(draw, (1215, 734), "旧", f(23, True), TEXT)
center(draw, (1215, 818), "前フレームの\nOrbit Center", f(18), MUTED)
camera(draw, 1090, 590, "#7B6870")

# current orbit
draw.ellipse((1170, 555, 1690, 785), outline=BLUE, width=4)
center(draw, (1430, 518), "Orbit：Camera Positionを決める範囲", f(20, True), BLUE)

# Center movement
arrow(draw, (1265, 734), (1370, 734), YELLOW, 6, 20)
center(draw, (1320, 648), "SmoothDamp", f(23, True), YELLOW)
draw.ellipse((1375, 679, 1485, 789), fill=YELLOW)
center(draw, (1430, 734), "Orbit\nCenter", f(18, True), "#12151A")
center(draw, (1430, 830), "Camera Positionの基準点", f(20), MUTED)

# Player ahead / follow slack
for x in range(1500, 1605, 20):
    draw.line((x, 734, x+10, 734), fill="#7B8798", width=3)
arrow(draw, (1602, 734), (1636, 734), BLUE, 4, 15)
center(draw, (1550, 676), "追従のゆとり", f(20), MUTED)
person(draw, 1660, 649, BLUE, 1.05)
rounded(draw, (1556, 844, 1782, 890), 23, BLUE)
center(draw, (1669, 867), "Playerの現在位置", f(19, True), "#12151A")

# current camera and relation to center
camera(draw, 1270, 576, PINK)
rounded(draw, (1042, 500, 1230, 546), 23, PINK)
center(draw, (1136, 523), "Orbit Camera", f(19, True), "#12151A")
arrow(draw, (1310, 613), (1390, 698), PINK, 4, 16)
draw.text((1050, 894), "Camera PositionもOrbit Centerに追従", font=f(20), fill=MUTED)

# Bottom relation
rounded(draw, (1110, 925, 1750, 978), 26, "#262D37")
center(draw, (1430, 951), "3D Follow＝位置の追従　／　Player Anchor＝画面上の配置", f(22, True), TEXT)

im.save(OUT, quality=96)
