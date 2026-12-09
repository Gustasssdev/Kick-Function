"""
arquibancada.py - Gera uma arquibancada low-poly com torcida e placas de
publicidade, e exporta como .obj estatico.

Compativel com Blender 3.6 (versao da disciplina) e 4.2.

COMO USAR
  Dentro do Blender: aba Scripting -> Open -> arquibancada.py -> Run Script
  Terminal:          blender36 --background --python arquibancada.py

ATENCAO: o script APAGA tudo o que estiver na cena antes de criar o modelo.

Saida (pasta EXPORT_DIR/arquibancada/):
  arquibancada_estrutura.obj/.mtl  degraus, parede, cobertura, placas
  arquibancada_torcida.obj/.mtl    so as pessoas (objeto separado para o
                                   codigo poder fazer a torcida "pular" com
                                   glTranslatef, sem custo de animacao)
  arquibancada.blend

Convencoes:
  - 1 unidade = 1 metro; exportacao com Y para cima e forward -Z
  - No Blender: frente da arquibancada (placas) em y = 0, degraus subindo
    para +Y, centralizada em x = 0. No OpenGL, os degraus sobem para -Z.
    Posicione e gire no codigo (ex.: uma de cada lado do campo).
"""

import bpy
import bmesh
import math
import os
import random
from mathutils import Vector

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
EXPORTAR = True
EXPORT_DIR = os.path.expanduser("~/jogo_futebol_assets")
SEMENTE = 7                 # muda a distribuicao da torcida

COMPRIMENTO = 40.0          # metros ao longo do campo (eixo X)
FILEIRAS = 7
ALTURA_DEGRAU = 0.45
PROFUNDIDADE_DEGRAU = 0.85
ESPACO_PESSOAS = 0.62       # distancia entre pessoas na fileira
OCUPACAO = 0.82             # fracao de lugares ocupados
BRACOS_PARA_CIMA = 0.30     # fracao de torcedores comemorando

# Cores das camisas da torcida (a maioria com as cores do time da casa)
CAMISAS = [((0.80, 0.08, 0.10), 5), ((0.95, 0.95, 0.95), 3),
           ((0.95, 0.80, 0.05), 1), ((0.10, 0.25, 0.70), 1),
           ((0.15, 0.15, 0.15), 1)]
PELES = [(0.95, 0.76, 0.62), (0.87, 0.64, 0.48), (0.66, 0.45, 0.32),
         (0.45, 0.30, 0.20), (0.30, 0.20, 0.14)]
CABELOS = [(0.08, 0.06, 0.04), (0.25, 0.15, 0.08), (0.70, 0.55, 0.30),
           (0.85, 0.85, 0.85)]
PLACAS = [(0.10, 0.35, 0.80), (0.95, 0.80, 0.05), (0.90, 0.35, 0.05),
          (0.10, 0.55, 0.25), (0.80, 0.08, 0.10), (0.95, 0.95, 0.95)]


# --------------------------------------------------------------------------
def limpar_cena():
    if bpy.context.object and bpy.context.object.mode != 'OBJECT':
        bpy.ops.object.mode_set(mode='OBJECT')
    for obj in list(bpy.data.objects):
        bpy.data.objects.remove(obj, do_unlink=True)
    for coll in (bpy.data.meshes, bpy.data.materials):
        for item in list(coll):
            if item.users == 0:
                coll.remove(item)


def criar_material(nome, cor):
    mat = bpy.data.materials.get(nome) or bpy.data.materials.new(nome)
    mat.diffuse_color = (cor[0], cor[1], cor[2], 1.0)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (cor[0], cor[1], cor[2], 1.0)
        bsdf.inputs["Roughness"].default_value = 0.9
    return mat


class Malha:
    """Acumula caixas num bmesh, cada uma com um material."""

    def __init__(self):
        self.bm = bmesh.new()
        self.materiais = []          # lista de (nome, cor)
        self.idx = {}

    def mat(self, nome, cor):
        if nome not in self.idx:
            self.idx[nome] = len(self.materiais)
            self.materiais.append((nome, cor))
        return self.idx[nome]

    def caixa(self, centro, tamanho, mat_i):
        tmp = bmesh.new()
        bmesh.ops.create_cube(tmp, size=1.0)
        novos = [self.bm.verts.new(Vector((v.co.x * tamanho[0] + centro[0],
                                           v.co.y * tamanho[1] + centro[1],
                                           v.co.z * tamanho[2] + centro[2])))
                 for v in tmp.verts]
        tmp.verts.index_update()
        for f in tmp.faces:
            nf = self.bm.faces.new([novos[v.index] for v in f.verts])
            nf.material_index = mat_i
            nf.smooth = False
        tmp.free()

    def objeto(self, nome):
        mesh = bpy.data.meshes.new(nome)
        self.bm.to_mesh(mesh)
        self.bm.free()
        for n, c in self.materiais:
            mesh.materials.append(criar_material(n, c))
        obj = bpy.data.objects.new(nome, mesh)
        bpy.context.scene.collection.objects.link(obj)
        return obj


