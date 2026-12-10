#!/usr/bin/env python3
"""Exact integer generator for the Chen-Engel-Glotzer (2010) dimer double-lattice packing (phi = 4000/4671).

Constructed from the symmetric integer dimer D+ = T+ U T- (shared triangle (4,-2,-2), (-2,4,-2), (-2,-2,4),
apices +-(4,4,4)) and its inverted copy D- = -D+ + c, scaled by 80 so all lattice vectors and offsets
are exact integers with zero overlap.
"""
import json
import sys


def build_ceg_4000_4671():
    scale = 80
    tp = [
        [4 * scale, 4 * scale, 4 * scale],
        [4 * scale, -2 * scale, -2 * scale],
        [-2 * scale, 4 * scale, -2 * scale],
        [-2 * scale, -2 * scale, 4 * scale],
    ]
    tm = [
        [-4 * scale, -4 * scale, -4 * scale],
        [4 * scale, -2 * scale, -2 * scale],
        [-2 * scale, 4 * scale, -2 * scale],
        [-2 * scale, -2 * scale, 4 * scale],
    ]
    c = [745, 634, 1123]
    ntp = [[-v[0] + c[0], -v[1] + c[1], -v[2] + c[2]] for v in tp]
    ntm = [[-v[0] + c[0], -v[1] + c[1], -v[2] + c[2]] for v in tm]

    lattice = [
        [255, -486, 213],
        [291, 90, 573],
        [285, 294, -381],
    ]
    return {"lattice": lattice, "tetrahedra": [tp, tm, ntp, ntm]}


def main(out_path):
    data = build_ceg_4000_4671()
    with open(out_path, "w") as f:
        json.dump(data, f, separators=(",", ":"))


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "submission/packing.json")
