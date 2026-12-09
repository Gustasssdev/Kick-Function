"""
jogador.py - Gera o ATACANTE e o GOLEIRO low-poly com esqueleto e animacoes,
e exporta cada animacao como sequencia de .obj (um arquivo por quadro).

Compativel com Blender 3.6 (versao da disciplina) e 4.2.

COMO USAR
  Opcao A (dentro do Blender):  aba Scripting -> Open -> jogador.py -> Run Script
  Opcao B (terminal):           blender36 --python jogador.py
  Opcao C (sem abrir janela):   blender36 --background --python jogador.py

ATENCAO: o script APAGA tudo o que estiver na cena antes de criar os modelos.

Saida (pasta EXPORT_DIR):
  atacante/parado/   atacante/corrida/   atacante/chute/
  goleiro/parado/    goleiro/defesa/
  jogador.blend (cena completa, com esqueleto e acoes, para ajustes manuais)

Convencoes (combinadas com a dupla):
  - 1 unidade = 1 metro; jogador com ~1,8 m; origem entre os pes (y = 0 no chao)
  - Exportacao com Y para cima e forward -Z (padrao do OpenGL)
  - No Blender o personagem olha para -Y; no OpenGL ele sai olhando para +Z
"""

import bpy
import bmesh
import math
import os
from mathutils import Matrix, Vector, Quaternion

# --------------------------------------------------------------------------
# EXPORTACAO OBJ COMPATIVEL COM BLENDER 3.6 E 4.x
#   1) tenta o exportador novo (wm.obj_export) com todas as opcoes;
#   2) se a versao nao aceitar alguma opcao, tenta so com as essenciais;
#   3) se o exportador novo nao existir, usa o antigo (export_scene.obj);
#   4) no fim, padroniza os nomes dos quadros para <nome>0001.obj.
# --------------------------------------------------------------------------
import re as _re


def _exportar_obj_bruto(caminho, animacao, ini, fim):
    completo = dict(
        filepath=caminho, export_selected_objects=True,
        export_animation=animacao, start_frame=ini, end_frame=fim,
        forward_axis='NEGATIVE_Z', up_axis='Y', apply_modifiers=True,
        export_uv=True, export_normals=True, export_materials=True,
        export_material_groups=True, path_mode='AUTO',
    )
    essencial = dict(
        filepath=caminho, export_selected_objects=True,
        export_animation=animacao, start_frame=ini, end_frame=fim,
        forward_axis='NEGATIVE_Z', up_axis='Y', apply_modifiers=True,
        export_normals=True, export_materials=True,
    )
    if hasattr(bpy.ops.wm, "obj_export"):
        for opcoes in (completo, essencial):
            try:
                bpy.ops.wm.obj_export(**opcoes)
                return "wm.obj_export"
            except TypeError as erro:      # opcao desconhecida nesta versao
                print("[exportar] tentando com menos opcoes:", erro)
    cena = bpy.context.scene
    cena.frame_start, cena.frame_end = ini, fim
    bpy.ops.export_scene.obj(
        filepath=caminho, use_selection=True, use_animation=animacao,
        axis_forward='-Z', axis_up='Y', use_mesh_modifiers=True,
        use_normals=True, use_uvs=True, use_materials=True,
        group_by_material=True, path_mode='AUTO')
    return "export_scene.obj"


def _padronizar_quadros(pasta, nome):
    """Renomeia nome_000001.obj / nome1.obj / nome0001.obj -> nome0001.obj
    (e o .mtl correspondente), corrigindo a linha mtllib."""
    padrao = _re.compile(r"^" + _re.escape(nome) + r"_?(\d+)\.obj$")
    for arq in sorted(os.listdir(pasta)):
        m = padrao.match(arq)
        if not m:
            continue
        novo = "%s%04d" % (nome, int(m.group(1)))
        antigo = arq[:-4]
        if antigo == novo:
            continue
        os.replace(os.path.join(pasta, arq), os.path.join(pasta, novo + ".obj"))
        mtl_antigo = os.path.join(pasta, antigo + ".mtl")
        if os.path.exists(mtl_antigo):
            os.replace(mtl_antigo, os.path.join(pasta, novo + ".mtl"))
        caminho = os.path.join(pasta, novo + ".obj")
        with open(caminho) as f:
            texto = f.read()
        texto = texto.replace("mtllib %s.mtl" % antigo, "mtllib %s.mtl" % novo)
        with open(caminho, "w") as f:
            f.write(texto)


def exportar_obj(pasta, nome, animacao=False, ini=1, fim=1):
    os.makedirs(pasta, exist_ok=True)
    metodo = _exportar_obj_bruto(os.path.join(pasta, nome + ".obj"), animacao, ini, fim)
    if animacao:
        _padronizar_quadros(pasta, nome)
    return metodo


# --------------------------------------------------------------------------
# CONFIGURACAO
# --------------------------------------------------------------------------
EXPORTAR = True                      # False = so cria a cena, sem exportar .obj
EXPORT_DIR = os.path.expanduser("~/jogo_futebol_assets")
FPS = 24

# Cores RGB (0 a 1). Troque a vontade.
CORES_ATACANTE = {
    "pele":     (0.87, 0.64, 0.48),
    "cabelo":   (0.10, 0.07, 0.05),
    "camisa":   (0.80, 0.08, 0.10),   # vermelho
    "shorts":   (0.95, 0.95, 0.95),   # branco
    "meiao":    (0.80, 0.08, 0.10),
    "chuteira": (0.05, 0.05, 0.05),
    "olhos":    (0.02, 0.02, 0.02),
    "maos":     (0.87, 0.64, 0.48),   # pele
}
CORES_GOLEIRO = {
    "pele":     (0.55, 0.36, 0.24),
    "cabelo":   (0.05, 0.04, 0.03),
    "camisa":   (0.95, 0.80, 0.05),   # amarelo
    "shorts":   (0.10, 0.10, 0.10),   # preto
    "meiao":    (0.95, 0.80, 0.05),
    "chuteira": (0.95, 0.95, 0.95),
    "olhos":    (0.02, 0.02, 0.02),
    "maos":     (0.15, 0.55, 0.20),   # luvas verdes
}

# --------------------------------------------------------------------------
# UTILITARIOS DE CENA
# --------------------------------------------------------------------------
def limpar_cena():
    if bpy.context.object and bpy.context.object.mode != 'OBJECT':
        bpy.ops.object.mode_set(mode='OBJECT')
    for obj in list(bpy.data.objects):
        bpy.data.objects.remove(obj, do_unlink=True)
    for coll in (bpy.data.meshes, bpy.data.armatures, bpy.data.materials,
                 bpy.data.actions):
        for item in list(coll):
            if item.users == 0 or coll is bpy.data.actions:
                coll.remove(item)


def criar_material(nome, cor):
    mat = bpy.data.materials.get(nome) or bpy.data.materials.new(nome)
    mat.diffuse_color = (cor[0], cor[1], cor[2], 1.0)   # cor no modo Solid
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (cor[0], cor[1], cor[2], 1.0)
        bsdf.inputs["Roughness"].default_value = 0.8
    return mat


