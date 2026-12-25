import re,sys
k,w,h,s,out=sys.argv[1:6]
src=open('/home/claude/doll/render2.py').read().replace("bpy.ops.render.render(write_still=True)","")
sys.argv=['x',out,w,h,s,'gothic','mask',f'wep{k}']; exec(src)
for o in bpy.data.objects:
    if o.type in('MESH','CURVE') and not o.hide_render and not o.get('weapon'): o.is_holdout=True
bpy.ops.render.render(write_still=True)
