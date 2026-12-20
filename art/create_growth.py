import bpy, math, random, sys, os, json
from math import sin, cos, pi, tau, sqrt
from mathutils import Vector
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
out=os.path.dirname(os.path.abspath(__file__))
growth=os.path.join(out,"growth")
rear=[]; core=[]
def parent(obj,root,group):
    obj.parent=root; group.append(obj); return obj
def empty(name):
    o=bpy.data.objects.new(name,None); sc.collection.objects.link(o); return o
def mat(name,color,rough=.35,emit=0,metal=0):
    m=bpy.data.materials.new(name);m.diffuse_color=(*color,1);m.use_nodes=True
    p=m.node_tree.nodes.get("Principled BSDF")
    p.inputs["Base Color"].default_value=(*color,1)
    p.inputs["Roughness"].default_value=rough;p.inputs["Metallic"].default_value=metal
    p.inputs["Emission Color"].default_value=(*color,1);p.inputs["Emission Strength"].default_value=emit
    return m
def fresnel_skin():
    m=bpy.data.materials.new("Agar membrane // transparent center, turquoise lip");m.use_nodes=True
    n=m.node_tree.nodes;l=m.node_tree.links;p=n.get("Principled BSDF");o=n.get("Material Output")
    p.inputs["Base Color"].default_value=(.009,.24,.081,1)
    p.inputs["Roughness"].default_value=.22
    p.inputs["Coat Weight"].default_value=.62
    p.inputs["Emission Color"].default_value=(.013,.50,.19,1)
    p.inputs["Emission Strength"].default_value=.24
    tr=n.new("ShaderNodeBsdfTransparent"); mix=n.new("ShaderNodeMixShader")
    lw=n.new("ShaderNodeLayerWeight");r=n.new("ShaderNodeMapRange")
    r.inputs["From Min"].default_value=.25;r.inputs["From Max"].default_value=1
    r.inputs["To Min"].default_value=.075;r.inputs["To Max"].default_value=.8
    l.new(lw.outputs["Facing"],r.inputs["Value"]);l.new(r.outputs[0],mix.inputs[0])
    l.new(tr.outputs[0],mix.inputs[1]);l.new(p.outputs[0],mix.inputs[2]);l.new(mix.outputs[0],o.inputs[0])
    return m
def mesh(name,verts,faces,materials):
    m=bpy.data.meshes.new(name);m.from_pydata(verts,[],faces);m.update()
    o=bpy.data.objects.new(name,m);sc.collection.objects.link(o)
    for v in materials:m.materials.append(v)
    for p in m.polygons:p.use_smooth=True
    return o
