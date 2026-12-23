# blender -b human_base_meshes_bundle.blend -P rostos/exporta.py -- PASTA : tira as cabecas do pacote CC0 do Blender e grava malhas simples
import bpy, sys, numpy as np
out = sys.argv[-1]
sc = bpy.data.scenes.new("x"); bpy.context.window.scene = sc
for nome, arq, olho in (("GEO-body_male_realistic", "homem", ".eye"), ("GEO-body_female_realistic", "mulher", ".eye"), ("GEO-head_animation_realistic", "anim", ".sclera"), ("GEO-head_sculpting_realistic", "escultura", ".sclera")):
    o = bpy.data.objects[nome]; e = bpy.data.objects[nome + olho + ".L"]; r = bpy.data.objects[nome + olho + ".R"]
    for q in (o, e, r): sc.collection.objects.link(q); q.hide_viewport = False
    for m in o.modifiers: m.levels = m.total_levels
    if o.modifiers[0].total_levels < 2: q = o.modifiers.new("liso", "SUBSURF"); q.levels = 2
    bpy.context.view_layer.update(); ev = o.evaluated_get(bpy.context.evaluated_depsgraph_get()); me = ev.to_mesh(); me.calc_loop_triangles()
    v = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get("co", v); v = v.reshape(-1, 3); M = np.array(o.matrix_world); v = v @ M[:3, :3].T + M[:3, 3]
    t = np.empty(len(me.loop_triangles) * 3, np.int32); me.loop_triangles.foreach_get("vertices", t); t = t.reshape(-1, 3)
    def olh(q): w = np.array([q.matrix_world @ x.co for x in q.data.vertices]); c = (w.max(0) + w.min(0)) / 2; return c, (w.max(0) - w.min(0)).max() / 2
    (cl, rl), (cr, rr) = olh(e), olh(r); cx = (cl[0] + cr[0]) / 2
    v = np.stack([v[:, 0] - cx, v[:, 2], -v[:, 1]], 1); c = np.array([cl[0] - cx, cl[2], -cl[1]])
    k = v[:, 1] > c[1] - .31; k = K if arq == "mulher" else k; K = k; keep = k[t].all(1); t = t[keep]; idx = np.where(k)[0]; mp = np.full(len(v), -1); mp[idx] = np.arange(len(idx)); v = v[idx]; t = mp[t]
    v = v - np.array([0, c[1], c[2]]); print("CAB", arq, len(v), len(t), "olho x %.4f r %.4f" % (c[0], rl), "topo %.4f" % v[:, 1].max(), "tras %.4f frente %.4f larg %.4f" % (v[v[:, 1] > -.05][:, 2].min(), v[v[:, 1] > -.1][:, 2].max(), v[v[:, 1] > .03][:, 0].max()))
    with open(f"{out}/{arq}.tri", "wb") as f: np.array([len(v), len(t)], np.int32).tofile(f); np.array([c[0], rl], np.float32).tofile(f); v.astype(np.float32).tofile(f); t.astype(np.int32).tofile(f)