# --------------------------------------------------------------------------
# GEOMETRIA: caixas (com afunilamento opcional) num unico bmesh
# --------------------------------------------------------------------------
class Construtor:
    """Junta todas as partes do corpo num bmesh so, guardando para cada
    parte o osso que a controla (skinning rigido) e o material."""

    def __init__(self, nomes_materiais):
        self.bm = bmesh.new()
        self.mat_index = {n: i for i, n in enumerate(nomes_materiais)}
        self.grupos = {}          # osso -> lista de indices de vertices

    def _anexar(self, tmp, material, osso, transform):
        """Copia a malha temporaria `tmp` para o bmesh principal, aplicando
        `transform(co) -> Vector`, e registra os indices no grupo do osso."""
        bm = self.bm
        base = len(bm.verts)
        novos = [bm.verts.new(transform(Vector(v.co))) for v in tmp.verts]
        tmp.verts.index_update()
        for f in tmp.faces:
            nf = bm.faces.new([novos[v.index] for v in f.verts])
            nf.material_index = self.mat_index[material]
            nf.smooth = False
        tmp.free()
        self.grupos.setdefault(osso, []).extend(range(base, base + len(novos)))

    def caixa(self, centro, tamanho, material, osso, topo_escala=(1.0, 1.0),
              eixo_afunila='Z'):
        """Caixa centrada em `centro` com dimensoes `tamanho` (x, y, z).
        topo_escala afunila a face do lado positivo de `eixo_afunila`."""
        tmp = bmesh.new()
        bmesh.ops.create_cube(tmp, size=1.0)
        i_ax = "XYZ".index(eixo_afunila)
        outros = [i for i in range(3) if i != i_ax]

        def tr(co):
            if co[i_ax] > 0:
                co[outros[0]] *= topo_escala[0]
                co[outros[1]] *= topo_escala[1]
            return Vector((co.x * tamanho[0] + centro[0],
                           co.y * tamanho[1] + centro[1],
                           co.z * tamanho[2] + centro[2]))
        self._anexar(tmp, material, osso, tr)

    def cabeca(self, centro, tamanho, material, osso):
        """Cubo subdividido e arredondado (visual low-poly)."""
        tmp = bmesh.new()
        bmesh.ops.create_cube(tmp, size=1.0)
        bmesh.ops.subdivide_edges(tmp, edges=list(tmp.edges), cuts=1,
                                  use_grid_fill=True)

        def tr(co):
            co = co.lerp(co.normalized() * 0.5, 0.55)   # 55% arredondado
            return Vector((co.x * tamanho[0] + centro[0],
                           co.y * tamanho[1] + centro[1],
                           co.z * tamanho[2] + centro[2]))
        self._anexar(tmp, material, osso, tr)

    def para_objeto(self, nome, materiais):
        mesh = bpy.data.meshes.new(nome)
        grupos_idx = self.grupos
        self.bm.to_mesh(mesh)
        self.bm.free()
        obj = bpy.data.objects.new(nome, mesh)
        bpy.context.scene.collection.objects.link(obj)
        for m in materiais:
            mesh.materials.append(m)
        for osso, idx in grupos_idx.items():
            vg = obj.vertex_groups.new(name=osso)
            vg.add(idx, 1.0, 'REPLACE')
        return obj


# --------------------------------------------------------------------------
# ESQUELETO (posicoes em metros; personagem olha para -Y, +X = lado esquerdo)
# --------------------------------------------------------------------------
OSSOS = [
    # nome,          cabeca,               cauda,                pai
    ("root",        (0, 0, 0),            (0, 0, 0.25),          None),
    ("hips",        (0, 0, 0.88),         (0, 0, 1.00),          "root"),
    ("spine",       (0, 0, 1.00),         (0, 0, 1.42),          "hips"),
    ("head",        (0, 0, 1.42),         (0, 0, 1.82),          "spine"),
    ("upper_arm.L", (0.20, 0, 1.36),      (0.47, 0, 1.36),       "spine"),
    ("forearm.L",   (0.47, 0, 1.36),      (0.71, 0, 1.36),       "upper_arm.L"),
    ("hand.L",      (0.71, 0, 1.36),      (0.82, 0, 1.36),       "forearm.L"),
    ("upper_arm.R", (-0.20, 0, 1.36),     (-0.47, 0, 1.36),      "spine"),
    ("forearm.R",   (-0.47, 0, 1.36),     (-0.71, 0, 1.36),      "upper_arm.R"),
    ("hand.R",      (-0.71, 0, 1.36),     (-0.82, 0, 1.36),      "forearm.R"),
    ("thigh.L",     (0.10, 0, 0.90),      (0.10, 0, 0.48),       "hips"),
    ("shin.L",      (0.10, 0, 0.48),      (0.10, 0, 0.08),       "thigh.L"),
    ("foot.L",      (0.10, 0, 0.08),      (0.10, -0.16, 0.04),   "shin.L"),
    ("thigh.R",     (-0.10, 0, 0.90),     (-0.10, 0, 0.48),      "hips"),
    ("shin.R",      (-0.10, 0, 0.48),     (-0.10, 0, 0.08),      "thigh.R"),
    ("foot.R",      (-0.10, 0, 0.08),     (-0.10, -0.16, 0.04),  "shin.R"),
]


def construir_corpo(nome, cores):
    nomes_mat = list(cores.keys())
    mats = [criar_material(f"{nome}_{n}", c) for n, c in cores.items()]
    c = Construtor(nomes_mat)

    for lado, s in (("L", 1), ("R", -1)):
        x = 0.10 * s
        # pe / chuteira (bico para -Y)
        c.caixa((x, -0.045, 0.045), (0.11, 0.25, 0.09), "chuteira", f"foot.{lado}")
        # canela / meiao
        c.caixa((x, 0, 0.28), (0.11, 0.12, 0.42), "meiao", f"shin.{lado}",
                topo_escala=(1.12, 1.12))
        # coxa: parte de baixo pele, parte de cima shorts
        c.caixa((x, 0, 0.59), (0.13, 0.14, 0.24), "pele", f"thigh.{lado}",
                topo_escala=(1.08, 1.08))
        c.caixa((x, 0, 0.79), (0.16, 0.17, 0.20), "shorts", f"thigh.{lado}")
        # braco: manga, braco, antebraco, mao
        c.caixa((0.27 * s, 0, 1.36), (0.15, 0.14, 0.14), "camisa", f"upper_arm.{lado}")
        c.caixa((0.405 * s, 0, 1.36), (0.14, 0.10, 0.10), "pele", f"upper_arm.{lado}")
        c.caixa((0.59 * s, 0, 1.36), (0.25, 0.09, 0.09), "pele", f"forearm.{lado}")
        c.caixa((0.765 * s, 0, 1.36), (0.11, 0.06, 0.11), "maos", f"hand.{lado}")
        # olho
        c.caixa((0.065 * s, -0.152, 1.66), (0.05, 0.02, 0.06), "olhos", "head")

    # quadril (shorts)
    c.caixa((0, 0, 0.91), (0.36, 0.21, 0.16), "shorts", "hips")
    # tronco (camisa), mais largo nos ombros
    c.caixa((0, 0, 1.19), (0.33, 0.21, 0.48), "camisa", "spine",
            topo_escala=(1.30, 1.05))
    # pescoco
    c.caixa((0, 0, 1.46), (0.10, 0.10, 0.10), "pele", "head")
    # cabeca (maior que o real: estilo de jogo)
    c.cabeca((0, 0, 1.63), (0.27, 0.29, 0.31), "pele", "head")
    # cabelo
    c.caixa((0, 0.025, 1.77), (0.29, 0.30, 0.09), "cabelo", "head")
    c.caixa((0, 0.12, 1.68), (0.27, 0.08, 0.16), "cabelo", "head")

    return c.para_objeto(nome, mats)


