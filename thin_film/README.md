# Getting Started

## Prerequisites

To run the simulations, you need to have the
[Basilisk library](http://basilisk.fr/) installed.

## Case file explanation

The main files are:

| File | Purpose |
| ------------- | --------- |
| ```compile.sh```: | bash script to compile the code. |
| ```launch.sh```: | bash script to compile the code with the appropriate flags. |
| ```thinFilm.c```: | main source code file that sets up cases. |
| ```utils```: | directory containing auxiliary header files. |
| ```parameters.dat```: | input file generated using [utils/inputDataBuilder.c](utils/inputDataBuilder.c). |

## Compilation

The simulation code can be compiled using the provided `compile.sh` script.

```bash
./compile.sh thinFilm.c + [Compilation Flags]
```

Make sure that both the `launch.sh` and `compile.sh` scripts are executable

```bash
chmod 700 compile.sh launch.sh
```

For example, to compile with OpenMP (activated by default):

```bash
./compile.sh thinFilm.c
```

To compile with MPI:

```bash
./compile.sh thinFilm.c -D_MPI=1
```

To run a case then simply:

```bash
./run.exe 2> log.err
```

Or if you need to define the input parameters via a file (filename).dat:

```bash
./run.exe parameters.dat 2> log.err
```

## Compilation Flags

Additional flags can be used to customize the compilation:

- `-DINCLINED`: Includes gravity effects.
- `-DPRINT`: Outputs flow field data in a Py-compatible format.
- `-DBDF2`: Uses a 2nd-order backward differencing time discretization.

## Contact

If you encounter any issues or have questions, please open an issue on this repository.

```bibtex
@article{Vrionis_2025_ThinFilmSolver,
  author  = {P.-Y. Vrionis and Andreas D. Demou and George Karapetsas and Demetrios T. Papageorgiou and Nikos Savva}
  title   = {An efficient and highly scalable solver for modelling thin film flows in heterogeneous environments},
  journal = {Theoretical and Computational Fluid Dynamics},
  volume  = {XX},
  number  = {YY},
  pages   = {ZZZ--ZZZ},
  year    = {2025},
  doi     = {},
}
```

P. Y. Vrionis, A. D. Demou, G. Karapetsas, D. T. Papageorgiou and N. Savva. "An efficient and highly scalable solver for modelling thin film flows in heterogeneous environments", *Theoretical and Computational Fluid Dynamics*, 2025.