def tube(name,points,radii,mats,rings=8, selector=None):
    verts=[];f=[]
    for i,(p,r) in enumerate(zip(points,radii)):
        p=Vector(p);d=Vector(points[min(i+1,len(points)-1)])-Vector(points[max(i-1,0)])
        t=d.normalized(); z=Vector((0,0,1)); aa=t.cross(z)
        if aa.length<.01: aa=t.cross(Vector((1,0,0)))
        aa.normalize();bb=t.cross(aa)
        for j in range(rings):
            ang=tau*j/rings;verts.append(p+r*(aa*cos(ang)+bb*sin(ang)))
    for i in range(len(points)-1):
        for j in range(rings): f.append((i*rings+j,i*rings+(j+1)%rings,(i+1)*rings+(j+1)%rings,(i+1)*rings+j))
    f.append(tuple(reversed(range(rings)))); f.append(tuple((len(points)-1)*rings+j for j in range(rings)))
    o=mesh(name,verts,f,mats)
    if selector:
        for k,p in enumerate(o.data.polygons):p.material_index=selector(min(k//rings,len(points)-1))
    return o
def globe(name, loc, scale, materials, modifier=None, sides=64, rings=38):
    # Closed quads with two real pole caps, no overlapping UV seam.
    verts=[(0,0,1)]
    for i in range(1,rings):
        q=pi*i/rings
        for j in range(sides):
            a=tau*j/sides
            x,y,z=sin(q)*cos(a),sin(q)*sin(a),cos(q)
            r=modifier(q,a,x,y,z) if modifier else 1
            verts.append((r*x,r*y,r*z))
    verts.append((0,0,-1))
    faces=[]
    for j in range(sides):faces.append((0,1+j,1+(j+1)%sides))
    for i in range(rings-2):
        k=1+i*sides
        for j in range(sides):faces.append((k+j,k+sides+j,k+sides+(j+1)%sides,k+(j+1)%sides))
    k=1+(rings-2)*sides
    for j in range(sides):faces.append((k+j,len(verts)-1,k+(j+1)%sides))
    ob=mesh(name,verts,faces,materials);ob.location=loc;ob.scale=scale
    return ob
husk=empty("01 // pulsing jelly sac")
fangroot=empty("02 // radial fang crown") 
cellroot=empty("03 // primordial seed")
sac=fresnel_skin()
rib=mat("Green opal // elastic sac ribs",(.018,.30,.083),.23,.18)
rim=mat("Glass scar // lime edge",(.21,.69,.19),.23,.29)
fangbone=mat("Fang // warm keratin",(.81,.91,.47),.25,.08)
fanggum=mat("Fang // emerald anchor",(.035,.31,.098),.28,.14)
fangtip=mat("Fang // milk glass point",(.91,.96,.73),.27,.09)
seedmat=mat("Nucleus // green obsidian",(.022,.16,.055),.27,.12)
pulse=mat("Nucleus // viridian seam",(.14,.75,.17),.27,.4)
scar=mat("Nerve // copper green",(.075,.37,.114),.31,.24)
blush=mat("Cortex // coral tissue",(.64,.114,.057),.39,.17)
orange=mat("Cortex // amber tissue",(.84,.255,.064),.35,.18)
peach=mat("Cortex // salmon tissue",(.72,.132,.139),.39,.14)
pink=mat("Cortex // magenta rust tissue",(.57,.062,.132),.42,.12)
dark=mat("Cortex // deep sulcus",(.082,.011,.015),.48,.04)
for material in [blush,orange,peach,pink]:
    p=material.node_tree.nodes.get("Principled BSDF");p.inputs["Subsurface Weight"].default_value=.16
    p.inputs["Coat Weight"].default_value=.2
parent(globe("Bell // scalloped jellyfish envelope",(0,0,0),(1.055,1.0,.49),[sac],lambda q,a,*_:1+sin(q)**2*(.040*sin(7*a+.2)+.033*cos(4*a+q*2))),husk,rear)
for layer,(lrad,z,bevel) in enumerate([(1.04,.012,.023),(.963,-.08,.011)]):
    pts=[]
    for j in range(97):
        a=tau*j/96; r=lrad*(1+.039*sin(7*a+.2)+.029*cos(4*a+.3))
        pts.append((r*cos(a),r*.945*sin(a),z+.041*cos(3*a)))
    parent(tube("Alternating bell hem "+str(layer),pts,[bevel*(.66+.34*cos(tau*i/96+.6)**2) for i in range(97)],[rim if not layer else rib]),husk,rear)
for j in range(8):
    th=tau*j/8+.39
    pts=[((.56+.44*t)*cos(th+.14*sin(pi*t+j)),(.56+.44*t)*.935*sin(th+.14*sin(pi*t+j)),.16*sin(pi*t)+.012) for t in [i/20 for i in range(21)]]
    parent(tube("Radial umbrella strut %02d"%j,pts,[.006+.008*sin(pi*i/20) for i in range(21)],[rib],6),husk,rear)
fangs=[]
for j in range(12):
    a=tau*j/12+.10+.035*sin(j*8)
    dr=Vector((cos(a),sin(a),0)); side=Vector((-sin(a),cos(a),0));base=dr*(.83+.032*sin(j*3.1))+Vector((0,0,.04-.10*cos(j*2)))
    root=empty("Fang hinge %02d"%j);root.parent=fangroot;root.location=base;fangs.append(root)
    length=[.655,.43,.58,.51,.65,.41,.64,.47,.63,.42,.63,.49][j]
    curl=(.16+.08*sin(j*1.7))*(1 if j%3!=1 else -1)
    pts=[];radii=[]
    for i in range(31):
        t=i/30; p=dr*(length*t)+side*(curl*t**1.65)+Vector((0,0,.20*sin(pi*t*.85)+.12*t*(j%2)))
        pts.append(p);radii.append(.098*(1-t)**.82*(.75+.4*sin(pi*(t+.07)))+.002)
    parent(tube("Fang %02d // ivory hooked growth"%j,pts,radii,[fanggum,fangbone,fangtip],12,lambda i:0 if i<6 else (1 if i<24 else 2)),root,rear)
    parent(globe("Fang root sac %02d"%j,(0,0,0),(.122,.092,.079),[fanggum],None,24,14),root,rear)
# Seed opaque in every pose: covers the root origin in front of the ink.
parent(globe("Opaque germinal core",(0,0,.42),(.37,.338,.25),[seedmat],lambda q,a,*_:1+.06*sin(4*a+3*q)*sin(q)**2),cellroot,core)
for jj in range(3):
    pts=[]
    for i in range(33):
        t=i/32; a=(jj*.66-.37)+tau*.77*t
        r=.29+.016*sin(6*a)
        pts.append((r*cos(a),r*.91*sin(a),.545+.069*sin(pi*t)+jj*.006))
    parent(tube("Seed tectonic suture %d"%jj,pts,[.009+.013*sin(pi*i/32) for i in range(33)],[pulse],7),cellroot,core)
brains=[]
for j,(xx,yy,tilt,material) in enumerate([(-.43,.36,-.30,blush),(.43,.37,.39,orange),(-.422,-.357,.26,peach),(.415,-.36,-.36,pink)]):
    root=empty("Cortex %d emergence and division"%(j+1));brains.append((root,xx,yy,tilt))
    def phase(q,a,j=j):
        return (q*(16.1+j*.65)+2.4*sin(2.1*a+j*.7)+1.55*cos(4.2*a-q*3)+.82*sin(7*a+q*3.2))
    def sculpt(q,a,x,y,z):
        u=phase(q,a)
        return 1+.078*cos(u)+.036*cos(u*2)+.069*sin(3*a+q*4)*sin(q)**2
    b=parent(globe("Brain %d // folded cortex"%(j+1),(0,0,.38),(.292,.273,.24),[material,dark],sculpt,96,72),root,core)
    sides=96
    for k,p in enumerate(b.data.polygons):
        if sides<=k<len(b.data.polygons)-sides:
            ii,jj=divmod(k-sides,sides)
            q=pi*(ii+1.5)/72; a=tau*(jj+.5)/sides
            if cos(phase(q,a))<-.74:p.material_index=1
    path=[(0,0,.29)]+[(xx*t,yy*t,.29+.035*sin(pi*t)) for t in [i/12 for i in range(1,13)]]
    parent(tube("Intrinsic nerve braid %d"%(j+1),path,[.033-.013*i/12 for i in range(13)],[scar],8),husk,rear)
def ease(a,b,x):
    t=max(0,min(1,(x-a)/(b-a)));return t*t*(3-2*t)
def key(o,f):
    for p in ("location","scale","rotation_euler"):o.keyframe_insert(data_path=p,frame=f)
for i in range(21):
    f=i+1
    g=i/16 if i<17 else 0
    if i>16: puff=[-.08,.10,-.042,.038][i-17]
    else: puff=0
    g2=ease(0,.92,g); gs=ease(.04,.65,g)
    husk.scale=((.46+.54*g2)*(1+puff),(.40+.60*g2)*(1+puff*.86),.66+.34*g)
    husk.rotation_euler.z=.13*(1-g)
    fangroot.scale=(.43+.57*g2,.41+.59*g2,.75+.25*g)
    fangroot.rotation_euler.z=.13*(1-g)
    cellroot.scale=((.80+.31*g2)*(1+puff),(.80+.26*g2)*(1+puff),.88+.20*g)
    cellroot.rotation_euler.z=.26*g+puff*2
    for o in (husk,fangroot,cellroot):key(o,f)
    for j,h in enumerate(fangs):
        visible=max(.001,ease(.12+(j%4)*.064,.70+(j%3)*.12,g))
        h.scale=(visible,visible,visible)
        h.rotation_euler.z=(1-visible)*(.38 if j%2 else -.43)
        key(h,f)
    for j,(o,xx,yy,tilt) in enumerate(brains):
        onset=[.07,.16,.25,.33][j]
        div=ease(onset,.86+.02*(j%3),g)
        reveal=max(.001,ease(onset-.035,onset+.42,g))
        o.location=(xx*(.11+.89*div),yy*(.11+.89*div),-.13*(1-div))
        o.scale=(reveal*(.77+.23*div),reveal*(.68+.32*div),reveal)
        o.rotation_euler.z=tilt+(1-div)*.46*(-1 if j%2 else 1)
        o.rotation_euler.x=.05*(-1 if j%2 else 1);key(o,f)
# Fixed 240px appliance framing. x=120, y=123 for world origin.
camd=bpy.data.cameras.new("UI Orthographic");cam=bpy.data.objects.new("UI Orthographic",camd);sc.collection.objects.link(cam)
cam.location=(0,.09,7);camd.type="ORTHO";camd.ortho_scale=7.2;sc.camera=cam
sc.world=bpy.data.worlds.new("Lab ambient");sc.world.use_nodes=True
sc.world.node_tree.nodes.get("Background").inputs[0].default_value=(.105,.152,.116,1)
sc.world.node_tree.nodes.get("Background").inputs[1].default_value=.36
def light(name,xyz,energy,color,size):
    d=bpy.data.lights.new(name,"AREA");d.energy=energy;d.color=color;d.shape="DISK";d.size=size
    o=bpy.data.objects.new(name,d);sc.collection.objects.link(o);o.location=xyz
    o.rotation_euler=(-o.location).to_track_quat("-Z","Y").to_euler()
light("Lab key // milk",(2.6,3.6,4.8),390,(.91,1,.81),3.0)
light("Lab side // cyan",(-3,.30,2.8),260,(.20,.86,1),2.1)
light("Lab lower // slime",(1.4,-3.0,1.5),145,(.52,1,.25),2.0)
sc.render.engine="CYCLES";sc.cycles.device="CPU";sc.cycles.samples=12
sc.cycles.use_denoising=True;sc.cycles.transparent_max_bounces=12
sc.render.threads_mode="FIXED";sc.render.threads=8
sc.render.film_transparent=True
sc.render.resolution_x=sc.render.resolution_y=240;sc.render.resolution_percentage=100
sc.render.image_settings.file_format="PNG";sc.render.image_settings.color_mode="RGBA";sc.render.image_settings.color_depth="8"
sc.view_settings.view_transform="AgX";sc.render.fps=24;sc.frame_start=1;sc.frame_end=21
def render(i,name):
    sc.frame_set(i+1);sc.render.filepath=name;bpy.ops.render.render(write_still=True)
def switch(mode):
    for o in rear:o.hide_render=mode=="front"
    for o in core:o.hide_render=mode=="back"
sc.frame_set(17)
for area in bpy.context.screen.areas:
    if area.type=="VIEW_3D": area.spaces.active.region_3d.view_perspective="CAMERA"
switch("both")
sc.render.filepath="//growth/"
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out,"GENO-1 Symbiote Growth.blend"))
for i in [16,0,8]:
    render(i,os.path.join(out,"Composite_%02d.png"%i))
for mode,name in [("back","bud"),("front","core")]:
    switch(mode)
    for i in range(21):render(i,os.path.join(growth,"%s_%02d.png"%(name,i)))