def construir_esqueleto(nome):
    arm_data = bpy.data.armatures.new(nome + "_rig")
    arm = bpy.data.objects.new(nome + "_rig", arm_data)
    bpy.context.scene.collection.objects.link(arm)
    arm.show_in_front = True
    bpy.context.view_layer.objects.active = arm
    bpy.ops.object.mode_set(mode='EDIT')
    ebs = arm_data.edit_bones
    for nome_o, cab, cau, pai in OSSOS:
        eb = ebs.new(nome_o)
        eb.head = cab
        eb.tail = cau
        eb.roll = 0.0
        if pai:
            eb.parent = ebs[pai]
            eb.use_connect = False
    bpy.ops.object.mode_set(mode='OBJECT')
    for pb in arm.pose.bones:
        pb.rotation_mode = 'QUATERNION'
    return arm


def montar_personagem(nome, cores, x_offset=0.0):
    corpo = construir_corpo(nome, cores)
    arm = construir_esqueleto(nome)
    corpo.parent = arm
    mod = corpo.modifiers.new("Armature", 'ARMATURE')
    mod.object = arm
    arm.location.x = x_offset
    return arm, corpo


# --------------------------------------------------------------------------
# ANIMACAO
#   Rotacoes sao dadas em eixos do MUNDO, relativas a pose de descanso (T-pose):
#     X: perna para tras (+) / para frente (-)  | tronco para frente (+)
#     Y: braco esquerdo desce (+), braco direito desce (-)
#     Z: gira em torno do eixo vertical
#   A funcao converte para o espaco local de cada osso.
# --------------------------------------------------------------------------
def q_mundo(*rots):
    """rots: tuplas (eixo, graus), aplicadas na ordem dada."""
    q = Quaternion()
    for eixo, graus in rots:
        v = {'X': Vector((1, 0, 0)), 'Y': Vector((0, 1, 0)),
             'Z': Vector((0, 0, 1))}[eixo]
        q = Quaternion(v, math.radians(graus)) @ q
    return q


_ULTIMO_Q = {}


def aplicar_pose(arm, pose, frame):
    """pose: {osso: [(eixo, graus), ...] ou {'rot': [...], 'loc': (x,y,z)}}"""
    for pb in arm.pose.bones:
        spec = pose.get(pb.name, [])
        if isinstance(spec, dict):
            rots, loc = spec.get('rot', []), spec.get('loc', (0, 0, 0))
        else:
            rots, loc = spec, (0, 0, 0)
        rest = pb.bone.matrix_local.to_quaternion()
        q_local = rest.inverted() @ q_mundo(*rots) @ rest
        # Mantem os quaternions no mesmo hemisferio do quadro anterior, para
        # giros grandes (mortal, pirueta) nao "voltarem pelo caminho curto".
        anterior = _ULTIMO_Q.get(pb.name)
        if anterior is not None and anterior.dot(q_local) < 0:
            q_local = -q_local
        _ULTIMO_Q[pb.name] = q_local.copy()
        pb.rotation_quaternion = q_local
        pb.location = rest.inverted() @ Vector(loc)
        pb.keyframe_insert("rotation_quaternion", frame=frame)
        pb.keyframe_insert("location", frame=frame)


def nova_acao(arm, nome, keys):
    """keys: lista de (frame, pose)."""
    if arm.animation_data is None:
        arm.animation_data_create()
    acao = bpy.data.actions.new(nome)
    acao.use_fake_user = True
    arm.animation_data.action = acao
    _ULTIMO_Q.clear()
    for frame, pose in keys:
        aplicar_pose(arm, pose, frame)
    return acao


def esp(d, **extra):
    """Copia uma pose e sobrescreve ossos."""
    p = dict(d)
    p.update(extra)
    return p


# Bracos para baixo, ao lado do corpo
BRACOS_BAIXO = {
    "upper_arm.L": [('Y', 72)],
    "upper_arm.R": [('Y', -72)],
    "forearm.L": [('Y', 5)],
    "forearm.R": [('Y', -5)],
}


def anim_parado(arm, nome):
    """Parado, mas vivo: transfere o peso de um pe para o outro, olha para os
    lados e ajeita os bracos. 48 quadros em loop."""
    def pose(lado, olhar, respira):
        return {
            "root": {'loc': (0.025 * lado, 0, -0.01 * respira)},
            "hips": [('Z', 4 * lado), ('Y', -3 * lado)],
            "spine": [('X', 3 + 2 * respira), ('Z', -3 * lado), ('Y', 3 * lado)],
            "head": [('X', -3), ('Z', 14 * olhar)],
            "thigh.L": [('Y', -3 if lado > 0 else 2)], "thigh.R": [('Y', -2 if lado > 0 else 3)],
            "shin.L": [('X', 2 if lado > 0 else 8)], "shin.R": [('X', 8 if lado > 0 else 2)],
            "upper_arm.L": [('Y', 70 + 2 * respira), ('X', 4 * lado)],
            "upper_arm.R": [('Y', -70 - 2 * respira), ('X', 4 * lado)],
            "forearm.L": [('X', -12)], "forearm.R": [('X', -12)],
        }
    return nova_acao(arm, nome, [(1, pose(1, 0, 0)), (13, pose(1, 0.6, 1)),
                                 (25, pose(-1, 0, 0)), (37, pose(-1, -0.6, 1)),
                                 (49, pose(1, 0, 0))])


def pose_corrida(lado, fase, inclina=15, giro=0.0):
    """Pose de corrida. lado=+1: perna esquerda a frente. fase: 'contato'
    (pe da frente tocando o chao), 'impulso' (perna de tras empurrando),
    'voo' (os dois pes no ar, joelho alto)."""
    f = lado
    p = {
        "spine": [('X', inclina), ('Z', 12 * f + giro)],
        "head": [('X', -inclina + 4), ('Z', -10 * f)],
        "hips": [('Z', -10 * f + giro)],
        "forearm.L": [('X', -95)], "forearm.R": [('X', -95)],
        # braco oposto a perna: esquerda a frente -> braco esquerdo para tras
        "upper_arm.L": [('Y', 72), ('X', 55 * f)],
        "upper_arm.R": [('Y', -72), ('X', -55 * f)],
    }
    frente, tras = ("L", "R") if f > 0 else ("R", "L")
    if fase == "contato":
        p["root"] = {'loc': (0, 0, -0.03)}
        p[f"thigh.{frente}"] = [('X', -42)]; p[f"shin.{frente}"] = [('X', 18)]
        p[f"foot.{frente}"] = [('X', -12)]
        p[f"thigh.{tras}"] = [('X', 30)]; p[f"shin.{tras}"] = [('X', 70)]
        p[f"foot.{tras}"] = [('X', 30)]
    elif fase == "impulso":
        p["root"] = {'loc': (0, 0, 0.02)}
        p[f"thigh.{frente}"] = [('X', -10)]; p[f"shin.{frente}"] = [('X', 15)]
        p[f"thigh.{tras}"] = [('X', 40)]; p[f"shin.{tras}"] = [('X', 35)]
        p[f"foot.{tras}"] = [('X', 40)]
    else:  # voo
        p["root"] = {'loc': (0, 0, 0.09)}
        p[f"thigh.{frente}"] = [('X', -70)]; p[f"shin.{frente}"] = [('X', 95)]
        p[f"thigh.{tras}"] = [('X', 25)]; p[f"shin.{tras}"] = [('X', 100)]
        p[f"foot.{tras}"] = [('X', 35)]
        p["upper_arm.L"] = [('Y', 72), ('X', 65 * f)]
        p["upper_arm.R"] = [('Y', -72), ('X', -65 * f)]
    return p


