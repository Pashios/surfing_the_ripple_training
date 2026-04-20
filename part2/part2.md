# Session 2 — The Thin Film Solver

## 1. From Diffusion to Thin Films

In Session 1 we solved the diffusion equation, a second-order parabolic PDE
that smooths a Gaussian bump using Basilisk's implicit multigrid solver. Now we
move to a more challenging regime: **thin film flows** governed by the long-wave
(lubrication) approximation.

![drop](.assets/drop.png =x250)

Within the long-wave limit, thin film flow can be described via a fourth-order
*nonlinear* parabolic differential equation.

$$
 \partial_t h + \nabla \cdot \left\{ h^3 \left[ \nabla \left( \nabla^2 h - \Pi(h,\mathbf{x}) - \cos\phi\, Bo\, h \right) + \frac{Bo \sin\phi}{\tan\alpha_s} \mathbf{e}_x \right] \right\} = 0,
$$

where $h(\mathbf{x}, t)$ is the film thickness,
$\nabla$ is the gradient operator,
and $\Delta = \nabla \cdot \nabla$ is the Laplace operator.

Recall that in Session 1, the diffusion equation

$$\theta\,\partial_t f = \nabla\!\cdot(D\nabla f) + \beta f + r$$

was rewritten as a generalised Poisson–Helmholtz equation and solved with
Basilisk's linear multigrid solver. Here we face a **biharmonic** equation
(fourth-order, via $\nabla \Delta h$) with a **nonlinear** mobility $h^3$.
This means that:

1. we(Basilisk) do not have a solver that can handle such derivatives
1. we cannot hand it directly to a linear solver

### What are the main *numerical* challenges?

| Challenge | Effect |
| --------- | ----------- |
| Fourth-order derivatives | Timestep scales with $\Delta x^4$ |
| Degenerate PDE | $h < 0$ make no sense |
| Strong nonlinearity $h^3$ | Requires Newton linearisation at each timestep |
| Stiff disjoining pressure | $\Pi(h) $  blows up as $h \to 0$ |
| Multiple scales | Film thickness $\varepsilon \ll 1$ alongside $O(1)$ droplet heights |

Since Basilisk does not ship a generalised biharmonic solver we built one.
We follow the `diffusion.c` example to try to use as much infrastructure as possible.
To handle the nonlinearity we include the *linear* biharmonic solver inside a
Newton loop, i.e. we solve a linear approximation of the thin film equation
multiple times within each timestep.

The solver is provided locally in `thin_film/` and is also available
on GitHub:

