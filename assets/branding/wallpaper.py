from PIL import Image, ImageDraw, ImageFont
from pathlib import Path

ROOT = Path(__file__).resolve().parent

W, H = 1920, 1080

wallpaper = Image.new("RGB", (W, H), "#080f1c")
draw = ImageDraw.Draw(wallpaper)

# Subtle background grid
for x in range(0, W, 100):
    draw.line((x, 0, x, H), fill="#13202c")

for y in range(0, H, 100):
    draw.line((0, y, W, y), fill="#13202c")

# Existing AxiomOS logo
logo = Image.open(ROOT / "axiomos-logo.png").convert("RGBA")

logo = logo.resize((260, 260), Image.LANCZOS)

wallpaper.paste(logo, (830, 320), logo)

# AxiomOS branding
font = ImageFont.truetype(
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    82
)

draw.text(
    (960, 650),
    "AxiomOS",
    font=font,
    fill="#f1f5f9",
    anchor="mm"
)

wallpaper.save(ROOT / "axiomos-wallpaper.png")

print("SUCCESS: AxiomOS wallpaper generated.")
