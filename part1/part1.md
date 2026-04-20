# Session 1 — Basilisk from Zero to Running

## 1. What is Basilisk?

Basilisk is a **free, open-source framework** for solving partial differential
equations (PDEs) on adaptive Cartesian meshes.

**Website:** [basilisk.fr](http://basilisk.fr/)

Basilisk is *not* a black-box CFD package like OpenFOAM, ANSYS Fluent, or COMSOL.
You don't fill in a GUI and click "solve." Instead, you **write the program
yourself** using a C-based domain-specific language — and you get full control
over:

- Which equations are solved
- How they are discretised
- How fields are initialised
- When and what outputs are produced
- How the mesh adapts to the solution

---

## 2. Why Basilisk for Thin-Film and Free-Surface Flows?

Extensive research on interfacial and free-surface flows has been done in
Basilisk/Gerris. The methods and tools are very mature and flexible. A lot
of the abstraction is hidden to the everyday user making it easy to get going.

Example built-in tools/solvers that can be used:

- **Saint-Venant (shallow water) equations** solver
- **Navier–Stokes with VOF:** two-phase flows with surface tension
- **Height functions:** for accurate curvature calculations (vital for surface tension)
- **Adaptive mesh refinement (AMR):** quad/octree grids that refine while solving
- **Native multigrid solver:** *best* linear iterative solver
- **Hidden scalable parallelism:** no need to do low-level parallel programming
- **Boundary condition implementation**

Apart from full NS simulations ([sessile2D](https://basilisk.fr/src/test/sessile.c), [sessile3D](https://basilisk.fr/src/test/sessile3D.c)), users can extend the modular architecture to easily implement custom solvers that uses inherits Basilisk's grid infrastructure, time-stepping, linear solvers, AMR capabilities, etc.

<!---
In Session 2 we will focus on the non-dimensional thin-film equation.
Its general form is:

$$
\frac{\partial h}{\partial t} + \nabla \cdot \left(\nabla\mathcal{F}(h, \nabla^2 h)\right) + \mathcal{J}(h, \nabla^2 h) = 0
$$

The numerical challenges include:

- Lots of gradients — fourth-order derivatives are not easy to handle.
- Nonlinearity and source terms.
- The disjoining pressure term, which is very stiff:
  $\Pi(h,x) = c\left[\left(\frac{\varepsilon}{h}\right)^m - \left(\frac{\varepsilon}{h}\right)^n\right]$
--->

---

## 3. The Basilisk C Language

Basilisk programs are written in **Basilisk C**, essentially the C language with
additional features and conveniences that are necessary when solving PDEs
numerically.

The preprocessor `qcc` takes what we write in Basilisk C and translates it into
code that can be read by a standard C compiler (gcc).

### Compilation workflow

```Bash
your_code.c  →  qcc (preprocessor)  →  _your_code.c  →  gcc  →  executable
# [Basilisk C]  →  [translate to C]  →  [C99]  →  [compile to binary]  →  executable
```

In practice:

```bash
qcc your_code.c -o your_code -lm -disable-dimensions
./your_code
```

The `-lm` links the math library (needed for `exp()`, `sqrt()`, `pi`, `sin()`).

For parallel runs:

When using shared memory architecture ([OpenMP](https://en.wikipedia.org/wiki/OpenMP)):

```bash
qcc -fopenmp your_code.c -o your_code -lm -disable-dimensions
./your_code
```

When using distributed memory architecture ([MPI](https://en.wikipedia.org/wiki/Message_Passing_Interface)):

```bash
CC99='mpicc -std=c99' qcc -D_MPI=1 your_code.c -o your_code -lm -disable-dimensions
mpirun -np 4 ./your_code
```

---

## 4. Hello Basilisk Program

> **Hands-on exercise.** Creating and running the first Basilisk C code.

Create a folder named `hello`

```bash
mkdir hello
cd hello

# vi hello_basilisk.c
```

### `hello_basilisk.c`

```c
#include "grid/cartesian.h"
#include "run.h"

scalar h[];

int main() {
  init_grid(16);
  run();
}

event defaults (i = 0) {
  foreach()
    h[] = 1.0;
}

event output (i = 0) {
  foreach()
    fprintf(stdout, "%g %g %g\n", x, y, h[]);
}
```

Compile and run:

```bash
qcc hello_basilisk.c -o hello -lm -disable-dimensions
./hello > output.dat
```

### What just happened?

Let's break this down line by line.

| Line / block | Meaning |
| ------------- | --------- |
| `#include "grid/cartesian.h"` | Use a regular (non-adaptive) Cartesian grid |
| `#include "run.h"` | Pull in the time-stepping / event-loop machinery |
| `scalar h[]` | Declare a scalar field called `h` on the grid |
| `init_grid(16)` | Create a 16×16 grid on the unit square [0,1]² |
| `run()` | Start the event loop |
| `event defaults (i = 0)` | This event happens once, at iteration `i=0` |
| `foreach()` | Loop over every cell in the grid |
| `h[] = 1.0` | Set the value of `h` in the current cell to 1.0 |
| `x, y` | Cell-centre coordinates (automatically available inside `foreach`) |
| `fprintf(...)` | Print the coordinates and the field value |

### Key language constructs (summary)

| Construct | What it does |
| ----------- | ------------- |
| `scalar h[]` | Declares a scalar field `h` on the grid |
| `vector u[]` | Declares a vector field (components `u.x`, `u.y`, `u.z`) |
| `foreach()` | Iterates over all grid cells; defines you `x`, `y`, `z`, `Delta`, and local stencil values |
| `foreach_face()` | Iterates over cell faces |
| `event name (condition)` | Defines an action triggered by a condition|
| `run()` | Starts the main time-stepping loop |

These are the main functions you need to do almost anything.

### Accessing neighbours

![Stencil](.assets/stencil.png =300x300)

Inside a `foreach()` loop, you access **neighbouring cells** with index offsets:

- `h[]`   is the current cell
- `h[-1,0]` is the cell to the left
- `h[1,0]` is the cell to the right
- `h[0,1]` is the top cell
- `h[0,-1]` is the bottom cell
- and so on.

---

## 5. Experimenting within Basilisk

Now that you have a working program, let's experiment. The goal is to **modify
the code, recompile, run, and see the result**.

### Step 1: Change the initial condition

Open `hello_basilisk.c` and replace `h[] = 1.0` with something that varies in
space. Try each of the following, one at a time — recompile and run each time:

```c
h[] = sq(x) + sq(y);
```

```c
h[] = sin(2.*pi*x) * cos(2.*pi*y);
```

```c
h[] = exp(-100.*(sq(x - 0.5) + sq(y - 0.5)));
```

> [!NOTE]
> `sq(x)` is Basilisk shorthand for `x*x`, and `pi` is a built-in constant.
> The coordinates `x` and `y` are automatically available inside `foreach()`.

Compile and check the text output each time:

```bash
qcc hello_basilisk.c -o hello -lm -disable-dimensions
./hello
```

You should see different numbers in the third column that are the `h` field values.

### Step 2: Generate images with `output_ppm`

Basilisk has a built-in function `output_ppm()` that writes a colour-mapped
image directly — no external tools needed. Modify your output event:

```c
event output (i = 0) {
  output_ppm (h, file = "field.ppm", n = 256, map = cool_warm);
}
```

| Parameter | Meaning |
| ----------- | --------- |
| `h` | The scalar field to visualise |
| `file = "field.ppm"` | Output filename |
| `n` | Image resolution in pixels |
| `map` | Colormap (`cool_warm`, `jet`, `gray`) |

Compile and run:

```bash
qcc hello_basilisk.c -o hello -lm -disable-dimensions
./hello
```

Open `field.ppm` with your image viewer. You should see a
coloured map of your field.

```bash
xdg-open field.ppm
# display field.ppm
```

### Step 3: Increase the resolution

Change `init_grid(16)` to `init_grid(64)` or `init_grid(128)` and re-run.
Notice how the image becomes smoother. The underlying grid has more cells, so
the field is better resolved.

> **Try it:** Add `linear = true` to your `output_ppm` call:
>
> ```c
> output_ppm (h, file = "field.ppm", n = 256, linear = true);
> ```
>
> This uses bilinear interpolation when rendering — compare the result with
> and without.

### Step 4: Making a mistake

Whenever we are writing code, errors are unavoidable. Let's see an example of
how these appear in Basilisk,

Open `hello_basilisk.c` and comment out the declaration of `scalar h[];` with
`//scalar h[];` and compile and re-run.

>[!NOTE]
> Comments in Basilisk are denoted by `//`. Same as in `C`

You should something like:

```C
hello_basilisk.c:18:35: error: 'h' undeclared (first use in this function)
hello_basilisk.c:18:37: error: expected expression before ‘]’ token
```

This tells you exactly where the problem is: `####.c:18:35`. `line 18`,`column 35` the variable `h` is
unknown. Uncomment the declaration and it compiles again. Getting comfortable
reading error messages is an important part of working with Basilisk; the
errors come from `gcc` after `qcc` preprocessing, so line numbers may sometimes
differ slightly from your source file.

### Step 5: Creating and printing multiple images

> **Hands-on exercise.** Create a new file called `three_img.c` and generate
> images of three different fields in a single program.

Change to a new directory named `three_img`

```bash
mkdir ../three_img
cd ../three_img

#vi three_img.c
```

```c
#include "grid/cartesian.h"
#include "run.h"

#include "output.h"

scalar h1[], h2[], h3[];

int main() {
  origin (-0.5, -0.5);
  init_grid(128);
  run();
}

event init (i = 0) {
  foreach() {
    h1[] = exp(-100.*(sq(x) + sq(y)));
    h2[] = sin(2.*pi*x) * cos(2.*pi*y);
    h3[] = 2.*noise();
  }
}

event images (i = 0) {
  output_ppm (h1, file = "gaussian.png", n = 512, linear = true,
              min = 0, max = 1);
  output_ppm (h2, file = "wave.png", n = 512, linear = true,
              min = -1, max = 1);
  output_ppm (h3, file = "custom.png", n = 512, linear = true);
}

event field (i = 0) {
  output_field ({h1, h2, h3}, linear = true);
  //  output_field ({h1}, linear = true);
  //  output_field (linear = true);
}
```

```bash
qcc three_img.c -o three_img -lm -disable-dimensions
./three_img >myfields.dat
```

Some other ideas for different `h[]`:

| Expression | What it looks like |
| ----------- | ------------------- |
| `fabs(sin(5.*pi*x) * sin(5.*pi*y))` | Checkerboard pattern |
| `(x*x - y*y)` | Saddle surface |
| `cos(10.*pi*sqrt(sq(x) + sq(y)))` | Concentric rings |
| `noise()` | Random noise field |

## 6. Visualising the Output

The output from our first program is a simple three-column text file
(`x  y  h`). Let's plot it using Gnuplot.

```gnuplot
set pm3d map
set size ratio 1
set xlabel 'x'
set ylabel 'y'
set title 'Output\_field test'
splot 'myfields.dat' using 1:2:3 with pm3d
#splot 'myfields.dat' using 1:2:4 with pm3d
#splot 'myfields.dat' using 1:2:5 with pm3d
```

---

## 7. Adding Physics: Diffusion of a Gaussian Bump

Now we move from static fields to time-dependent physics. We initialise `h`
with a Gaussian bump and let it evolve under the **diffusion equation**:

$$
\frac{\partial h}{\partial t} = D\,\nabla^2 h
$$

This is the simplest parabolic PDE, and it is the foundation for the
biharmonic thin-film solver we will build in Session 2. Basilisk provides an
**implicit** diffusion solver (`diffusion.h`) that uses the  multigrid linear solver under the hood.

The general form of a diffusion equation (with reaction)
$$\theta \partial_t f = \nabla\cdot(D\nabla f) + \beta f +r$$

which we write in the form of a generalised Poisson-Helmholtz equation
$$\nabla\cdot(D\nabla f^{n+1}) + \left(\beta - \frac{\theta}{dt} \right)f^{n+1} = -\frac{\theta}{dt} -r $$

> **Hands-on.** Create `diffuse.c` case.

```bash
mkdir ../diffuse
cd ../diffuse

#vi diffuse.c
```

### `diffuse.c`

```c
#include "grid/multigrid.h"
#include "run.h"
#include "diffusion.h"

scalar h[];

const face vector D[] = {0.01, 0.01};

int main() {
  origin(-0.5, -0.5);
  init_grid(256);
  DT = 0.01;
  run();
}

event init (t = 0) {
  foreach()
    h[] = exp(-200.*(x*x + y*y));
}

event integration (i++) {
  dt = dtnext(DT);
  diffusion (h, dt, D); // this solves the Poisson-Helmholtz equation
}

event images (t += 0.05; t <= 1.0) {
  output_ppm (h, file = "diffuse.gif", min = 0, max = 1,
              linear = true, map = cool_warm);
}

event slices (t += 0.2; t <= 1.0) {
  char filename[64];
  sprintf(filename, "slice_t%05.1f.dat", t);
  FILE *fp = fopen(filename, "w");
  foreach()
    if (y < 1.2*Delta/2. && y > 0)
      fprintf(fp, "%g %g\n", x, h[]);
  fclose(fp);
}

event logfile (i++) {
  stats s = statsf(h);
  fprintf(stderr, "t = %g, h_min = %g, h_max = %g\n", t, s.min, s.max);
}

event end (t = 1.0) {
  printf("Done. %d timesteps.\n", i);
}
```

Compile and run:

```bash
qcc diffuse.c -o diffuse -lm -disable-dimensions
./diffuse
```

### What changed from `hello_basilisk.c`?

| Change | Why |
| -------- | ----- |
| `#include "grid/multigrid.h"` | Use multigrid |
| `#include "diffusion.h"` | Use the diffusion solver |
| `const face vector D[]` | The diffusion coefficient (face vector) |
| `DT = 0.01` | The maximum allowed timestep |
| `dtnext(DT)` | Returns the actual timestep (respects output event scheduling) |

### The event system in action

Notice the different ways events are triggered:

- `event init (t = 0)` — once, at the start
- `event integration (i++)` — every timestep (this is where the physics lives)
- `event images (t += 0.05; t <= 1.0)` — periodically, at time intervals
- `event logfile (i++)` — every single timestep — prints diagnostics
- `event end (t = 1.0)` — once, at the end

This replaces the traditional "main loop with if-statements" pattern.

### Visualise the time evolution

> **Hands-on.** Plot several snapshots to see the bump smoothing out.

In a file named `plot_diffuse` write

```bash
#!/bin/bash

gnuplot <<EOF
reset

  set terminal pngcairo size 1200,800 enhanced
  set output "diffuse.png"

  set xlabel 'x'
  set ylabel 'h'
  set title 'Centreline profile h(x, y=0) — diffusion'
  set xrange [-0.5:0.5]
  set yrange [0:1.1]
  set key top right

  files = system("ls -1 slice_t*.dat | sort")
  n = words(files)
  step = (n > 6) ? n/6 : 1

  plot for [i=1:n:step] word(files,i) \
      using 1:2 with lines lw 2 \
      title 't = '.word(files,i)[8:strlen(word(files,i))-4]
EOF
```

Then make it executable and plot

```bash
chmod 700 plot_diffuse

./plot_diffuse
```

A file named `diffuse.png` should appear

![diffuse](.assets/diffuse.png =x350)

### Experiments to try

1. **Change `D`:** Increase to `0.1` or decrease to `0.001`. How does the
   spreading rate change?
2. **Change the grid:** Switch to `grid/quadtree.h` (adaptive). Does it still work?
3. **Two bumps:** Initialise with two Gaussians at different positions and
   watch them merge.
4. **Anisotropic diffusion:** Set `D[] = {0.1, 0.001}` so diffusion is fast
   in $x$ but slow in $y$.

---

## 8. Available Solvers (Reference)

| Solver header | Physics |
| -------------- | --------- |
| `diffusion.h` | Implicit diffusion solver ← *we just used this* |
| `poisson.h` | Multigrid Poisson solver |
| `saint-venant.h` | Shallow water / Saint-Venant equations |
| `navier-stokes/centered.h` | Incompressible Navier–Stokes |
| `two-phase.h` | Two-phase flows with VOF tracking |
| `navier-stokes/stream.h` | 2D stream function–vorticity |
| `layered/hydro.h` | Multilayer shallow water |

---

## 9. Grid Types (Reference)

![](.assets/grids.png =x250)

| Grid header | Description |
| ------------ | ------------- |
| `grid/cartesian.h` | Regular Cartesian — no adaptivity
| `grid/multigrid.h` | Multigrid Cartesian — faster solution of linear systems |
| `grid/quadtree.h` | Adaptive quadtree (2D) |
| `grid/octree.h` | Adaptive octree (3D) |

---

## Session 1 Summary

You now know:

1. **Include** a grid and/or a solver header
2. **Declare fields** `scalar h[]`, `vector u[]`
3. **Use `foreach()`** to loop over cells and set or compute values
4. **Use events** to initialise, output, integrate, and terminate the code
5. **Call `run()`** in `main()` to start time-stepping process
6. **Use `diffusion.h`** to solve a *linear* diffusion equation

Everything else, boundary conditions, adaptive refinement, multi-phase
physics, builds on top of these concepts.

**Coffee Break and then Session 2: the thin-film solver.**

---

## Supplementary: Saint-Venant Shallow Water Waves

> **Bonus exercise** — if you finish early or want to explore a different
> type of physics. This section is independent of Session 2.

The **Saint-Venant (shallow water) equations** describe wave propagation in a
thin layer of fluid. Unlike diffusion (which smooths things out), these
equations are **hyperbolic** and describes how a wave travels on a free surface.

### `bump.c`

Change to a new directory named `bump`

```bash
mkdir ../bump
cd ../bump

#vi bump.c
```

```c
#include "saint-venant.h"

#define LEVEL 6

int main() {
  origin(-0.5, -0.5);
  init_grid(1<<LEVEL);
  run();
}

event init (t = 0) {
  foreach()
    h[] = 0.1 + exp(-200.*(x*x + y*y));
}

event images (t += 0.1; t <= 0.5) {
  output_ppm (h, file = "bump.gif", min=0, max=1.2,
              linear = true, map = cool_warm);
}

event slices (t += 0.05; t <= 0.5) {
  char filename[64];
  sprintf(filename, "slice_t%05.2f.dat", t);
  FILE *fp = fopen(filename, "w");
  foreach()
    if (y < 1.2*Delta/2. && y > 0)
      fprintf(fp, "%g %g\n", x, h[]);
  fclose(fp);
}

event logfile (i++) {
  stats s = statsf(h);
  fprintf(stderr, "t = %g, h_min = %g, h_max = %g\n", t, s.min, s.max);
}

event adapt (i+=5) {
  astats s = adapt_wavelet ({h}, (double[]){1e-2}, minlevel = LEVEL-1, maxlevel = LEVEL+1);
  fprintf (stderr, "# refined %d cells, coarsened %d cells\n", s.nf, s.nc);
}

event end (t = 0.5) {
  printf("Done. %d timesteps.\n", i);
}
```

```bash
qcc bump.c -o bump -lm -disable-dimensions
./bump
```

To plot the wave create a file named `plot_wave`

```bash
#!/bin/bash

gnuplot <<EOF
reset

  set terminal pngcairo size 1200,800 enhanced
  set output "saintVenant.png"

  set xlabel 'x'
  set ylabel 'h'
  set title 'Centreline profile h(x, y=0) — SV'
  set xrange [-0.5:0.5]
  set yrange [0:1.1]
  set key top right

  files = system("ls -1 slice_t*.dat | sort")
  n = words(files)
  step = (n > 6) ? n/6 : 1

  plot for [i=1:n:step] word(files,i) \
      using 1:2 with lines lw 2 \
      title 't = '.word(files,i)[8:strlen(word(files,i))-4]
EOF
```

Then make it executable and plot

```bash
chmod 700 plot_wave

./plot_wave
```

![wave](.assets/saintVenant.png =x350)
