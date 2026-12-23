# blender -b -P animacoes/gera.py -- corpo.bin [--blend x.blend] [--dados src/clipes.inc] [--folha saida.png i n]
import sys, os; D = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, D)
import rig, movimentos as M, bpy, math, numpy as np
from mathutils import Vector
A = sys.argv[sys.argv.index('--')+1:]; ob = rig.build(A[0]); PB = ob.pose.bones; sc = bpy.context.scene; sc.render.fps = 30; r = math.radians
LAG = dict(pel=0,pr=0,ch=.015,hd=-.02,cl=.02,cr=.02,hl=.035,hr=.035,el=.03,er=.03,wl=.06,wr=.06,fl=0,fr=0)   # o movimento nasce no quadril e chega por último nos dedos
def put(k, f):
    def loc(b, v): PB[b].location = v; PB[b].keyframe_insert('location', frame=f[0])
    def rot(b, v): PB[b].rotation_euler = tuple(r(x) for x in v); PB[b].keyframe_insert('rotation_euler', frame=f[0])
    L = f[1]; T = f[0]
    def at(c): f[0] = T + LAG[c]*L
    at('pel'); loc('quadril',[x/100 for x in k['pel']]); at('pr'); rot('quadril',k['pr']); at('ch'); rot('tronco',k['ch']); at('hd'); rot('cabeca',k['hd'])
    for s,m,l in (('L',1,'l'),('R',-1,'r')):
        at('c'+l); loc('ombro.'+s,(0,k['c'+l][0]/100,k['c'+l][1]/100)); h = k['h'+l]; at('h'+l); loc('mao.'+s,(m*h[0]/100,h[1]/100,h[2]/100)); e = Vector(k['e'+l]).normalized()*.7; at('e'+l); loc('cotovelo.'+s,(m*e[0],e[1],e[2]))
        g,fx,dv,cu = k['w'+l]; at('w'+l); rot('giro.'+s,(0,m*g,0)); rot('punho.'+s,(-fx,0,-m*dv)); rot('dedo1.'+s,(-math.degrees(.45)*cu,0,0)); rot('dedo2.'+s,(-math.degrees(.88)*cu,0,0)); rot('dedo3.'+s,(-math.degrees(.37)*cu,0,0)); rot('polegar.'+s,(-18*max(0,cu),0,0))
        q = k['f'+l]; at('f'+l); loc('pe.'+s,(m*q[0]/100,q[2]/100,q[1]/100)); rot('pe.'+s,(q[3],m*q[4],0))
    f[0] = T
def curves(ac):
    try: return list(ac.fcurves)
    except AttributeError: return [c for l in ac.layers for st in l.strips for b in st.channelbags for c in b.fcurves]
ob.animation_data_create(); acts = []
for c in M.CL:
    ac = bpy.data.actions.new(c['n']); ob.animation_data.action = ac; ac.use_fake_user = True; ks = [(t*30,k) for t,k in c['keys']]
    if c['loop']: ks.append((ks[0][0]+c['dur']*30, ks[0][1]))
    for t,k in ks: put(k,[t,30 if c['dur']>.5 or c['loop'] else 10])
    for fc in curves(ac):
        for p in fc.keyframe_points: p.interpolation = 'BEZIER'; p.handle_left_type = p.handle_right_type = 'AUTO_CLAMPED' if not c['loop'] else 'AUTO'
        if c['loop']: fc.modifiers.new('CYCLES')
        fc.update()
    ac.frame_range  # faixa automática
    acts.append((c,ac))
def use(ac):
    ob.animation_data.action = ac
    try:
        if ob.animation_data.action_slot is None: ob.animation_data.action_slot = ac.slots[0]
    except AttributeError: pass