def anim_corrida(arm, nome):
    """Corrida no lugar (o codigo desloca o personagem). 16 quadros + 1."""
    keys = [(1, pose_corrida(1, "contato")), (3, pose_corrida(1, "impulso")),
            (6, pose_corrida(-1, "voo")),
            (9, pose_corrida(-1, "contato")), (11, pose_corrida(-1, "impulso")),
            (14, pose_corrida(1, "voo")), (17, pose_corrida(1, "contato"))]
    return nova_acao(arm, nome, keys)


# Chute com corrida: o personagem sai da origem (posicao parado) e anda em
# diagonal para a direita e para frente; toca a bola no quadro CHUTE_CONTATO.
# No jogo: cobrador parado em (bola.x - 0,82 ; bola.z + 2,80).
CHUTE_CONTATO = 31
CHUTE_BOLA_RELATIVA = (-0.82, -2.80)     # posicao da bola em relacao a origem


def anim_chute(arm, nome):
    def em(pos, x, y, z=0.0):
        p = dict(pos)
        base = p.get("root", {})
        loc = base.get('loc', (0, 0, 0)) if isinstance(base, dict) else (0, 0, 0)
        p["root"] = {'rot': [('Z', -16)], 'loc': (x + loc[0], y + loc[1], z + loc[2])}
        return p
    parado = esp(BRACOS_BAIXO, spine=[('X', 4)])
    preparo = {   # mira, inclina e prepara a saida
        "root": {'rot': [('Z', -16)], 'loc': (0, 0, -0.04)},
        "spine": [('X', 18)], "head": [('X', -14)],
        "thigh.L": [('X', -15)], "shin.L": [('X', 25)],
        "thigh.R": [('X', 10)], "shin.R": [('X', 20)],
        "upper_arm.L": [('Y', 65), ('X', -20)], "upper_arm.R": [('Y', -65), ('X', 25)],
        "forearm.L": [('X', -60)], "forearm.R": [('X', -60)],
    }
    apoio = {     # pe esquerdo plantado ao lado da bola, perna direita armada
        "spine": [('X', -6), ('Z', 22)], "head": [('X', 8), ('Z', -10)],
        "hips": [('Z', 25)],
        "thigh.L": [('X', -18)], "shin.L": [('X', 30)], "foot.L": [('X', -8)],
        "thigh.R": [('X', 55)], "shin.R": [('X', 105)], "foot.R": [('X', 35)],
        "upper_arm.L": [('Y', 10), ('X', -25)], "upper_arm.R": [('Y', -50), ('X', 45)],
        "forearm.L": [('X', -15)], "forearm.R": [('X', -40)],
    }
    contato = {
        "spine": [('X', 4), ('Z', -6)], "head": [('X', 14)],
        "hips": [('Z', -8)],
        "thigh.L": [('X', -8)], "shin.L": [('X', 22)],
        "thigh.R": [('X', -38)], "shin.R": [('X', 18)], "foot.R": [('X', 25)],
        "upper_arm.L": [('Y', 5), ('X', -10)], "upper_arm.R": [('Y', -40), ('X', -35)],
        "forearm.L": [('X', -10)], "forearm.R": [('X', -40)],
    }
    seguimento = {
        "spine": [('X', -14), ('Z', -22)], "head": [('X', 6), ('Z', 8)],
        "hips": [('Z', -20)],
        "thigh.L": [('X', 5)], "shin.L": [('X', 15)], "foot.L": [('X', 30)],
        "thigh.R": [('X', -95)], "shin.R": [('X', 0)], "foot.R": [('X', 20)],
        "upper_arm.L": [('Y', 15), ('X', 30)], "upper_arm.R": [('Y', -30), ('X', -50)],
        "forearm.L": [('X', -20)], "forearm.R": [('X', -30)],
    }
    pouso = {     # cai no pe direito, equilibra
        "spine": [('X', 16), ('Z', -8)], "head": [('X', -6)],
        "thigh.L": [('X', 35)], "shin.L": [('X', 70)], "foot.L": [('X', 30)],
        "thigh.R": [('X', -25)], "shin.R": [('X', 45)],
        "upper_arm.L": [('Y', 30), ('X', 20)], "upper_arm.R": [('Y', -35), ('X', -20)],
        "forearm.L": [('X', -30)], "forearm.R": [('X', -30)],
    }
    final = esp(BRACOS_BAIXO, spine=[('X', 4)], head=[('X', 10)])
    keys = [
        (1, parado),
        (7, preparo),
        (12, em(pose_corrida(-1, "contato", 14), -0.10, -0.35)),
        (14, em(pose_corrida(-1, "voo", 14), -0.17, -0.60, 0.05)),
        (17, em(pose_corrida(1, "contato", 12), -0.27, -0.95)),
        (19, em(pose_corrida(1, "voo", 12), -0.36, -1.22, 0.06)),
        (22, em(pose_corrida(-1, "contato", 10), -0.46, -1.55)),
        (24, em(pose_corrida(-1, "voo", 8), -0.55, -1.80, 0.04)),
        (27, dict(apoio, root={'rot': [('Z', -5)], 'loc': (-0.63, -2.05, -0.06)})),
        (CHUTE_CONTATO, dict(contato, root={'rot': [('Z', 5)], 'loc': (-0.70, -2.25, -0.02)})),
        (36, dict(seguimento, root={'rot': [('Z', 10)], 'loc': (-0.75, -2.45, 0.10)})),
        (41, dict(pouso, root={'rot': [('Z', 6)], 'loc': (-0.78, -2.62, -0.05)})),
        (50, dict(final, root={'rot': [('Z', 0)], 'loc': (-0.80, -2.72, 0)})),
    ]
    return nova_acao(arm, nome, keys)


# --------------------------------------------------------------------------
# COMEMORACOES DE GOL
#   Todas comecam com uma corrida (o personagem anda para -Y, ou seja, para a
#   frente dele) e terminam paradas na pose final, que pode ficar segurada.
# --------------------------------------------------------------------------
QUADRIL = Vector((0, 0, 1.0))


def com_root(pose, loc, rots=()):
    """Copia a pose colocando a raiz em `loc`, somada ao quique da pose."""
    p = dict(pose)
    base = p.get("root", {})
    extra = base.get('loc', (0, 0, 0)) if isinstance(base, dict) else (0, 0, 0)
    p["root"] = {'rot': list(rots), 'loc': (loc[0] + extra[0], loc[1] + extra[1], loc[2] + extra[2])}
    return p


def giro_no_quadril(pose, centro, rots):
    """Gira o corpo inteiro em torno do quadril (e nao dos pes): a raiz e
    deslocada para o quadril ficar em `centro`."""
    q = q_mundo(*rots)
    loc = Vector(centro) - q @ QUADRIL
    p = dict(pose)
    p["root"] = {'rot': list(rots), 'loc': tuple(loc)}
    return p


def corrida_ida(quadros, velocidade=0.20, giro=0.0):
    """Lista de (frame, pose) de corrida avancando `velocidade` m por quadro
    a partir do quadro 1. Devolve as chaves e a posicao final (y)."""
    keys = []
    fases = [(1, "contato"), (-1, "voo"), (-1, "contato"), (1, "voo")]
    i = 0
    for f in range(1, quadros + 1, 4):
        lado, fase = fases[i % 4]
        y = -velocidade * (f - 1)
        keys.append((f, com_root(pose_corrida(lado, fase, 16), (0, y, 0), [('Z', giro)] if giro else ())))
        i += 1
    return keys, -velocidade * (keys[-1][0] - 1)


