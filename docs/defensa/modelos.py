"""Genera las figuras de las naves para la presentación a partir de los OBJ y MTL del juego."""
from pathlib import Path
from PIL import Image, ImageDraw
import numpy as np

project = Path(__file__).resolve().parents[2]
work = project / 'build' / 'figuras'
models = project / 'Recursos_Galaga3D' / 'modelos'

def unit(v):
    a = np.array(v, dtype=float)
    return a / np.linalg.norm(a)

def render_model(stem, camera_direction, filename, width, height):
    colors, vertices, faces = {}, [], []
    for row in (models / (stem + '.mtl')).read_text().splitlines():
        p = row.split()
        if p and p[0] == 'newmtl':
            mat = p[1]
        if p and p[0] == 'Kd':
            colors[mat] = np.array(p[1:4], dtype=float)
    for row in (models / (stem + '.obj')).read_text().splitlines():
        p = row.split()
        if not p:
            continue
        if p[0] == 'v':
            vertices.append([float(n) for n in p[1:4]])
        elif p[0] == 'usemtl':
            mat = p[1]
        elif p[0] == 'f':
            faces.append(([int(x.split('/')[0])-1 for x in p[1:]],mat))
    vertices = np.array(vertices)
    camera = unit(camera_direction)
    right = unit(np.cross([0,0,1], camera))
    up = unit(np.cross(camera, right))
    coords = np.array([vertices @ right, -vertices @ up]).T
    scale = min((width-18)/np.ptp(coords[:,0]), (height-18)/np.ptp(coords[:,1]))
    coords = (coords - (coords.min(axis=0)+coords.max(axis=0))/2)*scale + [width/2,height/2]
    light = unit([-.45,-.48,.9])
    out = Image.new('RGBA',(width*2,height*2))
    draw = ImageDraw.Draw(out)
    for ids, mat in sorted(faces, key=lambda f: vertices[f[0]].mean(axis=0) @ camera):
        vs = vertices[ids]
        n = np.cross(vs[1]-vs[0], vs[2]-vs[0])
        if np.linalg.norm(n) < 1e-10:
            continue
        n = unit(n)
        if n @ camera < 0:
            n = -n
        rgb = np.clip(colors[mat]*(.62+.42*max(0,n @ light))*255,0,255).astype(int)
        draw.polygon([tuple(pt*2) for pt in coords[ids]], fill=tuple(rgb)+(255,))
    out.resize((width,height),Image.Resampling.LANCZOS).save(work / filename)


if __name__ == "__main__":
    work.mkdir(parents=True, exist_ok=True)
    render_model('jefe_acorazado',[0,-1,.14],'jefe.png',1200,560)
    render_model('enemigo_abeja',[0,-.05,1],'abeja.png',300,300)
    render_model('nave_flecha',[0,-.05,1],'piloto.png',300,300)
