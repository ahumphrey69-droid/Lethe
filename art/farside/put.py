# Draws the far side into rows 24 to 28 of the tile sheet, and says what is where. Run: python3 art/farside/put.py (needs cairocffi, numpy, Pillow)
import os, sys
os.chdir(os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
f = '../../bin/assets/tiles.png'
full = Image.open(f).convert('L'); base = full.crop((0, 0, 2048, 5568))
import ground, farm, bones, beasts
G, F, B = ground.G, farm.F, beasts.B
ORDER = [('SHINGLE', G['shingle']), ('LETHE', G['water']), ('SLEEPER', G['drowned']), ('ASPHODEL', G['asphodel']), ('MIRE', G['mire']), ('ICE', G['ice']), ('WAIL', G['wail']), ('ASH', G['ash']),
 ('PRINTS', G['prints']), ('COLDFIRE', G['cold']), ('STYX', G['still']), ('SPONGE', G['sponge']), ('BREATH', G['breath']), ('ROOTWALL', G['roots']), ('ICEWALL', G['icewall']), ('BASALT', G['basalt']),
 ('SKULLWALL', G['skulls']), ('RIBWALL', G['ribs']), ('BANKWALL', G['bankwall']), ('POPLAR', G['poplar']), ('WELL', G['well']), ('SPRING', G['spring']), ('JETTY', G['jetty']), ('STONES', G['stones']),
 ('GRASSY', F['grass0']), ('DAISY', F['daisies']), ('HAYFIELD', F['hay']), ('MOWN', F['mown']), ('PATH', F['path']), ('PLANK', F['plank']), ('HOUSEWALL', F['wall']), ('WINDOW', F['window']),
 ('HOUSEDOOR', F['door']), ('FENCE', F['fence']), ('GATE', F['gate']), ('APPLE', F['apple']), ('SWING', F['swing']), ('WASHING', F['wash']), ('WELLHOUSE', F['wellhouse']), ('TABLE', F['table']),
 ('HEARTH', F['hearth']), ('BED', F['bed']), ('COT', F['cot']), ('HORSE', F['horse']), ('HEN', F['hen']), ('GOAT', F['goat']), ('CAT', F['cat']), ('DOG', F['dog']),
 ('BHEN', F['bhen']), ('BGOAT', F['bgoat']), ('BCAT', F['bcat']), ('BDOG', F['bdog']), ('RUIN', F['ruin']), ('RAGS', F['rags']), ('HAND', F['hand']), ('SHADE', B['shade']),
 ('EIDOLON', B['eidolon']), ('KER', B['ker']), ('EURYNOMOS', B['eurynomos']), ('EMPUSA', B['empusa']), ('LAMPAD', B['lampad']), ('PHOBETOR', B['phobetor']), ('ERINYES', B['erinyes']), ('CERBERUS', B['cerberus']),
 ('HECATON', B['hecatoncheir']), ('THANATOS', B['thanatos']), ('CHARON', B['charon']), ('WIFE', F['wife']), ('CHILD', F['child']), ('MOWER', F['mower']),
 ('SHINGLE2', G['shingle1']), ('SHINGLE3', G['shingle2']), ('ASH2', G['ash1']), ('ASH3', G['ash2']), ('GRASSY2', F['grass1']), ('GRASSY3', F['grass2']), ('BANKWALL2', G['bankwall1'])]
if __name__ == '__main__':
    out = Image.new('L', (2048, 29 * 232)); out.paste(base, (0, 0))
    for i, (n, im) in enumerate(ORDER): out.paste(im, (i % 16 * 128, (24 + i // 16) * 232))
    out.save(f); print(len(ORDER), out.size)
    print(', '.join('G_F_' + n for n, _ in ORDER))