def anim_comemoracao_mortal(arm, nome):
    keys, y = corrida_ida(17)
    agacha = {
        "spine": [('X', 35)], "head": [('X', -20)],
        "thigh.L": [('X', -70)], "thigh.R": [('X', -70)],
        "shin.L": [('X', 110)], "shin.R": [('X', 110)], "foot.L": [('X', -30)], "foot.R": [('X', -30)],
        "upper_arm.L": [('Y', 75), ('X', 50)], "upper_arm.R": [('Y', -75), ('X', 50)],
    }
    estica = {
        "spine": [('X', -15)], "head": [('X', -25)],
        "thigh.L": [('X', 5)], "thigh.R": [('X', 5)], "foot.L": [('X', 40)], "foot.R": [('X', 40)],
        "upper_arm.L": [('Y', -80)], "upper_arm.R": [('Y', 80)],
    }
    grupado = {   # encolhido, abracando os joelhos
        "spine": [('X', 30)], "head": [('X', 20)],
        "thigh.L": [('X', -115)], "thigh.R": [('X', -115)],
        "shin.L": [('X', 125)], "shin.R": [('X', 125)],
        "upper_arm.L": [('Y', 70), ('X', -70)], "upper_arm.R": [('Y', -70), ('X', -70)],
        "forearm.L": [('X', -100)], "forearm.R": [('X', -100)],
    }
    keys += [
        (20, com_root(agacha, (0, y - 0.35, -0.32))),
        (23, com_root(estica, (0, y - 0.55, 0.05))),
    ]
    # giro para tras (-X), 360 graus entre os quadros 24 e 36, quadril subindo
    # ate ~1,9 m e voltando.
    for k, f in enumerate(range(24, 37, 2)):
        t = k / 6.0
        ang = -360.0 * t
        altura = 1.0 + 0.95 * 4 * t * (1 - t)
        pose = grupado if 0.1 < t < 0.9 else estica
        keys.append((f, giro_no_quadril(pose, (0, y - 0.6 - 0.6 * t, altura), [('X', ang)])))
    pouso = dict(agacha)
    pouso["upper_arm.L"] = [('Y', -20)]; pouso["upper_arm.R"] = [('Y', 20)]
    v_bracos = {
        "spine": [('X', -12)], "head": [('X', -22)],
        "thigh.L": [('Y', -10)], "thigh.R": [('Y', 10)],
        "upper_arm.L": [('Y', -45), ('X', -10)], "upper_arm.R": [('Y', 45), ('X', -10)],
    }
    keys += [
        (39, com_root(pouso, (0, y - 1.25, -0.30))),
        (45, com_root(v_bracos, (0, y - 1.3, 0))),
        (60, com_root(v_bracos, (0, y - 1.3, 0))),
    ]
    return nova_acao(arm, nome, keys)


def anim_comemoracao_siu(arm, nome):
    keys, y = corrida_ida(17)
    impulso = {
        "spine": [('X', 20)], "head": [('X', -10)],
        "thigh.L": [('X', -40)], "thigh.R": [('X', -40)], "shin.L": [('X', 70)], "shin.R": [('X', 70)],
        "upper_arm.L": [('Y', 70), ('X', 40)], "upper_arm.R": [('Y', -70), ('X', 40)],
    }
    no_ar = {
        "spine": [('X', -5)], "head": [('X', -10)],
        "thigh.L": [('X', -10)], "thigh.R": [('X', -10)], "shin.L": [('X', 30)], "shin.R": [('X', 30)],
        "foot.L": [('X', 30)], "foot.R": [('X', 30)],
        "upper_arm.L": [('Y', -60)], "upper_arm.R": [('Y', 60)],
    }
    siu = {   # pernas bem abertas, bracos para baixo e para tras, peito estufado
        "spine": [('X', -14)], "head": [('X', -18)],
        "thigh.L": [('Y', -28), ('X', -5)], "thigh.R": [('Y', 28), ('X', -5)],
        "shin.L": [('X', 25)], "shin.R": [('X', 25)],
        "foot.L": [('Y', 15)], "foot.R": [('Y', -15)],
        "upper_arm.L": [('Y', 55), ('X', 35)], "upper_arm.R": [('Y', -55), ('X', 35)],
        "forearm.L": [('X', 5)], "forearm.R": [('X', 5)],
        "hand.L": [('Y', 25)], "hand.R": [('Y', -25)],
    }
    keys += [(20, com_root(impulso, (0, y - 0.4, -0.18)))]
    # salto com pirueta de 180 graus (fica de frente para quem vinha atras)
    for k, f in enumerate(range(22, 31, 2)):
        t = k / 4.0
        keys.append((f, com_root(no_ar, (0, y - 0.6 - 0.3 * t, 0.55 * 4 * t * (1 - t) + 0.05),
                                 [('Z', 180.0 * t)])))
    pouso = dict(siu); pouso["shin.L"] = [('X', 55)]; pouso["shin.R"] = [('X', 55)]
    keys += [
        (32, com_root(pouso, (0, y - 0.95, -0.12), [('Z', 180)])),
        (36, com_root(siu, (0, y - 0.95, -0.04), [('Z', 180)])),
        (58, com_root(siu, (0, y - 0.95, -0.04), [('Z', 180)])),
    ]
    return nova_acao(arm, nome, keys)


def anim_comemoracao_joelhos(arm, nome):
    keys, y = corrida_ida(17, 0.22)
    ajoelhado = {   # coxas na vertical, canelas no chao, tronco para tras
        "spine": [('X', -28)], "head": [('X', -20)],
        "thigh.L": [('X', -5), ('Y', -8)], "thigh.R": [('X', -5), ('Y', 8)],
        "shin.L": [('X', 92)], "shin.R": [('X', 92)], "foot.L": [('X', 60)], "foot.R": [('X', 60)],
        "upper_arm.L": [('Y', -25), ('X', 10)], "upper_arm.R": [('Y', 25), ('X', 10)],
        "forearm.L": [('Y', -10)], "forearm.R": [('Y', 10)],
    }
    descendo = dict(ajoelhado)
    descendo["thigh.L"] = [('X', -40)]; descendo["thigh.R"] = [('X', -40)]
    descendo["shin.L"] = [('X', 100)]; descendo["shin.R"] = [('X', 100)]
    descendo["spine"] = [('X', 5)]
    keys += [(20, com_root(descendo, (0, y - 0.65, -0.30)))]
    # desliza desacelerando ~2 m
    for k, f in enumerate(range(23, 44, 4)):
        t = (k + 1) / 6.0
        dist = 0.9 + 2.0 * (1 - (1 - t) ** 2)
        keys.append((f, com_root(ajoelhado, (0, y - dist, -0.42))))
    final = dict(ajoelhado)
    final["upper_arm.L"] = [('Y', -40), ('X', 15)]; final["upper_arm.R"] = [('Y', 40), ('X', 15)]
    final["head"] = [('X', -30)]
    keys += [(50, com_root(final, (0, y - 2.9, -0.42))), (62, com_root(final, (0, y - 2.9, -0.42)))]
    return nova_acao(arm, nome, keys)


