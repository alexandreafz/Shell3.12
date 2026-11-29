#!/usr/bin/env python3
"""Gera res/ico/cores.svg: três lápis coloridos."""
import os

AQUI = os.path.dirname(os.path.abspath(__file__))
cores = [("#e01818", "#8a0000"), ("#20a020", "#0a5a0a"), ("#2050e0", "#0a2080")]
partes = []
for i, (c, esc) in enumerate(cores):
    x, w, topo, base = 10 + i * 16, 12, 18, 58
    partes.append(f'<path d="M{x} {topo} L{x+w/2} 4 L{x+w} {topo} Z" fill="#f2d39b" stroke="#000" stroke-width="1.2" stroke-linejoin="round"/>')
    partes.append(f'<path d="M{x+w/2-2.6} 9.3 L{x+w/2} 4 L{x+w/2+2.6} 9.3 Z" fill="{c}" stroke="#000" stroke-width="1" stroke-linejoin="round"/>')
    partes.append(f'<rect x="{x}" y="{topo}" width="{w}" height="{base-topo-6}" fill="{c}" stroke="#000" stroke-width="1.2"/>')
    partes.append(f'<rect x="{x+w*0.62}" y="{topo+0.6}" width="{w*0.3}" height="{base-topo-7.2}" fill="{esc}" opacity="0.55"/>')
    partes.append(f'<rect x="{x+1.6}" y="{topo+0.6}" width="{w*0.18}" height="{base-topo-7.2}" fill="#fff" opacity="0.35"/>')
    partes.append(f'<rect x="{x}" y="{base-6}" width="{w}" height="6" fill="#b8b8b8" stroke="#000" stroke-width="1.2"/>')
    partes.append(f'<line x1="{x}" y1="{base-3}" x2="{x+w}" y2="{base-3}" stroke="#707070" stroke-width="1"/>')
svg = ('<?xml version="1.0" encoding="UTF-8"?>\n'
       '<svg xmlns="http://www.w3.org/2000/svg" width="64" height="64" viewBox="0 0 64 64">\n'
       + "\n".join(partes) + "\n</svg>\n")
open(os.path.join(AQUI, "..", "res", "ico", "cores.svg"), "w").write(svg)
