# Esqueleto de animação com o corpo do jogo. Eixos dos controles iguais aos do jogo: X = esquerda, Y = cima, Z = frente.
import bpy, sys, struct, math, numpy as np
from mathutils import Vector, Matrix
def C(p): return Vector((p[0], -p[2], p[1]))
R = {'pel':(0,.98,0),'chest':(0,1.22,0),'neck':(0,1.50,-.01),'head':(0,1.80,.01),'sh':(.19,1.43,-.01),'el':(.4625,1.331,-.01),'wr':(.707,1.242,0),'hip':(.095,.92,0),'kn':(.10,.49,.01),'an':(.105,.085,-.02),'to':(.115,.03,.15)}
def sd(p, s): return (p[0]*(1 if s=='L' else -1), p[1], p[2])
def add(p,q): return tuple(a+b for a,b in zip(p,q))
def build(mesh_file):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    arm = bpy.data.armatures.new('Esqueleto'); ob = bpy.data.objects.new('Pessoa', arm); bpy.context.scene.collection.objects.link(ob)
    bpy.context.view_layer.objects.active = ob; bpy.ops.object.mode_set(mode='EDIT'); E = arm.edit_bones
    def up(n, p, par=None, inh=True, l=.10):
        b = E.new(n); b.head = C(p); b.tail = b.head + Vector((0,0,l)); b.roll = 0; b.use_deform = False
        if par: b.parent = E[par]
        b.use_inherit_rotation = inh; return b
    def seg(n, a, c, par, z=None):
        b = E.new(n); b.head = C(a); b.tail = C(c); b.parent = E[par]; b.use_deform = False
        if z is not None: b.align_roll(z)
        return b
    up('raiz',(0,0,0),l=.3); up('quadril',R['pel'],'raiz',l=.2); up('tronco',R['chest'],'quadril',False,l=.26); up('cabeca',R['neck'],'tronco',l=.3)
    HF = {}
    for s in 'LR':
        P = lambda k: sd(R[k], s)
        up('ombro.'+s,P('sh'),'tronco'); up('mao.'+s,P('sh'),'tronco',l=.06); up('cotovelo.'+s,P('sh'),'tronco',l=.04)
        seg('ikb.'+s,P('sh'),P('el'),'ombro.'+s); b = seg('ika.'+s,P('el'),P('wr'),'ikb.'+s); b.use_connect = True
        seg('braco.'+s,P('sh'),P('el'),'ombro.'+s); seg('ante.'+s,P('el'),P('wr'),'braco.'+s)
        m = 1 if s=='L' else -1; dr = Vector((m*.16,-.058,.01)).normalized(); u = Vector((m*.34,.94,0)).normalized(); t = dr.cross(u)*m   # quadro da mão igual ao de sdHand
        HF[s] = (Vector(P('wr')), dr, u, t); at = lambda x,y,z: tuple(Vector(P('wr')) + dr*x + u*y + t*z); Zu = C(u)
        k = (.091,.001); d = lambda a: (math.cos(a), -math.sin(a)); a_ = (k[0]+d(.30)[0]*.043, k[1]+d(.30)[1]*.043); b_ = (a_[0]+d(.62)[0]*.027, a_[1]+d(.62)[1]*.027); c_ = (b_[0]+d(.85)[0]*.02, b_[1]+d(.85)[1]*.02)
        seg('giro.'+s,at(0,0,0),at(.03,0,0),'ante.'+s,Zu); seg('punho.'+s,at(0,0,0),at(.09,0,0),'giro.'+s,Zu)
        seg('dedo1.'+s,at(*k,0),at(*a_,0),'punho.'+s,Zu); seg('dedo2.'+s,at(*a_,0),at(*b_,0),'dedo1.'+s,Zu); seg('dedo3.'+s,at(*b_,0),at(*c_,0),'dedo2.'+s,Zu); seg('polegar.'+s,at(.018,-.006,.032),at(.09,-.006,.032),'punho.'+s,Zu)
        up('pe.'+s,P('an'),'raiz',l=.08); up('joelho.'+s,add(P('kn'),(0,0,.6)),'quadril',l=.05)
        seg('ikc.'+s,P('hip'),P('kn'),'quadril'); b = seg('ikp.'+s,P('kn'),P('an'),'ikc.'+s); b.use_connect = True
        seg('coxa.'+s,P('hip'),P('kn'),'quadril'); seg('perna.'+s,P('kn'),P('an'),'coxa.'+s); up('dpe.'+s,P('an'),'perna.'+s,False,l=.08)
    bpy.ops.object.mode_set(mode='POSE'); PB = ob.pose.bones
    for b in PB: b.rotation_mode = 'XZY'
    def dt(bone, sub, ht): c = PB[bone].constraints.new('DAMPED_TRACK'); c.target = ob; c.subtarget = sub; c.head_tail = ht; c.track_axis = 'TRACK_Y'
    for s in 'LR':
        for a,b,tgt,pole in (('ikb.','ika.','mao.','cotovelo.'),('ikc.','ikp.','pe.','joelho.')):
            c = PB[b+s].constraints.new('IK'); c.target = c.pole_target = ob; c.subtarget = tgt+s; c.pole_subtarget = pole+s; c.chain_count = 2; c.use_stretch = False
            if a=='ikb.': PB['mao.'+s].location = (0,-.38,.22); PB['cotovelo.'+s].location = ((.25 if s=='L' else -.25),-.3,-.6)
            else: PB['pe.'+s].location = (0,.12,.10)
            best = None
            for ang in range(-180,180,5):      # calibra o ângulo do polo medindo para onde o cotovelo/joelho aponta
                c.pole_angle = math.radians(ang); bpy.context.view_layer.update(); A = PB[a+s].head; B = PB[b+s].head; T = PB[b+s].tail; ax = (T-A).normalized()
                pl = PB[pole+s].head-A; pl = (pl-ax*pl.dot(ax)).normalized(); k = B-A; k = (k-ax*k.dot(ax)); v = k.normalized().dot(pl)
                if best is None or v > best[0]: best = (v, ang)
            c.pole_angle = math.radians(best[1]); print('polo',a+s,best)
        dt('braco.'+s,'ika.'+s,0); dt('ante.'+s,'ika.'+s,1); dt('coxa.'+s,'ikp.'+s,0); dt('perna.'+s,'ikp.'+s,1)
        c = PB['dpe.'+s].constraints.new('COPY_ROTATION'); c.target = ob; c.subtarget = 'pe.'+s
    bpy.ops.object.mode_set(mode='OBJECT')
    # malha
    D = open(mesh_file,'rb').read(); n,t = struct.unpack_from('<II',D,0); P = np.frombuffer(D,'<f4',n*3,8).reshape(n,3); B = np.frombuffer(D,'u1',n*12,8+n*12).reshape(n,12); T = np.frombuffer(D,'<u4',t*3,8+n*24).reshape(t,3)
    me = bpy.data.meshes.new('Corpo'); me.vertices.add(n); me.vertices.foreach_set('co', np.stack([P[:,0],-P[:,2],P[:,1]],1).ravel()); me.loops.add(t*3); me.loops.foreach_set('vertex_index',T.ravel().astype('i4')); me.polygons.add(t); me.polygons.foreach_set('loop_start',np.arange(0,t*3,3,dtype='i4')); me.update(calc_edges=True); me.polygons.foreach_set('use_smooth',np.ones(t,bool))
    mo = bpy.data.objects.new('Corpo',me); bpy.context.scene.collection.objects.link(mo); mo.parent = ob
    names = ['quadril','tronco','cabeca','braco.L','braco.R','ante.L','ante.R','coxa.L','coxa.R','perna.L','perna.R','dpe.L','dpe.R']; W = np.zeros((n,13)); 
    for k in range(4): np.add.at(W,(np.arange(n),B[:,k]),B[:,4+k]/255.)
    ss = lambda a,b,x: (lambda q: q*q*(3-2*q))(np.clip((x-a)/(b-a),0,1)); G = {nm: W[:,i].copy() for i,nm in enumerate(names)}
    for s,i in (('L',5),('R',6)):
        o,dr,u,tt = HF[s]; l = P-np.array(o); ex,ey,ez = l@np.array(dr), l@np.array(u), l@np.array(tt); w = W[:,i]; tw = np.clip((ex+.24)/.24,0,1); h = ss(-.022,.018,ex)
        fm = 1-ss(-.014,-.024,ey)*(ex<.112)*1.; dv = lambda a: (math.cos(a),-math.sin(a)); pr = lambda k,a: (ex-k[0])*dv(a)[0]+(ey-k[1])*dv(a)[1]
        k1=(.091,.001); k2=(k1[0]+dv(.30)[0]*.043,k1[1]+dv(.30)[1]*.043); k3=(k2[0]+dv(.62)[0]*.027,k2[1]+dv(.62)[1]*.027)
        w1 = ss(-.007,.007,pr(k1,.15))*fm; w2 = ss(-.006,.006,pr(k2,.46))*fm*w1; w3 = ss(-.005,.005,pr(k3,.73))*fm*w2; th = ss(.012,.030,ex)*ss(.030,.040,ez)*(1-w1)
        G['ante.'+s] = w*(1-tw); G['giro.'+s] = w*tw*(1-h); G['punho.'+s] = w*tw*h*(1-w1)*(1-th); G['polegar.'+s] = w*tw*h*(1-w1)*th; G['dedo1.'+s] = w*tw*h*(w1-w2); G['dedo2.'+s] = w*tw*h*(w2-w3); G['dedo3.'+s] = w*tw*h*w3
    for nm,w in G.items():
        g = mo.vertex_groups.new(name=nm); arm.bones[nm].use_deform = True; q = np.round(w*40).astype(int)
        for v in range(1,41):
            idx = np.nonzero(q==v)[0]
            if len(idx): g.add(idx.tolist(), v/40, 'REPLACE')
    m = mo.modifiers.new('Esqueleto','ARMATURE'); m.object = ob
    M = B[:,8:12]; cols = [(.62,.40,.30),(.07,.05,.04),(.22,.32,.45),(.20,.21,.17),(.12,.13,.09)]
    for c in cols: x = bpy.data.materials.new('m'); x.diffuse_color = (*c,1); me.materials.append(x)
    f = T[:,0]; mi = np.zeros(t,'i4')
    for k in range(4): mi[M[f,k]>120] = k+1
    me.polygons.foreach_set('material_index',mi)
    # facão e pistola na mão direita
    def tool(nm, boxes, col):
        vs, fs = [], []; o,dr,u,tt = HF['R']; c0 = Vector((-.7920,1.192,.002))
        for (a,b) in boxes:
            i0 = len(vs)
            for x in range(8): vs.append(C(c0 + Vector([(a if not x>>k&1 else b)[k] for k in range(3)])))
            fs += [tuple(i0+j for j in q) for q in ((0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3))]
        tm = bpy.data.meshes.new(nm); tm.from_pydata(vs,[],fs); to = bpy.data.objects.new(nm,tm); bpy.context.scene.collection.objects.link(to); x = bpy.data.materials.new(nm); x.diffuse_color = (*col,1); tm.materials.append(x)
        g = to.vertex_groups.new(name='punho.R'); g.add(list(range(len(vs))),1,'REPLACE'); to.parent = ob; m = to.modifiers.new('a','ARMATURE'); m.object = ob; return to
    tool('Facao',[((-.012,-.014,-.07),(.012,.014,.07)),((-.002,-.022,.07),(.002,.022,.50))],(.55,.56,.58)); tool('Pistola',[((-.20,-.02,-.012),(-.01,.02,.02))],(.05,.05,.055))
    return ob