def anim_comemoracao_pele(arm, nome):
    keys, y = corrida_ida(13)
    agacha = {
        "spine": [('X', 25)], "head": [('X', -15)],
        "thigh.L": [('X', -50)], "thigh.R": [('X', -50)], "shin.L": [('X', 85)], "shin.R": [('X', 85)],
        "upper_arm.L": [('Y', 70), ('X', -20)], "upper_arm.R": [('Y', -75), ('X', 25)],
        "forearm.L": [('X', -110)], "forearm.R": [('X', -60)],
    }
    soco = {   # braco direito socando o ar, punho esquerdo no peito, joelho alto
        "spine": [('X', -10), ('Z', 8)], "head": [('X', -25)],
        "thigh.L": [('X', -75)], "shin.L": [('X', 100)],
        "thigh.R": [('X', 10)], "shin.R": [('X', 25)], "foot.R": [('X', 35)],
        "upper_arm.R": [('Y', 85), ('X', -10)], "forearm.R": [('X', -5)],
        "upper_arm.L": [('Y', 70), ('X', -40)], "forearm.L": [('X', -120)],
    }
    keys += [
        (16, com_root(agacha, (0, y - 0.3, -0.25))),
        (20, com_root(soco, (0, y - 0.45, 0.35))),
        (23, com_root(soco, (0, y - 0.55, 0.62))),
        (27, com_root(agacha, (0, y - 0.65, -0.22))),
        (31, com_root(soco, (0, y - 0.7, 0.35))),
        (34, com_root(soco, (0, y - 0.75, 0.62))),
        (38, com_root(agacha, (0, y - 0.8, -0.20))),
    ]
    fim = dict(soco)
    fim["thigh.L"] = [('X', -5)]; fim["shin.L"] = [('X', 10)]; fim["foot.R"] = [('X', 0)]
    keys += [(44, com_root(fim, (0, y - 0.8, 0))), (56, com_root(fim, (0, y - 0.8, 0)))]
    return nova_acao(arm, nome, keys)


def anim_comemoracao_bracos(arm, nome):
    keys, y = corrida_ida(13)
    freia = dict(pose_corrida(1, "contato", -5))
    freia["thigh.L"] = [('X', -30)]; freia["shin.L"] = [('X', 10)]
    abre = {   # pernas afastadas, bracos bem abertos, peito estufado, olhando para cima
        "spine": [('X', -14)], "head": [('X', -24)],
        "thigh.L": [('Y', -12)], "thigh.R": [('Y', 12)],
        "upper_arm.L": [('Y', -8), ('X', 10)], "upper_arm.R": [('Y', 8), ('X', 10)],
        "forearm.L": [('Y', -8)], "forearm.R": [('Y', 8)],
        "hand.L": [('X', 30)], "hand.R": [('X', 30)],
    }
    respira = dict(abre); respira["spine"] = [('X', -18)]
    respira["upper_arm.L"] = [('Y', -12), ('X', 10)]; respira["upper_arm.R"] = [('Y', 12), ('X', 10)]
    keys += [
        (17, com_root(freia, (0, y - 0.55, -0.05))),
        (22, com_root(abre, (0, y - 0.75, 0))),
        (34, com_root(respira, (0, y - 0.75, 0.01))),
        (46, com_root(abre, (0, y - 0.75, 0))),
        (58, com_root(respira, (0, y - 0.75, 0.01))),
    ]
    return nova_acao(arm, nome, keys)


# --------------------------------------------------------------------------
# DERROTA (erro na cobranca). Comecam de pe, na pose parada.
# --------------------------------------------------------------------------
def anim_derrota_agachado(arm, nome):
    """Agacha devagar e cobre o rosto com as maos; balanca um pouco."""
    de_pe = esp(BRACOS_BAIXO, spine=[('X', 4)])
    lamenta = esp(BRACOS_BAIXO, spine=[('X', 12)], head=[('X', 25)],
                  root={'loc': (0, 0, -0.03)},
                  **{"upper_arm.L": [('Y', 60), ('X', -40)], "upper_arm.R": [('Y', -60), ('X', -40)],
                     "forearm.L": [('X', -110)], "forearm.R": [('X', -110)]})
    def agachado(balanco):
        return {
            "root": {'loc': (0, 0.05 * balanco, -0.42)},
            "spine": [('X', 30 + 4 * balanco)], "head": [('X', 45)],
            "thigh.L": [('X', -105), ('Y', -10)], "thigh.R": [('X', -105), ('Y', 10)],
            "shin.L": [('X', 135)], "shin.R": [('X', 135)],
            "foot.L": [('X', -30)], "foot.R": [('X', -30)],
            # antebracos apoiados nos joelhos, maos caidas entre as pernas
            "upper_arm.L": [('Y', 78), ('X', -48)], "upper_arm.R": [('Y', -78), ('X', -48)],
            "forearm.L": [('X', -55), ('Y', 12)], "forearm.R": [('X', -55), ('Y', -12)],
            "hand.L": [('X', 30)], "hand.R": [('X', 30)],
        }
    keys = [(1, de_pe), (8, lamenta), (20, agachado(0)), (36, agachado(1)),
            (52, agachado(0)), (68, agachado(1)), (84, agachado(0))]
    return nova_acao(arm, nome, keys)


def anim_derrota_deitado(arm, nome):
    """As pernas falham, senta e cai de costas, estirado com os bracos abertos."""
    de_pe = esp(BRACOS_BAIXO, spine=[('X', 4)])
    joelhos = esp(BRACOS_BAIXO, root={'loc': (0, 0, -0.18)}, spine=[('X', 15)], head=[('X', 15)],
                  **{"thigh.L": [('X', -35)], "thigh.R": [('X', -35)],
                     "shin.L": [('X', 60)], "shin.R": [('X', 60)],
                     "upper_arm.L": [('Y', 60), ('X', -20)], "upper_arm.R": [('Y', -60), ('X', -20)],
                     "forearm.L": [('X', -50)], "forearm.R": [('X', -50)]})
    sentado = {
        "spine": [('X', -10)], "head": [('X', 5)],
        "thigh.L": [('X', -80)], "thigh.R": [('X', -80)], "shin.L": [('X', 60)], "shin.R": [('X', 60)],
        "upper_arm.L": [('Y', 50), ('X', 30)], "upper_arm.R": [('Y', -50), ('X', 30)],
    }
    estirado = {   # de costas no chao: pernas esticadas, bracos abertos acima da cabeca
        "spine": [('X', 0)], "head": [('X', 0)],
        "thigh.L": [('Y', -10)], "thigh.R": [('Y', 10)], "foot.L": [('Y', 20)], "foot.R": [('Y', -20)],
        "upper_arm.L": [('Y', -35)], "upper_arm.R": [('Y', 35)],
    }
    respira = dict(estirado); respira["spine"] = [('X', -3)]
    keys = [
        (1, de_pe),
        (8, joelhos),
        (16, giro_no_quadril(sentado, (0, 0.10, 0.40), [('X', -15)])),
        (22, giro_no_quadril(dict(sentado, spine=[('X', -30)]), (0, 0.18, 0.25), [('X', -40)])),
        (28, giro_no_quadril(estirado, (0, 0.25, 0.13), [('X', -88)])),
        (31, giro_no_quadril(estirado, (0, 0.26, 0.15), [('X', -84)])),
        (34, giro_no_quadril(estirado, (0, 0.26, 0.13), [('X', -90)])),
        (54, giro_no_quadril(respira, (0, 0.26, 0.13), [('X', -90)])),
        (74, giro_no_quadril(estirado, (0, 0.26, 0.13), [('X', -90)])),
    ]
    return nova_acao(arm, nome, keys)


def anim_derrota_cabisbaixo(arm, nome):
    """De pe, cabeca baixa, maos na cintura, peso numa perna (pose de quem
    perdeu o penalti decisivo). Suspira de vez em quando."""
    de_pe = esp(BRACOS_BAIXO, spine=[('X', 4)])
    def cabisbaixo(suspiro):
        return {
            "root": {'loc': (0.03, 0, -0.01 - 0.01 * suspiro)},
            "hips": [('Z', 4), ('Y', -4)],
            "spine": [('X', 10 + 4 * suspiro), ('Y', 3)], "head": [('X', 38 + 4 * suspiro)],
            "thigh.L": [('Y', -4)], "thigh.R": [('X', -6), ('Y', 6)], "shin.R": [('X', 12)],
            "upper_arm.L": [('Y', 48 + 3 * suspiro), ('X', 18)],
            "upper_arm.R": [('Y', -48 - 3 * suspiro), ('X', 18)],
            "forearm.L": [('Y', 95)], "forearm.R": [('Y', -95)],
        }
    keys = [(1, de_pe), (14, cabisbaixo(0)), (34, cabisbaixo(1)), (54, cabisbaixo(0)),
            (74, cabisbaixo(1)), (94, cabisbaixo(0))]
    return nova_acao(arm, nome, keys)


