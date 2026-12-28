import bpy, sys, math
args=sys.argv[sys.argv.index("--")+1:]
outdir=args[0]; letters=args[1].split(","); fontpath=args[2]; size=int(args[3]); samples=int(args[4])
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
sc.render.engine='CYCLES'; sc.cycles.device='CPU'; sc.cycles.samples=samples; sc.cycles.use_denoising=True
sc.render.film_transparent=True
sc.render.resolution_x=size; sc.render.resolution_y=size
sc.render.image_settings.file_format='PNG'; sc.render.image_settings.color_mode='RGBA'
sc.view_settings.view_transform='Standard'
font=bpy.data.fonts.load(fontpath)
# rank ->  base color, metallic, roughness, bump strength, rim light energy, exposure, key light rate
#SS only gets gold. Lower ranks get plainer, rougher metal so they don't look like a reward.
RANK={
 "SS":((1.00,0.72,0.30),1.0,0.18,0.0,700,0.15,1.0),
 "S": ((0.90,0.91,0.95),1.0,0.22,0.0,300,-0.05,0.9),
 "A": ((0.72,0.42,0.26),1.0,0.32,0.0,150,-0.15,0.75),
 "B": ((0.36,0.37,0.40),1.0,0.45,0.05,60,-0.4,0.5),
 "C": ((0.20,0.19,0.19),0.9,0.58,0.25,20,-0.6,0.4),
 "D": ((0.12,0.085,0.065),0.7,0.75,0.55,0,-0.8,0.35),
}
def make_mat(name,col,metal,rough,bump):
    m=bpy.data.materials.new(name); m.use_nodes=True
    n=m.node_tree.nodes; l=m.node_tree.links
    b=n["Principled BSDF"]
    b.inputs["Base Color"].default_value=(*col,1)
    b.inputs["Metallic"].default_value=metal
    b.inputs["Roughness"].default_value=rough
    if bump>0:
        #worn surface: noise for bumps and darker patches
        nz=n.new("ShaderNodeTexNoise"); nz.inputs["Scale"].default_value=18.0; nz.inputs["Detail"].default_value=8.0
        bp=n.new("ShaderNodeBump"); bp.inputs["Strength"].default_value=bump
        l.new(nz.outputs["Fac"],bp.inputs["Height"]); l.new(bp.outputs["Normal"],b.inputs["Normal"])
        mix=n.new("ShaderNodeMix"); mix.data_type='RGBA'
        mix.inputs["Factor"].default_value=bump
        mix.inputs["A"].default_value=(*col,1); mix.inputs["B"].default_value=(col[0]*0.45,col[1]*0.40,col[2]*0.38,1)
        mr=n.new("ShaderNodeMapRange"); l.new(nz.outputs["Fac"],mr.inputs["Value"])
        mr.inputs["From Min"].default_value=0.45; mr.inputs["From Max"].default_value=0.65
        mul=n.new("ShaderNodeMath"); mul.operation='MULTIPLY'; mul.inputs[1].default_value=bump
        l.new(mr.outputs["Result"],mul.inputs[0]); l.new(mul.outputs[0],mix.inputs["Factor"])
        l.new(mix.outputs["Result"],b.inputs["Base Color"])
    return m
# world: dark with bright horizontal band for reflections
w=bpy.data.worlds.new("W"); sc.world=w; w.use_nodes=True
nt=w.node_tree; bg=nt.nodes["Background"]
tc=nt.nodes.new("ShaderNodeTexCoord"); sep=nt.nodes.new("ShaderNodeSeparateXYZ")
ramp=nt.nodes.new("ShaderNodeValToRGB")
nt.links.new(tc.outputs["Generated"],sep.inputs[0])
nt.links.new(sep.outputs["Z"],ramp.inputs[0])
cr=ramp.color_ramp
cr.elements[0].position=0.0; cr.elements[0].color=(0.02,0.015,0.03,1)
cr.elements[1].position=1.0; cr.elements[1].color=(0.05,0.04,0.06,1)
e=cr.elements.new(0.52); e.color=(1.6,1.4,1.2,1)
e=cr.elements.new(0.58); e.color=(0.08,0.06,0.10,1)
e=cr.elements.new(0.70); e.color=(0.9,0.8,0.7,1)
nt.links.new(ramp.outputs["Color"],bg.inputs["Color"])
bg.inputs["Strength"].default_value=1.0
# lights
keys=[]
def area(loc,rot,energy,sz,col=(1,1,1)):
    d=bpy.data.lights.new("A","AREA"); d.energy=energy; d.size=sz; d.color=col
    o=bpy.data.objects.new("A",d); sc.collection.objects.link(o); o.location=loc; o.rotation_euler=rot
    keys.append((d,energy))
area((-3,-4,4),(math.radians(50),0,math.radians(-35)),900,3)
area((4,-2,1),(math.radians(80),0,math.radians(60)),500,2,(1.0,0.85,0.7))
d=bpy.data.lights.new("Rim","AREA"); d.size=3; d.color=(0.7,0.55,1.0)  # rim, witch purple
rim=bpy.data.objects.new("Rim",d); sc.collection.objects.link(rim); rim.location=(0,3,3); rim.rotation_euler=(math.radians(-45),0,0)
# camera
cam=bpy.data.cameras.new("C"); cam.lens=85
co=bpy.data.objects.new("C",cam); sc.collection.objects.link(co); sc.camera=co
co.location=(0.9,-11,1.2)
co.rotation_euler=(math.radians(84),0,math.radians(4.5))
for L in letters:
    for o in [o for o in sc.objects if o.type=='FONT']: bpy.data.objects.remove(o)
    cu=bpy.data.curves.new("T","FONT"); cu.body=L; cu.font=font
    cu.align_x='CENTER'; cu.align_y='CENTER'
    cu.size=1.0
    t=bpy.data.objects.new("T",cu); sc.collection.objects.link(t)
    col,metal,rough,bump,rimE,expo,keyRate=RANK[L]
    for d,e0 in keys: d.energy=e0*keyRate
    t.data.materials.append(make_mat("M_"+L,col,metal,rough,bump))
    rim.data.energy=rimE; sc.view_settings.exposure=expo
    t.rotation_euler=(math.radians(90),math.radians(-6),math.radians(-14))
    bpy.context.view_layer.update()
    dims=t.dimensions; m=max(dims.x,dims.y)
    target=3.3 if len(L)==1 else 3.5
    k=target/m
    cu.size=k; cu.extrude=0.09*k*0.5; cu.bevel_depth=0.022*k*0.5; cu.bevel_resolution=1
    bpy.context.view_layer.update()
    sc.render.filepath=f"{outdir}/Rank_{L}.png"
    bpy.ops.render.render(write_still=True)
print("DONE")
