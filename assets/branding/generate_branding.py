from PIL import Image, ImageDraw, ImageFont
from pathlib import Path
import math

ROOT = Path(__file__).resolve().parent

TEAL = (45, 212, 191)
WHITE = (241, 245, 249)

FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"


def draw_logo(draw, cx, cy, size):
    def point(x, y):
        return (
            int(cx + x * size),
            int(cy + y * size)
        )

    draw.polygon([
        point(-0.50, 0.45),
        point(0, -0.50),
        point(0.50, 0.45),
        point(0.26, 0.45),
        point(0, -0.08),
        point(-0.26, 0.45)
    ], fill=TEAL)

    draw.polygon([
        point(-0.14, 0.27),
        point(0.14, 0.27),
        point(0.24, 0.45),
        point(-0.24, 0.45)
    ], fill=WHITE)


# Transparent logo
logo = Image.new("RGBA", (512, 512), (0, 0, 0, 0))
draw_logo(ImageDraw.Draw(logo), 256, 256, 400)

logo.save(ROOT / "axiomos-logo.png")


# High-resolution wallpaper
W, H = 1920, 1080

wallpaper = Image.new("RGB", (W, H))
pixels = wallpaper.load()

for y in range(H):
    for x in range(W):
        distance = math.sqrt(
            ((x - W / 2) / (W / 2)) ** 2 +
            ((y - H / 2) / (H / 2)) ** 2
        )

        glow = max(0, 1 - distance)

        pixels[x, y] = (
            int(8 + 12 * glow),
            int(15 + 30 * glow),
            int(28 + 29 * glow)
        )

draw = ImageDraw.Draw(wallpaper)

# Subtle background grid
for x in range(0, W, 100):
    draw.line((x, 0, x, H), fill=(19, 32, 44))

for y in range(0, H, 100):
    draw.line((0, y, W, y), fill=(19, 32, 44))

# Central logo
draw_logo(draw, W // 2, 465, 230)

# Operating system name
font = ImageFont.truetype(FONT, 82)

draw.text(
    (W // 2, 665),
    "AxiomOS",
    font=font,
    fill=WHITE,
    anchor="mm"
)

wallpaper.save(ROOT / "axiomos-wallpaper.png")

print("===== AXIOMOS BRANDING =====")
print("Logo: 512 x 512 PNG")
print("Wallpaper: 1920 x 1080 PNG")
print("SUCCESS: Branding assets generated.")
