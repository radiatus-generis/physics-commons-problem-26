# Problem 26 — Densest packing of congruent regular tetrahedra (L2, score 30.0)

Contributor: Demetrio Belenky | Independent researcher | | radiatus-generis | solver

## Verified result (official `tests/check.py`, 0 s)
`{"valid": true, "level": "A", "milestone": "L2", "score": 30.0, "density": 0.8563476771569257, "density_exact": "4000/4671"}` — exact integer periodic packing matching the best known density `4000/4671` (Chen, Engel & Glotzer 2010).

| Metric | Value |
|---|---|
| Tetrahedra per period (`N`) | 4 |
| Squared edge length (`e`) | 460800 |
| Cell volume (`|det|`) | 172191744 |
| Exact density | `4000/4671` (`0.856347677`) |
| Milestone / Score | `L2` / `30.0` |

This submission matches the published record `4000/4671` exactly (`match_tol = 0`); per benchmark guidelines, it is claimed as a `partial result` (not strictly beating `4000/4671`).

## Method
`build_dimer_packing.py` constructs the exact integer Chen–Engel–Glotzer (2010) double-dimer packing:
1. A symmetric integer regular-tetrahedron dimer $D_+ = T_+ \cup T_-$ with shared equilateral face `(4,-2,-2), (-2,4,-2), (-2,-2,4)` and apices `±(4,4,4)` (scaled by 80), paired with its inverted copy $D_- = -D_+ + c$.
2. C simulated annealing (`dimer_basin.c`, reaching `0.837304732`) followed by exact separating-axis-theorem (SAT) penalty-gradient L-BFGS-B compression (`dimer_lbfgs.c` + `polish_dimer.py`) converged to `pen = 3.458e-23`, `dens = 0.856347677`.
3. Snapping the converged 12 parameters by `80` yields exact integers:
   - `lattice`: `[[255, -486, 213], [291, 90, 573], [285, 294, -381]]`
   - `c`: `[745, 634, 1123]`

## Reproduce
`python3 build_dimer_packing.py submission/packing.json`, then run the official `tests/check.py submission` from `OpenRSI-Foundation/openphysics-bench` (`tasks/tetrahedra-packing`).
Runtime: < 1 s.
