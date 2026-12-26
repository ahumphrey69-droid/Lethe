# Draws the floor pictures into the first two rows of the tile sheet, which were empty. Run: python3 art/floor/put.py (needs cairocffi, Pillow)
import os; from PIL import Image; import draw2
f = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../bin/assets/tiles.png')
t = Image.open(f).convert('L')
for i, k in enumerate(draw2.A): t.paste(draw2.A[k], ((i + 1) % 16 * 128, (i + 1) // 16 * 232)); print(i + 1, k)
t.save(f)
