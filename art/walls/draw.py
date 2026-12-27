# Draws the dungeon wall into bin/assets/tiles.png: four pictures of its face, and its top.
# White is the wall's own dark color, black lets all of the lit color through; everything here is in between.
import random
from PIL import Image, ImageDraw
W, H, S = 512, 928, 4 * 128 / 52
CAP, MORTAR, LOW, HIGH, TOP, LIP = int(H * .42), 50, 94, 134, 38, 108
def face(n):
    rng = random.Random(n * 31 + 9); im = Image.new('L', (W, H), MORTAR); d = ImageDraw.Draw(im)
    d.rectangle((0, 0, W, CAP), fill=TOP); d.rectangle((0, CAP - S, W, CAP), fill=LIP); h = (H - CAP) / 3
    for r, starts in enumerate([[.1, .6], [.35, .85], [.1, .6]]):
        for at in starts:
            across = at + .5 > 1            # shared with the next square, whichever picture that has
            v = LOW + 8 if across else rng.randrange(HIGH - 14, HIGH + 1) if rng.random() < .5 else rng.randrange(LOW, LOW + 16)
            a, b, y = at * W + 1.1 * S, (at + .5) * W - 1.1 * S, CAP + r * h + 1.2 * S
            for o in (-W, 0): d.rounded_rectangle((a + o, y, b + o, y + h - 2.2 * S), 1.5 * S, fill=v)
    return im
sheet = Image.open('bin/assets/tiles.png'); info = sheet.info
def put(n, im): sheet.paste(im.resize((128, 232), Image.LANCZOS).point(lambda v: 255 - v), (n % 16 * 128, n // 16 * 232))
for i, n in enumerate((258, 461, 462, 463)): put(n, face(i))
put(337, Image.new('L', (W, H), TOP))
granite = 356; x, y = granite % 16 * 128, granite // 16 * 232
sheet.paste(255 - TOP, (x, y, x + 128, y + 112))
sheet.save('bin/assets/tiles.png')