def sortear_pesado(lista):
    total = sum(p for _, p in lista)
    r = random.uniform(0, total)
    for item, p in lista:
        r -= p
        if r <= 0:
            return item
    return lista[-1][0]


# --------------------------------------------------------------------------
def construir_estrutura():
    m = Malha()
    concreto = m.mat("concreto", (0.62, 0.62, 0.64))
    concreto_esc = m.mat("concreto_escuro", (0.40, 0.40, 0.43))
    assento = m.mat("assento", (0.15, 0.30, 0.65))
    metal = m.mat("metal", (0.25, 0.25, 0.28))
    cobertura = m.mat("cobertura", (0.85, 0.85, 0.88))

    recuo = 1.2                      # corredor entre placas e 1o degrau
    L = COMPRIMENTO

    # Placas de publicidade (faixa colorida a frente)
    n_placas = int(L // 5)
    larg = L / n_placas
    for i in range(n_placas):
        cor = PLACAS[i % len(PLACAS)]
        mi = m.mat(f"placa_{i % len(PLACAS)}", cor)
        x = -L / 2 + larg * (i + 0.5)
        m.caixa((x, 0.0, 0.45), (larg - 0.08, 0.12, 0.9), mi)

    # Piso do corredor
    m.caixa((0, recuo / 2 + 0.1, 0.05), (L + 2, recuo, 0.1), concreto_esc)

    # Degraus com fileira de assentos na borda de cada um
    for f in range(FILEIRAS):
        y0 = recuo + f * PROFUNDIDADE_DEGRAU
        h = (f + 1) * ALTURA_DEGRAU
        # bloco do degrau vai ate o chao (fica macico, sem buracos por baixo)
        m.caixa((0, y0 + PROFUNDIDADE_DEGRAU / 2, h / 2),
                (L, PROFUNDIDADE_DEGRAU, h),
                concreto if f % 2 == 0 else concreto_esc)
        # banco corrido
        m.caixa((0, y0 + PROFUNDIDADE_DEGRAU * 0.62, h + 0.12),
                (L - 0.4, 0.35, 0.24), assento)

    # Paredes laterais e de fundo
    y_fim = recuo + FILEIRAS * PROFUNDIDADE_DEGRAU
    h_fim = FILEIRAS * ALTURA_DEGRAU
    for s in (-1, 1):
        m.caixa((s * (L / 2 + 0.15), (y_fim + recuo) / 2, h_fim / 2 + 0.6),
                (0.3, y_fim - recuo, h_fim + 1.2), concreto_esc)
    m.caixa((0, y_fim + 0.15, (h_fim + 4.0) / 2), (L + 0.6, 0.3, h_fim + 4.0),
            concreto_esc)

    # Cobertura com pilares
    h_cob = h_fim + 4.0
    n_pil = int(L // 10) + 1
    for i in range(n_pil):
        x = -L / 2 + i * (L / (n_pil - 1))
        m.caixa((x, y_fim, h_cob / 2), (0.3, 0.3, h_cob), metal)
    prof_cob = y_fim + 1.0
    m.caixa((0, y_fim - prof_cob / 2 + 0.3, h_cob + 0.1),
            (L + 1.0, prof_cob, 0.2), cobertura)
    m.caixa((0, y_fim - prof_cob + 0.35, h_cob - 0.15),
            (L + 1.0, 0.12, 0.5), metal)   # aba frontal

    return m.objeto("arquibancada_estrutura")


def construir_torcida():
    random.seed(SEMENTE)
    m = Malha()
    recuo = 1.2
    L = COMPRIMENTO
    n_por_fileira = int((L - 1.0) // ESPACO_PESSOAS)
    total = 0
    for f in range(FILEIRAS):
        y_banco = recuo + f * PROFUNDIDADE_DEGRAU + PROFUNDIDADE_DEGRAU * 0.62
        h = (f + 1) * ALTURA_DEGRAU
        for i in range(n_por_fileira):
            if random.random() > OCUPACAO:
                continue
            x = -L / 2 + 0.5 + i * ESPACO_PESSOAS + random.uniform(-0.08, 0.08)
            y = y_banco + random.uniform(-0.05, 0.05)
            em_pe = random.random() < 0.35
            base = h + (0.30 if not em_pe else 0.05)
            alt_tronco = 0.48 if not em_pe else 0.55

            camisa = sortear_pesado(CAMISAS)
            ci = m.mat("camisa_%02d%02d%02d" % tuple(int(c * 99) for c in camisa),
                       camisa)
            pele = random.choice(PELES)
            pi = m.mat("pele_%02d%02d%02d" % tuple(int(c * 99) for c in pele), pele)
            cabelo = random.choice(CABELOS)
            hi = m.mat("cabelo_%02d%02d%02d" % tuple(int(c * 99) for c in cabelo),
                       cabelo)
            calca = m.mat("calca", (0.12, 0.14, 0.22))

            if em_pe:   # pernas visiveis entre os bancos
                m.caixa((x, y, base + 0.25), (0.26, 0.16, 0.5), calca)
                base += 0.5
            # tronco
            m.caixa((x, y, base + alt_tronco / 2), (0.36, 0.22, alt_tronco), ci)
            # cabeca + cabelo
            topo = base + alt_tronco
            m.caixa((x, y, topo + 0.13), (0.20, 0.20, 0.22), pi)
            m.caixa((x, y + 0.02, topo + 0.25), (0.21, 0.21, 0.06), hi)
            # bracos
            if random.random() < BRACOS_PARA_CIMA:
                for s in (-1, 1):
                    m.caixa((x + s * 0.21, y, topo + 0.12),
                            (0.08, 0.08, 0.50), ci)
            else:
                for s in (-1, 1):
                    m.caixa((x + s * 0.22, y, base + alt_tronco - 0.2),
                            (0.08, 0.08, 0.38), ci)
            total += 1
    obj = m.objeto("arquibancada_torcida")
    return obj, total


# --------------------------------------------------------------------------
def corrigir_mtl(pasta):
    """Ka = 35% de Kd e brilho fraco (o exportador escreve Ka = 1 e Ks = 0.5)."""
    for arq in os.listdir(pasta):
        if not arq.endswith(".mtl"):
            continue
        caminho = os.path.join(pasta, arq)
        with open(caminho) as f:
            linhas = f.readlines()
        kd, atual = {}, None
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
                ln = "Ks 0.050000 0.050000 0.050000\n"
            elif p[:1] == ["Ns"]:
                ln = "Ns 10.000000\n"
            saida.append(ln)
        with open(caminho, "w") as f:
            f.writelines(saida)


def exportar(obj, pasta):
    for o in bpy.context.scene.objects:
        o.select_set(False)
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    return exportar_obj(pasta, obj.name, animacao=False)


def main():
    limpar_cena()
    estrutura = construir_estrutura()
    torcida, n = construir_torcida()

    sol = bpy.data.objects.new("Sol", bpy.data.lights.new("Sol", 'SUN'))
    sol.rotation_euler = (math.radians(55), 0, math.radians(-30))
    bpy.context.scene.collection.objects.link(sol)
    cam = bpy.data.objects.new("Camera", bpy.data.cameras.new("Camera"))
    cam.location = (14.0, -16.0, 5.5)
    cam.rotation_euler = (math.radians(78), 0, math.radians(38))
    bpy.context.scene.collection.objects.link(cam)
    bpy.context.scene.camera = cam

    pasta = os.path.join(EXPORT_DIR, "arquibancada")
    if EXPORTAR:
        exportar(estrutura, pasta)
        exportar(torcida, pasta)
        corrigir_mtl(pasta)
    os.makedirs(pasta, exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(pasta, "arquibancada.blend"))
    tris = lambda o: sum(len(p.vertices) - 2 for p in o.data.polygons)
    print(f"[arquibancada.py] Pronto. {n} torcedores. Triangulos: estrutura "
          f"{tris(estrutura)}, torcida {tris(torcida)}. Arquivos em {pasta}")
    if EXPORTAR:
        linhas = [f"Blender {bpy.app.version_string}"]
        ok = True
        for nome in ("arquibancada_estrutura", "arquibancada_torcida"):
            obj = os.path.join(pasta, nome + ".obj")
            existe = os.path.exists(obj) and os.path.exists(obj[:-4] + ".mtl")
            if existe:
                with open(obj) as f:
                    existe = "\nf " in f.read()
            ok = ok and existe
            linhas.append(f"{nome}: {'OK' if existe else 'FALHOU'}")
        linhas.append("VERIFICACAO: " + ("OK" if ok else "FALHOU"))
        texto = "\n".join(linhas)
        print(texto)
        with open(os.path.join(pasta, "verificacao_arquibancada.txt"), "w") as f:
            f.write(texto + "\n")


main()
