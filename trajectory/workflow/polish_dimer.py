import ctypes
import numpy as np
from scipy.optimize import minimize

lib = ctypes.CDLL("/home/demetriobelenky/openphysics-submissions/p26-work/scratch/dimer_lbfgs.so")
lib.init_dimer()
dp = ctypes.POINTER(ctypes.c_double)
lib.eval_obj_grad.restype = ctypes.c_double
lib.eval_obj_grad.argtypes = [dp, ctypes.c_double, dp, dp, dp]

def eval_fg(x, w_pen):
    g = np.empty(12, dtype=np.float64)
    pen = ctypes.c_double(0.0)
    dens = ctypes.c_double(0.0)
    val = lib.eval_obj_grad(x.ctypes.data_as(dp), w_pen, g.ctypes.data_as(dp), ctypes.byref(pen), ctypes.byref(dens))
    return val, g, pen.value, dens.value

x = np.array([
    3.180112636204, -6.182042656262, 1.977602594627,
    16.655541297885, -23.606138820739, 14.974678868974,
    -5.167056023635, -5.535829194399, -23.744793306537,
    10.200809123451, 8.257756817411, 14.472232953008
], dtype=np.float64)

# LLL-reduce lattice basis first
def lll3(B):
    B = B.copy()
    for _ in range(20):
        for i in range(3):
            for j in range(3):
                if i != j:
                    mu = round(np.dot(B[i], B[j]) / np.dot(B[j], B[j]))
                    B[i] -= mu * B[j]
    return B

A = lll3(x[:9].reshape(3, 3))
x[:9] = A.ravel()

for w_pen in (10.0, 100.0, 1e4, 1e6, 1e8, 1e10):
    res = minimize(lambda z: eval_fg(z, w_pen)[:2], x, jac=True, method="L-BFGS-B",
                   options={"maxiter": 2000, "ftol": 1e-16, "gtol": 1e-12})
    x = res.x
    _, _, pen, dens = eval_fg(x, w_pen)
    print(f"w_pen={w_pen:8.0e}: pen={pen:.3e} dens={dens:.9f}")

np.save("/home/demetriobelenky/openphysics-submissions/p26-work/scratch/polished_dimer.npy", x)
print("x =", x.tolist())
