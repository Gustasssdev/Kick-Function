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
    base = dict(BRACOS_BAIXO)
    respira = esp(base,
                  spine=[('X', 2)],
                  head=[('X', -2)],
                  root={'loc': (0, 0, -0.008)},
                  **{"upper_arm.L": [('Y', 69)], "upper_arm.R": [('Y', -69)]})
    return nova_acao(arm, nome, [(1, base), (20, respira), (40, base)])


def anim_corrida(arm, nome):
    def passo(lado, alto):
        f = 1 if lado == "L" else -1          # perna esquerda a frente quando L
        return {
            "root": {'loc': (0, 0, 0.06 if alto else 0.0)},
            "hips": [('Z', -8 * f)],
            "spine": [('X', 12), ('Z', 14 * f)],
            "head": [('X', -8), ('Z', -12 * f)],
            "thigh.L": [('X', -45 * f)],
            "thigh.R": [('X', 45 * f)],
            "shin.L": [('X', 20 if f > 0 else 85)],
            "shin.R": [('X', 85 if f > 0 else 20)],
            "foot.L": [('X', -10 if f > 0 else 25)],
            "foot.R": [('X', 25 if f > 0 else -10)],
            # braco oposto a perna
            "upper_arm.L": [('Y', 70), ('X', 40 * f)],
            "upper_arm.R": [('Y', -70), ('X', -40 * f)],
            "forearm.L": [('X', -80)],
            "forearm.R": [('X', -80)],
        }

    def meio(alto):
        return {
            "root": {'loc': (0, 0, 0.06 if alto else 0.0)},
            "spine": [('X', 12)], "head": [('X', -8)],
            "thigh.L": [('X', 0)], "thigh.R": [('X', 0)],
            "shin.L": [('X', 50)], "shin.R": [('X', 50)],
            "upper_arm.L": [('Y', 70)], "upper_arm.R": [('Y', -70)],
            "forearm.L": [('X', -80)], "forearm.R": [('X', -80)],
        }

    keys = [(1, passo("L", False)), (5, meio(True)),
            (9, passo("R", False)), (13, meio(True)),
            (17, passo("L", False))]
    return nova_acao(arm, nome, keys)


def anim_chute(arm, nome):
    parado = dict(BRACOS_BAIXO)
    preparo = {   # perna direita vai para tras, braco esquerdo abre
        "root": {'loc': (0, -0.05, -0.03)},
        "hips": [('Z', 20)],
        "spine": [('X', -8), ('Z', 15)],
        "thigh.L": [('X', -10)], "shin.L": [('X', 20)],
        "thigh.R": [('X', 45)], "shin.R": [('X', 95)], "foot.R": [('X', 30)],
        "upper_arm.L": [('Y', 20), ('X', -30)],
        "upper_arm.R": [('Y', -55), ('X', 35)],
        "forearm.L": [('X', -20)], "forearm.R": [('X', -30)],
    }
    contato = {
        "root": {'loc': (0, -0.15, -0.02)},
        "hips": [('Z', -5)],
        "spine": [('X', 10), ('Z', -10)],
        "thigh.L": [('X', -5)], "shin.L": [('X', 15)],
        "thigh.R": [('X', -40)], "shin.R": [('X', 25)], "foot.R": [('X', 20)],
        "upper_arm.L": [('Y', 30), ('X', 25)],
        "upper_arm.R": [('Y', -45), ('X', -30)],
        "forearm.L": [('X', -20)], "forearm.R": [('X', -30)],
    }
    seguimento = {
        "root": {'loc': (0, -0.25, 0.04)},
        "hips": [('Z', -15)],
        "spine": [('X', -5), ('Z', -20)],
        "head": [('X', 10)],
        "thigh.L": [('X', 0)], "shin.L": [('X', 10)], "foot.L": [('X', 20)],
        "thigh.R": [('X', -85)], "shin.R": [('X', 5)], "foot.R": [('X', 15)],
        "upper_arm.L": [('Y', 35), ('X', 35)],
        "upper_arm.R": [('Y', -40), ('X', -40)],
        "forearm.L": [('X', -25)], "forearm.R": [('X', -25)],
    }
    recupera = esp(parado, root={'loc': (0, -0.30, 0)},
                   **{"thigh.R": [('X', -15)], "shin.R": [('X', 25)]})
    final = esp(parado, root={'loc': (0, -0.30, 0)})
    keys = [(1, parado), (9, preparo), (14, contato), (19, seguimento),
            (26, recupera), (32, final)]
    return nova_acao(arm, nome, keys)


def anim_goleiro_parado(arm, nome):
    def pronto(desce):
        return {
            "root": {'loc': (0, 0, -0.10 - desce)},
            "spine": [('X', 20)], "head": [('X', -18)],
            "thigh.L": [('X', -35), ('Y', -10)], "thigh.R": [('X', -35), ('Y', 10)],
            "shin.L": [('X', 55)], "shin.R": [('X', 55)],
            "foot.L": [('X', -20)], "foot.R": [('X', -20)],
            "upper_arm.L": [('Y', 35), ('X', -35)],
            "upper_arm.R": [('Y', -35), ('X', -35)],
            "forearm.L": [('X', -25)], "forearm.R": [('X', -25)],
        }
    return nova_acao(arm, nome, [(1, pronto(0)), (15, pronto(0.03)),
                                 (30, pronto(0))])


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
    arm.location = loc_original
    corrigir_mtl(pasta)
    print(f"[jogador.py] {nome_arquivo}: quadros {ini}-{fim} -> {pasta} ({metodo})")
    return fim - ini + 1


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
    }
    acoes_gk = {
        "parado": anim_goleiro_parado(gk_arm, "goleiro_parado"),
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
    cena.frame_start, cena.frame_end = 1, 36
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