def pose_goleiro_pronto(desce=0.0, lado=0.0):
    return {
        "root": {'loc': (0.05 * lado, 0, -0.20 - desce)},
        "spine": [('X', 28), ('Y', -4 * lado)], "head": [('X', -26)],
        "thigh.L": [('X', -48), ('Y', -18)], "thigh.R": [('X', -48), ('Y', 18)],
        "shin.L": [('X', 80 + 40 * desce)], "shin.R": [('X', 80 + 40 * desce)],
        "foot.L": [('X', -22)], "foot.R": [('X', -22)],
        "upper_arm.L": [('Y', 55), ('X', -55)], "upper_arm.R": [('Y', -55), ('X', -55)],
        "forearm.L": [('X', -35), ('Y', -15)], "forearm.R": [('X', -35), ('Y', 15)],
        "hand.L": [('Y', -20)], "hand.R": [('Y', 20)],
    }


def anim_goleiro_parado(arm, nome):
    """Quicando na ponta dos pes, com leve troca de peso. 24 quadros."""
    keys = [(1, pose_goleiro_pronto(0, 1)), (4, pose_goleiro_pronto(0.07, 1)),
            (7, pose_goleiro_pronto(0, 0)), (10, pose_goleiro_pronto(0.07, -1)),
            (13, pose_goleiro_pronto(0, -1)), (16, pose_goleiro_pronto(0.07, -1)),
            (19, pose_goleiro_pronto(0, 0)), (22, pose_goleiro_pronto(0.07, 1)),
            (25, pose_goleiro_pronto(0, 1))]
    return nova_acao(arm, nome, keys)


def anim_goleiro_lateral(arm, nome):
    """Passinhos para a esquerda do goleiro (+X), no lugar: o codigo desloca
    e espelha para o outro lado. 12 quadros."""
    def passo(abre):
        p = pose_goleiro_pronto(0.02)
        p["thigh.L"] = [('X', -45), ('Y', -10 - 40 * abre)]
        p["thigh.R"] = [('X', -45), ('Y', 6 + 22 * abre)]
        p["shin.L"] = [('X', 70 - 20 * abre)]
        p["root"] = {'loc': (0.12 * abre, 0, -0.16 + 0.06 * (1 - abre))}
        p["spine"] = [('X', 26), ('Y', -10 * abre)]
        return p
    return nova_acao(arm, nome, [(1, passo(0)), (4, passo(1)), (7, passo(0)),
                                 (10, passo(1)), (13, passo(0))])


def anim_goleiro_salto(arm, nome):
    """Salto vertical da terceira fase (0,85 s). A altura vem do codigo
    (lift); aqui so a pose: agacha, estica com bracos para cima, aterrissa."""
    agacha = pose_goleiro_pronto(0.18)
    agacha["upper_arm.L"] = [('Y', 70), ('X', 30)]
    agacha["upper_arm.R"] = [('Y', -70), ('X', 30)]
    agacha["spine"] = [('X', 32)]
    estica = {
        "root": {'loc': (0, 0, 0.0)},
        "spine": [('X', -6)], "head": [('X', -15)],
        "thigh.L": [('X', 5), ('Y', -6)], "thigh.R": [('X', 5), ('Y', 6)],
        "shin.L": [('X', 10)], "shin.R": [('X', 10)],
        "foot.L": [('X', 40)], "foot.R": [('X', 40)],
        "upper_arm.L": [('Y', -80), ('X', -10)], "upper_arm.R": [('Y', 80), ('X', -10)],
        "hand.L": [('Y', -20)], "hand.R": [('Y', 20)],
    }
    alto = dict(estica)
    alto["thigh.L"] = [('X', -20), ('Y', -8)]; alto["thigh.R"] = [('X', -20), ('Y', 8)]
    alto["shin.L"] = [('X', 45)]; alto["shin.R"] = [('X', 45)]
    pousa = pose_goleiro_pronto(0.15)
    keys = [(1, pose_goleiro_pronto(0)), (4, agacha), (8, estica), (12, alto),
            (16, estica), (19, pousa), (21, pose_goleiro_pronto(0))]
    return nova_acao(arm, nome, keys)


def anim_goleiro_defesa(arm, nome):
    """Salto para o lado esquerdo do goleiro (+X no Blender)."""
    pronto = {
        "root": {'loc': (0, 0, -0.10)},
        "spine": [('X', 20)], "head": [('X', -18)],
        "thigh.L": [('X', -35), ('Y', -10)], "thigh.R": [('X', -35), ('Y', 10)],
        "shin.L": [('X', 55)], "shin.R": [('X', 55)],
        "foot.L": [('X', -20)], "foot.R": [('X', -20)],
        "upper_arm.L": [('Y', 35), ('X', -35)],
        "upper_arm.R": [('Y', -35), ('X', -35)],
        "forearm.L": [('X', -25)], "forearm.R": [('X', -25)],
    }
    impulso = {
        "root": {'rot': [('Y', 25)], 'loc': (0.25, 0, -0.15)},
        "spine": [('X', 10), ('Y', 10)],
        "thigh.L": [('X', -50), ('Y', -25)], "shin.L": [('X', 80)],
        "thigh.R": [('X', -10), ('Y', 15)], "shin.R": [('X', 20)],
        "upper_arm.L": [('Y', -40)], "upper_arm.R": [('Y', 40)],
        "forearm.L": [('X', 0)], "forearm.R": [('X', 0)],
    }
    voo = {   # corpo na horizontal, bracos esticados na direcao do salto
        "root": {'rot': [('Y', 80)], 'loc': (1.05, 0, 0.55)},
        "spine": [('Y', 5)],
        "thigh.L": [('Y', -8)], "thigh.R": [('Y', 8), ('X', 15)],
        "shin.R": [('X', 35)],
        "upper_arm.L": [('Y', -80), ('X', -10)],
        "upper_arm.R": [('Y', 80), ('X', -10)],
    }
    queda = {
        "root": {'rot': [('Y', 88)], 'loc': (1.70, 0, 0.12)},
        "spine": [('Y', 3)],
        "thigh.R": [('X', -25)], "shin.R": [('X', 60)],
        "upper_arm.L": [('Y', -75)], "upper_arm.R": [('Y', 75)],
    }
    keys = [(1, pronto), (6, pronto), (11, impulso), (19, voo),
            (27, queda), (36, queda)]
    return nova_acao(arm, nome, keys)


# --------------------------------------------------------------------------
# EXPORTACAO
# --------------------------------------------------------------------------
def exportar_animacao(arm, corpo, acao, pasta, nome_arquivo):
    os.makedirs(pasta, exist_ok=True)
    arm.animation_data.action = acao
    ini, fim = (int(v) for v in acao.frame_range)
    loc_original = arm.location.copy()
    arm.location = (0, 0, 0)                 # exporta sempre na origem
    for o in bpy.context.scene.objects:
        o.select_set(False)
    corpo.select_set(True)
    bpy.context.view_layer.objects.active = corpo
    metodo = exportar_obj(pasta, nome_arquivo, animacao=True, ini=ini, fim=fim)
    exportar_trajeto(arm, pasta, ini, fim)
    arm.location = loc_original
    corrigir_mtl(pasta)
    print(f"[jogador.py] {nome_arquivo}: quadros {ini}-{fim} -> {pasta} ({metodo})")
    return fim - ini + 1


