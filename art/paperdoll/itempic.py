import sys
k=sys.argv[1]
src=open('/home/claude/doll/render2.py').read().replace("bpy.ops.render.render(write_still=True)","")
sys.argv=['x',f'/home/claude/doll/f/iw{k}.png',*(('1152','1664') if k in('0','12','14') else ('576','832')),'40','gothic','mask',f'wep{k}']; exec(src)
for o in bpy.data.objects:
    if o.type in('MESH','CURVE') and not o.get('weapon'): o.hide_render=True
area((-.9,-2.4,1.3),(-.25,0,.8),30,(1,.8,.62),1.2)
bpy.ops.render.render(write_still=True)