> **Source code:** `thin_film/` (local)
>
>[github.com/Pashios/surfing\_the\_ripple\_training](https://github.com/Pashios/surfing_the_ripple_training)
>
> [github.com/wettinghydro/thin\_film\_solver\_Basilisk (might require some adjustments as it is based on an older Basilisk version)](https://github.com/wettinghydro/thin_film_solver_Basilisk)
>
> [Journal article](https://doi.org/10.1007/s00162-025-00757-x)

---

## 2. The Precursor Film Model

To handle the moving contact line singularity, we use a **precursor film model
(PFM)**. Instead of tracking a sharp contact line, we assume a thin precursor
film of height $\varepsilon \ll 1$ covers the entire substrate. The droplet
sits on top of this film.

The **disjoining pressure** is only active near the contact line ($h \approx \varepsilon$):

$$
\Pi(h,\mathbf{x}) = \theta^{2}(\mathbf{x}) \frac{(m-1)(n-1)}{2\varepsilon (n-m)} \left[ \left( \frac{\varepsilon}{h} \right)^{m} - \left( \frac{\varepsilon}{h} \right)^{n} \right],
$$

with exponents $n > m$ (typically $n = 3$, $m = 2$):

<!--- 
- The $m$-exponent term: attractive forces (van der Waals)
- The $n$-exponent term: short-range repulsive forces

Key properties:

- $\Pi(\varepsilon) = 0$ — zero pressure at the precursor film
- $\Pi(h) \to 0$ as $h \to \infty$ — no effect far from the substrate
- A pressure peak in between drives spreading
--->

![Disjoining pressure](.assets/disjoining_pressure.png =x350)

## 3. A brief intro to the thin film solver

### The generalised linear biharmonic solver

The biharmonic equivalent of the Poisson–Helmholtz equation is:

$$
\nabla\!\cdot\!\left(B\,\nabla\nabla^2 f^{n+1}\right) + \nabla\!\cdot\!(D\,\nabla f^{n+1}) + \left(\beta - \frac{\theta}{\Delta t} \right)f^{n+1} = -\frac{\theta}{\Delta t}\,f^{n} - r
$$

By defining $B$, $D$, $\beta$, $\theta$ and $r$ we can solve any equation
of this form. In our case the coefficients depend on $f$ itself (via $h^3$),
so we need to recompute them within each timestep until convergence. This
introduces additional terms from the linearisation, but the key advantage is
that we can reuse all of Basilisk's multigrid infrastructure.

### Newton iterations

The nonlinear solve works as follows:

1. Start from the current solution $h^n$
2. Compute the coefficients $B$, $D$, etc. from $h^n$
3. Solve the linearised biharmonic problem using the multigrid solver to obtain $\tilde{h}$
4. If $\|\tilde{h} - h^n\| > \texttt{tolNewton}$, update $h^n \leftarrow \tilde{h}$ and go to step 2
5. Otherwise, accept $\tilde{h}$ as $h^{n+1}$ and advance to the next timestep

### Adaptive time stepping

There is no CFL criterion for this implicit solver. Instead, we monitor how
many multigrid iterations the Newton loop requires. When this count is low
the linearisation is accurate and we can increase $\Delta t$; when it is
high we reduce $\Delta t$.

![Adaptive Timestep](.assets/adaptivedt.png =x250)

### Performance

We check the performance of the code and how it scales. In Basilisk we can easily check between uniform and adaptive meshes by changing the grid header.

![Performance](.assets/performance.png =x250)

> Any idea why the adaptive case plateaus?

### Extensions

To include additional physics, we only need to determine how the coefficients
$B$, $D$, $r$, $\theta$, $\beta$ change, the solver structure should mostly stay the same. The code already supports several physics modules, each activated by a compile flag:

1. Inclination — gravity-driven flow (`-DINCLINED`)
2. External forces — substrate vibrations (`-DFORCING`)
3. Thermal effects — evaporation/condensation (`-DEVAPORATION`), see also [this article](https://doi.org/10.1016/j.ijft.2024.100782)
4. Substrate roughness — topographic features (`-DROUGH`)
5. Substrate heterogeneities — spatially varying contact angle  (always active)

### Summary

| Feature | Description |
| ------- | ----------- |
| **Generalised biharmonic MG solver** | Variable-coefficient biharmonic + gradient + advection terms, solved with a 13-point stencil on Basilisk's multigrid |
| **Newton linearisation** | Full Jacobian linearisation of $h^3$ nonlinearity; typically converges in 2–4 iterations |
| **Adaptive time-stepping** | $dt$ increases when MG converges easily, decreases when it struggles — no manual CFL tuning needed |
| **BDF1 / adaptive BDF2** | First- or second-order implicit time integration; BDF2 enabled via `-DBDF2` |
| **Modular physics** | Disjoining pressure, inclination, evaporation, roughness, substrate vibrations — each activated by a compile flag |
| **Heterogeneous substrates** | Spatially varying contact angle field $\theta(\mathbf{x})$ for chemical patterning |
| **Parallel execution** | OpenMP (default) or MPI (`-D_MPI=1`) |
| **Adaptive mesh refinement** | Switch from `grid/multigrid.h` to `grid/quadtree.h` |

All data needed by the multigrid solver is bundled in a single struct whose
fields map directly onto the coefficients in the equation above:

> More details in [part2_extra.md](part2_extra.md)

## 4. The Code

The solver code is provided locally in the `thin_film/` directory.
Each simulation case is self-contained with its own `thinFilm.c` and a
`utils/` folder containing the solver headers. The only files you need to
know about are:

| File | What it does |
| ---- | ------------ |
| `thinFilm.c` | Your simulation: domain, BCs, initial conditions, output |
| `parameters.dat` | The default file that can be used to define the problem. A configuration file that can be read without the need to recompile. |
| `utils/` | Directory containing utility/auxilliary functions and abstractions. Modify when extending. |
| `compile.sh` | Compilation script. Similar to a `Makefile` but with some predefined flags.  |

---

## 5. Compilation and Running

### Basic compilation

```bash
./compile.sh thinFilm.c
```

This compiles with OpenMP by default. The executable is `run.exe`.

### Compilation flags

| Flag | Effect |
| ---- | ------ |
| `-DBDF2` | 2nd-order time integration |
| `-DINCLINED` | Include gravity/inclination effects |
| `-DEVAPORATION` | Include thermal effects |
| `-DROUGH` |  Include substrate roughness |
| `-DPRINT` | Output flow fields in Python-compatible format for adaptive meshes (Binary)|
| `-D_MPI=1` | MPI parallelisation (replaces OpenMP) |

> [!NOTE]
> If OpenMP is not available on your system, remove the `-fopenmp` flag from
> `compile.sh`.

Example with BDF2 and binary data output:

```bash
./compile.sh thinFilm.c -DBDF2 -DPRINT
```

### Running

```bash
./run.exe 2> log.err                    # with compiled-in defaults
./run.exe parameters.dat 2> log.err     # with parameter file
```

## 6. `thinFilm.c` and `parameters.dat`

A simulation can be configured in two ways: by editing `thinFilm.c` directly,
or by providing a `parameters.dat` file at runtime. The advantage of the
configuration file is that you can reuse the same compiled executable for
different physical parameters without recompiling.

### The `parameters.dat` configuration file

All physical parameters can be set from a single input file —
`parameters.dat`. The solver reads it at startup via `setupFromFile()` and
overrides the compiled-in defaults:

```text
# -------------------------------
# -------General Constants-------
# -------------------------------
# 1. Precursor film height (precFilm)
0.003
# 2. Mobility exponent n
3
# 3. Interaction exponent m
2
# -------------------------------
# -----Inclination Constants-----
# -------------------------------
# 1. Bond number
1.2
# 2. Substrate Angle (Degrees)
15
# 3. Contact Angle (Degrees)
45
# -------------------------------
# -----Vibration Constants-----
# -------------------------------
# 1. Vibration amplitude
0
# 2. Force Angle ψ (Degrees)
0
# 3. Force Period
0
# -------------------------------
# -----Evaporation Constants-----
# -------------------------------
# 1. kappa
0.1
# 2. delta
0.01
# 3. Evaporation factor (E)
0.1
# -------------------------------
# -----Simulation Parameters-----
# -------------------------------
# 1. Tend
5
# 2. Level Min
5
# 3. Level Max
5
# -------------------------------
# ----Heterogeneity Parameters---
# -------------------------------
# 0-7. Parameters (same line)
# 1.p0 2.p1 3.p2 4.p3 5.p4 6.p5 7.p6 8.p7
0 0 0.31 0.25 8.0 7.0 0.018 0.60
```

> More details in [part2_extra.md](part2_extra.md)

This means you can explore different physical regimes without touching the source code.
Just edit `parameters.dat` and re-run.

### Physical parameters (compiled-in defaults)

These are the default values that `parameters.dat` can override:

```c
double precFilm = 1.e-2;   // precursor film height ε
double n = 3.0, m = 2.0;   // disjoining pressure exponents
```

For inclined substrates (active when compiled with `-DINCLINED`):

```c
double bond = 3.75;          // Bond number
double inclineA_d = 40.;     // inclination angle (degrees)
double contactA_d = 45.0;    // equilibrium contact angle (degrees)
```

### Numerical parameters

```c
double maxDT = 1.e-2, minDT = 1.e-7;  // timestep bounds
double Tend = 0.025;                    // simulation end time
double tolMG = 1.e-4;                  // multigrid tolerance
double tolNewton = 1.e-10;             // Newton convergence tolerance
int nitermax = 10;                     // max Newton iterations
```

### Main function

```c
int main (int argc, char *argv[])
{
  setupFromFile(&argc, argv);  // read parameters.dat if provided

  foreach_dimension()
    periodic(right);           // periodic boundary conditions

  L0 = 2.0;                   // domain size
  origin(-0.5*L0, -0.5*L0);   // centre the domain

  init_grid(1 << LEVEL_MAX);  // 2^LEVEL_MAX cells per side

  run();
}
```

### Initialization - h and $\theta(x)$

```c
event init (t = 0)
{
  foreach() {
    h[] = precFilm;     // start with precursor film everywhere
    hamaker[] = 1.0;    // homogeneous substrate
  }

  // Place a paraboloid droplet
  struct ContactLineInitializer cli1 = {.r = 0.3, .c = {.x = 0., .y = 0.}};
  simpleParapoloidInitialization(fp, cli1);

  // Apply heterogeneity from parameters.dat (p0–p7)
  defaultHeterogeneityExpression(&c_Ham);
}
```

The `ContactLineInitializer` struct defines a droplet by its radius `r`,
centre `c`, and optional amplitude `a` (defaults to `r/2`). The
initialisation function sets:

$$
h = \max\left(\varepsilon,\; A\left(1 - \frac{\|\mathbf{x} - \mathbf{c}\|^2}{r^2}\right)\right)
$$

## 7. Physical extensions

Each physics module is toggled by a compile flag and tuned from
`parameters.dat`.

### Heterogeneity (always active)

Substrate chemical heterogeneity is defined based on the contact angle $\theta({x})$ , $\tilde{\Pi}(\mathbf{x}, h) = \theta^2({x}) \, \Pi(h)$

$\theta = 1$ homogeneous; $\theta > 1$ more hydrophobic.

A default parametric expression in `parameters.dat` ($p_0$–$p_7$):

$$
\theta^2({x}) = 1 + p_0 \tilde{x} + p_1 \tilde{y}
 + p_2 \tanh\!\left[p_3 \cos\!\left(p_4 \pi (\ldots)\right)
 \cos\!\left(p_5 \pi \tilde{x}\right)\right]
$$

defined in `thinFilm.c` using `heterogeinity()`;

### Inclination (`-DINCLINED`)

Adds gravity-driven flow along the substrate:

$$
\nabla \cdot \left( h^3 B_o \cos\phi\, \nabla h \right)
 + \partial_{x_1}\!\left( \tfrac{B_o \sin\phi}{\tan\alpha_s}\, h^3 \right) = 0
$$

with Bond number $B_o$, inclination $\phi$ and equilibrium contact angle
$\alpha_s$.

### Evaporation (`-DEVAPORATION`)

$$
\mathcal{J} = \frac{\mathcal{E} - \delta(\Delta h - \Pi(h))}{\mathcal{K} + h}
$$

with `kappa` ($\mathcal{K}$), `delta` ($\delta$), `Efactor` ($\mathcal{E}$).

#### Other

- **Substrate vibrations** (`-DFORCING`): periodic body forcing set via
  `rvib`, `psiA_d`, `Tper`.
- **Roughness** (`-DROUGH`): topographic features via
  `roughness(true, expr)`.

# Test Cases

The remaining sections walk through four test cases. Each uses the same `thinFilm.c` skeleton and requires minor modifications.

To run a case, `cd` in and:

```bash
./launch.sh                        # compiles with the right flags
./run.exe parameters.dat > log.out 2> log.err
```

> To create a new case directory from scratch:
>
> ```bash
> cp -r thin_film/ part2/case_new/
> ```

| Case | Physics active | Compile flags |
| ---- | -------------- | ------------- |
| 1 | heterogeneity | `-DBDF2` |
| 2 | heterogeneity + inclination | `-DBDF2 -DINCLINED` |
| 3 | evaporation (homogeneous) | `-DBDF2 -DEVAPORATION` |
| 4 | heterogeneity + inclination + evaporation, multi-droplet | `-DBDF2 -DINCLINED -DEVAPORATION` |

---

## 8. Case 1 — Sessile droplet on a complex Hamaker field

**Key settings** (from `case1/parameters.dat`):

| Parameter | Value | Role |
| --- | --- | --- |
| $p_0$–$p_7$ | `0.0 0.1 0.81 1.15 8.0 7.0 0.018 0.60` | stripe pattern |

**Initial condition** (in `thinFilm.c`):

```c
struct ContactLineInitializer
  cli1 = {.r = 0.5, .a = 0.7, .c = {.x = 0.0, .y = 0.0}};
simpleParapoloidInitialization(fp, cli1);
```

> `sum(h*Omega)` is conserved

---

## 9. Case 2 — Droplet sliding down an inclined heterogeneous plane

**Key settings** (from `case2/parameters.dat`):

| Parameter | Value | Role |
| --- | --- | --- |
| Bond $B_o$ | 3.5 | strong gravity |
| Substrate angle $\phi$ | 25° | tilt |
| Contact angle $\alpha_s$ | 15° | shallow equilibrium angle |

## 10. Case 3 —  Evaporating droplet

**Key settings** (from `case3/parameters.dat`):

| Parameter | Value | Role |
| --- | --- | --- |
| `kappa` ($\mathcal{K}$) | 0.5 | kinetic resistance |
| `delta` ($\delta$) | 0.01 | Kelvin (curvature) effect |
| `Efactor` ($\mathcal{E}$) | 0.8 | **strong** evaporation |
| $p_0$–$p_7$ | all zero | homogeneous substrate |

**Initial condition:** large droplet
`{.r = 0.8, .a = 1.2, .c = {0, 0}}`.

## 11. Case 4 — Multi-droplet ensemble on a patterned inclined substrate

**Key settings** (from `case4/parameters.dat`):

| Parameter | Value |
| --- | --- |
| Domain $L_0$ | 7.0 |
| Bond, $\phi$, $\alpha_s$ | 2.2, 25°, 25° |
| `Efactor` | 0.01 |
| $p_0$–$p_7$ | `0.0 0.1 0.81 1.15 8.0 7.0 0.018 0.60` |

**Initial condition** — five droplets via an array:

```c
ContactLineInitializer cls[] = {
  {.r = 0.35, .c = {.x = -1.5,  .y = -1.5}},
  {.r = 0.75, .c = {.x = -1.25, .y =  0.5}},
  {.r = 0.15, .c = {.x =  0.25, .y =  0.25}},
  {.r = 0.50, .c = {.x =  1.3,  .y =  1.3}},
  {.r = 0.85, .c = {.x =  1.4,  .y = -1.4}},
};
int sizeCL = sizeof(cls) / sizeof(cls[0]);
initializeInputDrops(cls, sizeCL);
```
