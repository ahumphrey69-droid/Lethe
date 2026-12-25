import bpy, addon_utils, importlib, math, sys, logging
from mathutils import Matrix, Vector
addon_utils.enable("bl_ext.user_default.mpfb", default_set=True)
P="bl_ext.user_default.mpfb.services."
HS=importlib.import_module(P+"humanservice").HumanService
bpy.ops.wm.read_factory_settings(use_empty=True); addon_utils.enable("bl_ext.user_default.mpfb", default_set=True)
macro={'gender':1.0,'age':0.62,'muscle':0.72,'weight':0.5,'proportions':0.72,'height':0.62,'cupsize':0.5,'firmness':0.5,'race':{'asian':0.0,'caucasian':0.85,'african':0.15}}
H=HS.create_human(macro_detail_dict=macro)
rig=HS.add_builtin_rig(H,"default")
if rig is None or rig.type!='ARMATURE': rig=[o for o in bpy.data.objects if o.type=='ARMATURE'][0]
bpy.context.view_layer.objects.active=rig
def upd(): bpy.context.view_layer.update()
def rot(bone,axis,deg):
    pb=rig.pose.bones[bone]; upd(); m=pb.matrix.copy(); h=m.to_translation()
    pb.matrix=Matrix.Translation(h)@Matrix.Rotation(math.radians(deg),4,axis)@Matrix.Translation(-h)@m; upd()
def curl(side,degs,thumb):
    # bend the fingers about the line of the knuckles
    k=[rig.pose.bones[f'finger{i}-1.{side}'].head for i in (2,5)]; ax=(k[1]-k[0]).normalized()
    if side=='R': ax=-ax
    for f in (2,3,4,5):
        for j,d in enumerate(degs,1): rot(f'finger{f}-{j}.{side}',ax,d)
    for j in (1,2,3): rot(f'finger1-{j}.{side}',Vector((0,0,1)) if side=='L' else Vector((0,0,-1)),thumb)
if __name__=='__main__':
    print([b.name for b in rig.data.bones if not any(t in b.name for t in('toe','finger','oris','orbi','lev','temp','risor','special','tongue'))])
    for n in ('upperarm01.L','lowerarm01.L','wrist.L','finger2-1.L','finger5-1.L','upperleg01.L','head','neck01','foot.L'): b=rig.data.bones[n]; print(n,[round(v,2) for v in b.head_local],[round(v,2) for v in b.tail_local])
    print([ (m.name,m.type) for m in H.modifiers], list(H.dimensions))