def exportar_trajeto(arm, pasta, ini, fim):
    """trajeto.txt: posicao do quadril em cada quadro, nas coordenadas do
    OpenGL (x, y para cima, z = -y do Blender), relativa a origem do modelo.
    Serve para a camera do jogo seguir o jogador na comemoracao."""
    cena = bpy.context.scene
    linhas = ["# quadro x y z (OpenGL, metros, relativo a origem do modelo)"]
    for f in range(ini, fim + 1):
        cena.frame_set(f)
        h = arm.pose.bones["hips"].head          # espaco do objeto (sem location)
        linhas.append("%d %.4f %.4f %.4f" % (f - ini + 1, h.x, h.z, -h.y))
    with open(os.path.join(pasta, "trajeto.txt"), "w") as arq:
        arq.write("\n".join(linhas) + "\n")


def corrigir_mtl(pasta):
    """O exportador escreve Ka = 1 (ambiente branco) e Ks = 0.5, o que deixa o
    modelo lavado e brilhante no OpenGL. Aqui Ka passa a ser 35% de Kd e Ks
    vira um brilho fraco, o que fica bem com GL_LIGHT0 + luz ambiente."""
    for arq in os.listdir(pasta):
        if not arq.endswith(".mtl"):
            continue
        caminho = os.path.join(pasta, arq)
        with open(caminho) as f:
            linhas = f.readlines()
        kd = {}
        atual = None
        for ln in linhas:
            p = ln.split()
            if p[:1] == ["newmtl"]:
                atual = p[1]
            elif p[:1] == ["Kd"] and atual:
                kd[atual] = [float(x) for x in p[1:4]]
        saida, atual = [], None
        for ln in linhas:
            p = ln.split()
            if p[:1] == ["newmtl"]:
                atual = p[1]
            if p[:1] == ["Ka"] and atual in kd:
                ln = "Ka %.6f %.6f %.6f\n" % tuple(c * 0.35 for c in kd[atual])
            elif p[:1] == ["Ks"]:
                ln = "Ks 0.100000 0.100000 0.100000\n"
            elif p[:1] == ["Ns"]:
                ln = "Ns 10.000000\n"
            saida.append(ln)
        with open(caminho, "w") as f:
            f.writelines(saida)


# --------------------------------------------------------------------------
# MAIN
# --------------------------------------------------------------------------
def main():
    limpar_cena()
    cena = bpy.context.scene
    cena.render.fps = FPS

    atk_arm, atk_corpo = montar_personagem("atacante", CORES_ATACANTE, 0.0)
    gk_arm, gk_corpo = montar_personagem("goleiro", CORES_GOLEIRO, 2.0)

    acoes_atk = {
        "parado": anim_parado(atk_arm, "atacante_parado"),
        "corrida": anim_corrida(atk_arm, "atacante_corrida"),
        "chute": anim_chute(atk_arm, "atacante_chute"),
        "comemoracao_mortal": anim_comemoracao_mortal(atk_arm, "atacante_comemoracao_mortal"),
        "comemoracao_siu": anim_comemoracao_siu(atk_arm, "atacante_comemoracao_siu"),
        "comemoracao_joelhos": anim_comemoracao_joelhos(atk_arm, "atacante_comemoracao_joelhos"),
        "comemoracao_pele": anim_comemoracao_pele(atk_arm, "atacante_comemoracao_pele"),
        "comemoracao_bracos": anim_comemoracao_bracos(atk_arm, "atacante_comemoracao_bracos"),
        "derrota_agachado": anim_derrota_agachado(atk_arm, "atacante_derrota_agachado"),
        "derrota_deitado": anim_derrota_deitado(atk_arm, "atacante_derrota_deitado"),
        "derrota_cabisbaixo": anim_derrota_cabisbaixo(atk_arm, "atacante_derrota_cabisbaixo"),
    }
    acoes_gk = {
        "parado": anim_goleiro_parado(gk_arm, "goleiro_parado"),
        "lateral": anim_goleiro_lateral(gk_arm, "goleiro_lateral"),
        "salto": anim_goleiro_salto(gk_arm, "goleiro_salto"),
        "defesa": anim_goleiro_defesa(gk_arm, "goleiro_defesa"),
    }

    # Luz e camera para visualizar no Blender
    sol = bpy.data.objects.new("Sol", bpy.data.lights.new("Sol", 'SUN'))
    sol.rotation_euler = (math.radians(50), 0, math.radians(30))
    cena.collection.objects.link(sol)
    cam = bpy.data.objects.new("Camera", bpy.data.cameras.new("Camera"))
    cam.location = (1.0, -6.0, 1.6)
    cam.rotation_euler = (math.radians(86), 0, 0)
    cena.collection.objects.link(cam)
    cena.camera = cam

    esperado = {}
    if EXPORTAR:
        for nome, acao in acoes_atk.items():
            pasta = os.path.join(EXPORT_DIR, "atacante", nome)
            esperado[(pasta, nome)] = exportar_animacao(atk_arm, atk_corpo, acao, pasta, nome)
        for nome, acao in acoes_gk.items():
            pasta = os.path.join(EXPORT_DIR, "goleiro", nome)
            esperado[(pasta, nome)] = exportar_animacao(gk_arm, gk_corpo, acao, pasta, nome)

    # Deixa a cena pronta para ver o chute: Espaco = play
    atk_arm.animation_data.action = acoes_atk["chute"]
    gk_arm.animation_data.action = acoes_gk["defesa"]
    cena.frame_start, cena.frame_end = 1, 50
    cena.frame_set(1)

    os.makedirs(EXPORT_DIR, exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(EXPORT_DIR, "jogador.blend"))
    n_tris = sum(len(p.vertices) - 2 for p in atk_corpo.data.polygons)
    print(f"[jogador.py] Pronto. Triangulos por personagem: {n_tris}. "
          f"Arquivos em {EXPORT_DIR}")
    if EXPORTAR:
        verificar(esperado, os.path.join(EXPORT_DIR, "verificacao_jogador.txt"))


def verificar(esperado, relatorio):
    """Confere se cada animacao gerou todos os quadros no formato que o jogo
    le (<nome>0001.obj + .mtl, com vertices, normais e cores)."""
    linhas = [f"Blender {bpy.app.version_string}"]
    ok = True
    for (pasta, nome), n in esperado.items():
        faltando = []
        for i in range(1, n + 1):
            obj = os.path.join(pasta, "%s%04d.obj" % (nome, i))
            mtl = obj[:-4] + ".mtl"
            if not (os.path.exists(obj) and os.path.exists(mtl)):
                faltando.append(i)
                continue
            with open(obj) as f:
                txt = f.read()
            with open(mtl) as f:
                cores = f.read()
            if "\nv " not in txt or "\nvn " not in txt or "\nf " not in txt \
                    or "Kd " not in cores:
                faltando.append(i)
        estado = "OK" if not faltando else f"FALHOU quadros {faltando[:5]}"
        ok = ok and not faltando
        linhas.append(f"{os.path.relpath(pasta, EXPORT_DIR)}: {n} quadros -> {estado}")
    linhas.append("VERIFICACAO: " + ("OK" if ok else "FALHOU"))
    texto = "\n".join(linhas)
    print(texto)
    with open(relatorio, "w") as f:
        f.write(texto + "\n")


main()
