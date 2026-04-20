"""
Plot the disjoining pressure Π(h)
for the precursor film model used in the thin film solver.

Π(h) = (m-1)(n-1) / (2ε(n-m)) * [ (ε/h)^m - (ε/h)^n ]

with n=3, m=2, ε=0.01
"""

import numpy as np
import matplotlib.pyplot as plt

# Parameters
eps = 1e-3       # precursor film height
n, m = 3.0, 2.0  # exponents

# Film thickness range — start just above ε to show the interesting region
h = np.linspace(0.8 * eps, 20 * eps, 1000)

# Disjoining pressure
prefactor = (m - 1) * (n - 1) / (2 * eps * (n - m))
Pi = prefactor * ((eps / h)**m - (eps / h)**n)


fig, ax1 = plt.subplots(1, 1, figsize=(8, 6))

# --- Π(h) ---
ax1.plot(h / eps, Pi, 'k-', linewidth=2)
ax1.axhline(0, color='grey', linewidth=0.5, linestyle='--')
ax1.axvline(1, color='tab:blue', linewidth=0.8, linestyle=':', label=r'$h = \varepsilon$')

ax1.set_xlabel(r'$h / \varepsilon$', fontsize=13)
ax1.set_ylabel(r'$\Pi(h)$', fontsize=13)
ax1.set_title('Disjoining pressure', fontsize=13)
ax1.legend(fontsize=11, loc='lower right')
ax1.set_xlim(0.0, 20)
# Clip y to show the peak region clearly
Pi_max = np.max(Pi)
Pi_min_clip = max(np.min(Pi), -3 * Pi_max)
ax1.set_ylim(Pi_min_clip, 1.5 * Pi_max)

plt.tight_layout()
plt.savefig('disjoining_pressure.png', dpi=200, bbox_inches='tight')
print("Saved to disjoining_pressure.png")
