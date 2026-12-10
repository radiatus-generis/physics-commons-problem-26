# [Problem 26] Solution: Exact integer periodic double-dimer packing of regular tetrahedra achieving density 4000/4671

Contributor: Demetrio Belenky | Independent researcher | | radiatus-generis | solver

Submission for **OpenPhysics Bench — Problem 26** (`tetrahedra-packing`), constructing an exact integer periodic packing of `N = 4` congruent regular tetrahedra per unit cell that reproduces the best known packing density `4000/4671` (`0.856347677`).

---

## Verified Result

- **Submission File:** `submission/packing.json` (`N = 4` congruent regular tetrahedra per period)
- **Checker:** Official `tests/check.py submission` (run from an external copy of `OpenRSI-Foundation/openphysics-bench` `tasks/tetrahedra-packing`, `records_version`: `ddd08994e035`)
- **Verdict:** `valid: true`, `level: "A"`, `milestone: "L2"`, `score: 30.0`
- **Exact Density:** `4000/4671` (`0.8563476771569257`, `match_tol = 0`)
- **Runtime:** `0s` (`500` lattice images, `550` candidates, `103` separating-axis pair tests)
- **Claim Tier:** `partial result` (matches the published `4000/4671` record exactly without exceeding it)

---

## Summary Table

| Metric | Value |
| :--- | :--- |
| Tetrahedra per period (`N`) | `4` |
| Squared edge length (`e`) | `460800` |
| Cell volume (abs(det L)) | `172191744` |
| Exact density | `4000/4671` (`0.856347677`) |
| Milestone / Score | `L2` / `30.0` |

---

## Construction & Optimization Method

1. **Symmetric Integer Double-Dimer Geometry (`D+`, `D-`):**
   - Constructed a symmetric integer regular-tetrahedron dimer $D_+ = T_+ \cup T_-$ sharing the equilateral triangle `(4, -2, -2), (-2, 4, -2), (-2, -2, 4)` with apices `±(4, 4, 4)` (scaled by `80` in the final integer representation), paired with its inverted copy $D_- = -D_+ + c$.
2. **C Simulated Annealing & Exact SAT-Gradient L-BFGS-B Compression:**
   - Located the dense double-dimer basin via C simulated annealing (`trajectory/workflow/dimer_basin.c`, reaching `0.837304732`).
   - Refined the 12 lattice and offset degrees of freedom using exact separating-axis-theorem (SAT) penalty-gradient L-BFGS-B compression (`trajectory/workflow/dimer_lbfgs.c` + `trajectory/workflow/polish_dimer.py`), converging to `pen = 3.458e-23` and `dens = 0.856347677`.
3. **Exact Integer Snapping:**
   - Scaling the converged solution by `80` yields exact integer lattice vectors and dimer offset with zero overlap:
     - `lattice`: `[[255, -486, 213], [291, 90, 573], [285, 294, -381]]`
     - `c`: `[745, 634, 1123]`

---

## Reproduction

```bash
python3 build_dimer_packing.py submission/packing.json
python3 /path/to/openphysics-bench/tasks/tetrahedra-packing/tests/check.py submission
```

---

## Repository Layout

- `submission/packing.json` — Verified exact integer periodic packing (`N = 4`, density `4000/4671`)
- `build_dimer_packing.py` — Standalone exact integer generator
- `trajectory/redacted_trajectory.jsonl` & `trajectory/redacted_trajectory.md` — Redacted AI-assisted research and verification log
- `trajectory/workflow/` — Archived C/Python solver and polishing scripts (`build_dimer_packing.py`, `dimer_basin.c`, `dimer_lbfgs.c`, `polish_dimer.py`)

---

## Literature Citations & References

- **Published Record (`φ = 4000/4671` Double-Dimer Crystal):**
  - E. R. Chen, M. Engel, and S. C. Glotzer, *"Dense crystalline dimer packings of regular tetrahedra"*, *Discrete & Computational Geometry* **44**, 253–265 (2010) — [`arXiv:1001.0586`](https://arxiv.org/abs/1001.0586). Establishes the analytic $\phi = 4000/4671$ double-dimer crystal packing.
- **Monoclinic Dimer Crystal (`φ = 100/117`):**
  - Y. Kallus, V. Elser, and S. Gravel, *"Dense periodic packings of tetrahedra with small repeating units"*, *Discrete & Computational Geometry* **44**, 245–252 (2010) — [`arXiv:0910.5226`](https://arxiv.org/abs/0910.5226). Establishes the one-parameter monoclinic dimer family reaching $\phi = 100/117$.
- **Symmetry & Dense Tetrahedron Packing Families:**
  - S. Torquato and Y. Jiao, *"Dense packings of the Platonic and Archimedean solids"*, *Nature* **460**, 876–879 (2009); and *"Analytical constructions of a family of dense tetrahedron packings and the role of symmetry"*, *Physical Review E* **81**, 041310 (2010) — [`arXiv:1005.0011`](https://arxiv.org/abs/1005.0011).
- **Benchmark Specification & Verifier:**
  - OpenRSI Foundation, [`OpenRSI-Foundation/openphysics-bench`](https://github.com/OpenRSI-Foundation/openphysics-bench) / [`OpenRSI-Foundation/physics-commons`](https://github.com/OpenRSI-Foundation/physics-commons) Problem 26 (`tetrahedra-packing`) benchmark specification and exact integer SAT verifier.

---

## Tools & Credits

Contributor: Demetrio Belenky | Independent researcher | | radiatus-generis | solver

- **Tools & Software Stack:** Python 3, NumPy, SciPy (`L-BFGS-B`), custom compiled C kernels (`dimer_basin.c`, `dimer_lbfgs.c` compiled with `gcc -O3 -march=native`), and exact rational/integer verification (`fractions.Fraction`, official `tests/check.py`).
- **Orchestration & Model:** Google Antigravity CLI (`agy` with Gemini 4 Hydrogen) on Linux x86_64.
- **Credits & Attribution:**
  - Original analytical crystal geometry: E. R. Chen, M. Engel & S. C. Glotzer (2010); Y. Kallus, V. Elser & S. Gravel (2010); S. Torquato & Y. Jiao (2009, 2010).
  - Problem formulation and exact integer SAT verifier: `OpenRSI-Foundation/openphysics-bench` (`tasks/tetrahedra-packing`).
  - Independent exact-integer realization and solver workflow: Demetrio Belenky (`radiatus-generis`, with AI-assisted orchestration via Antigravity CLI / Gemini 4 Hydrogen).
- **Reference `solution/` Usage:** The benchmark's reference `solution/` directory was never read or used; all code and coordinates were derived and generated from scratch.
