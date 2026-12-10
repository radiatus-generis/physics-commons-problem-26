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

## Trajectory & Provenance

- **Reference `solution/` Usage:** The benchmark's reference `solution/` directory was never read or used; all code and coordinates were derived and generated from scratch.
- **Workflow:** Human-in-the-loop orchestration with AI coding agents (`agy` / Gemini 4 Hydrogen) and custom C/Python SAT optimization on Linux x86_64.

---

## References

- E. R. Chen, M. Engel, and S. C. Glotzer (2010), "Dense Crystalline Dimer Packings of Regular Tetrahedra," *Discrete & Computational Geometry* **44**, 253–280 (`arXiv:1001.0586`)
- Y. Kallus, V. Elser, and S. Gravel (2010), "A Dense Periodic Packing of Regular Tetrahedra," *Discrete & Computational Geometry* **44**, 245–252 (`arXiv:0910.5226`)
- S. Torquato and Y. Jiao (2010), "Exact constructions of a family of dense periodic packings of tetrahedra," *Physical Review E* **81**, 041310 (`arXiv:1005.0011`)
- `OpenRSI-Foundation/openphysics-bench` (`tasks/tetrahedra-packing`)
