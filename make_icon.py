from PIL import Image, ImageDraw

S = 256
img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
d = ImageDraw.Draw(img)

# Blue -> teal vertical gradient
for y in range(S):
    t = y / (S - 1)
    r = int(13 + (0 - 13) * t)
    g = int(110 + (180 - 110) * t)
    b = int(253 + (216 - 253) * t)
    d.line([(0, y), (S, y)], fill=(r, g, b, 255))

# Rounded-square mask
mask = Image.new("L", (S, S), 0)
md = ImageDraw.Draw(mask)
md.rounded_rectangle((8, 8, S - 9, S - 9), radius=52, fill=255)
img.putalpha(mask)

# White "V"
d = ImageDraw.Draw(img)
d.line([(70, 58), (128, 198), (186, 58)], fill=(255, 255, 255, 255), width=30, joint="curve")
d.ellipse((198, 50, 214, 66), fill=(255, 255, 255, 230))

img.save("Vaibo.ico", sizes=[(s, s) for s in (16, 24, 32, 48, 64, 128, 256)])
print("Vaibo.ico generated")