def opt(n): return A[A.index(n)+1] if n in A else None
if opt('--dados'):
    CH = 48; out = ['// gerado por animacoes/gera.py a partir das ações do Blender. não editar à mão\n']; tab = []; pos = 0; data = []
    for c,ac in acts:
        use(ac); nf = max(2, int(round(c['dur']*30))+1)
        for i in range(nf):
            sc.frame_set(0, subframe=0); x = c['dur']*30*i/(nf-1); sc.frame_set(int(x), subframe=x-int(x)); v = []
            v += [*PB['quadril'].location, *PB['quadril'].rotation_euler, *PB['tronco'].rotation_euler, *PB['cabeca'].rotation_euler]
            for s,m in (('L',1),('R',-1)):
                l = PB['mao.'+s].location; e = Vector(PB['cotovelo.'+s].location).normalized(); o = PB['ombro.'+s].location; p = PB['punho.'+s].rotation_euler; q = PB['pe.'+s]
                v += [o[1],o[2],m*l[0],l[1],l[2],m*e[0],e[1],e[2],m*PB['giro.'+s].rotation_euler[1],-p[0],-m*p[2],-PB['dedo1.'+s].rotation_euler[0]/.45, m*q.location[0],q.location[2],q.location[1],q.rotation_euler[0],m*q.rotation_euler[1],0]
            assert len(v)==CH; data += v
        tab.append((c['n'],pos,nf,c['dur'],c['loop'])); pos += nf
    q = np.clip(np.round(np.array(data)*10000),-32767,32767).astype(int); out.append('enum ClipId { '+', '.join('K_'+n.upper() for n,*_ in tab)+', K_N };\nstatic const struct { const char* n; int at, nf; float dur; bool loop; } CLIP[K_N] = {'+', '.join('{"%s",%d,%d,%.3ff,%d}'%(n,a,f,d,l) for n,a,f,d,l in tab)+'};\nstatic const short CLIPD[][%d] = {\n'%CH)
    for i in range(0,len(q),CH): out.append('{'+','.join(map(str,q[i:i+CH]))+'},\n')
    out.append('};\n'); open(opt('--dados'),'w').write(''.join(out)); print('clipes',len(tab),'quadros',pos)
if opt('--blend'):
    use(acts[0][1]); sc.frame_start = 0; sc.frame_end = 30; bpy.data.objects['Pistola'].hide_viewport = True; bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath(opt('--blend')), compress=True)
if opt('--folha'):
    i = A.index('--folha'); base, a, n = A[i+1], int(A[i+2]), int(A[i+3]); nome = A[i+4] if len(A)>i+4 and not A[i+4].startswith('--') else None
    sc.render.engine = 'BLENDER_WORKBENCH'; sh = sc.display.shading; sh.light = 'STUDIO'; sh.color_type = 'MATERIAL'; sh.show_shadows = True; sh.show_cavity = True; sc.display.render_aa = '5'; sc.render.resolution_x = 250; sc.render.resolution_y = 330; sc.render.image_settings.file_format = 'PNG'
    w = bpy.data.worlds.new('w'); w.color = (.33,.34,.36); sc.world = w; bpy.ops.mesh.primitive_plane_add(size=8); fl = bpy.context.object; x = bpy.data.materials.new('chao'); x.diffuse_color = (.42,.42,.43,1); fl.data.materials.append(x)
    cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); sc.collection.objects.link(cam); sc.camera = cam; cam.data.lens = 60; cam.location = (2.7,-4.1,1.75); cam.rotation_euler = (Vector((0,-.05,.93))-cam.location).to_track_quat('-Z','Y').to_euler()
    sel = [x for x in acts if not x[0]['n'].endswith('_e')]; sel = [x for x in sel if nome and x[0]['n'] in nome.split(',')] if nome else sel
    for j,(c,ac) in enumerate(sel):
        if j % n != a: continue
        use(ac); g = c['n'].startswith(('pistola','coberta')); bpy.data.objects['Pistola'].hide_render = not g; bpy.data.objects['Facao'].hide_render = g or c['n'].startswith(('coto','joelhos','corre_panico'))
        for k in range(8):
            x = c['dur']*30*k/(8 if c['loop'] else 7); sc.frame_set(int(x), subframe=x-int(x)); sc.render.filepath = '%s/%02d_%s_%d.png'%(base,j,c['n'],k); bpy.ops.render.render(write_still=True)
