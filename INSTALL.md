# Basilisk :lizard:

- [Installation](#📦-installation)
- [About Basilisk](#about-basilisk)
  - [Key Features](#key-features)
  - [Helpful Links](#helpful-links)
  - [Running Basilisk](#running-basilisk)
  - [Support](#support)
<!--toc:end-->
## 📦 Installation

Official installation instructions:  ➡️ <https://basilisk.fr/src/INSTALL>

### Linux / Ubuntu / WSL

This method is recommended for this training session.
If you need version control, consider using `darcs`.

> [!CAUTION]
> **Mac users:** Follow the [specific MacOS guide](https://basilisk.fr/sandbox/INSTALL_MACOS)

---

> [!TIP]
> To quick install, just run the fast install script `./fast_install.sh`

```bash
wget https://basilisk.fr/basilisk/basilisk.tar.gz
tar xzf basilisk.tar.gz

cd basilisk/src
ln -s config.gcc config
make

echo "export BASILISK=$PWD" >> ~/.bashrc
echo 'export PATH=$BASILISK:$PATH' >> ~/.bashrc
```

Verify the installation by typing

```bash
source ~/.bashrc

qcc --version
```

You should see something like

```bash
cc (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0
Copyright (C) 2023 Free Software Foundation, Inc.
This is free software; see the source for copying conditions.  There is NO
warranty; not even for MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
```

If not, try `qcc --version` in a new terminal in case `~/.bashrc` was not updated.

### Also nice to have: gnuplot, ffmpeg

Throughout the training, we will visualize our simulation fields using
`gnuplot` and animations using `ffmpeg`. A lightweight and fast data visualization tool.

```bash
sudo apt update 
sudo apt install -y gnuplot gnuplot-x11 ffmpeg
```

Enter your password and it will be installed.

## About Basilisk

So what did we just install?

Basilisk is a generalised PDE solver *library*. It is a collection of tools rather
than just a black box solver. It provides tools and physics models that can be mixed,
altered, and extended to solve PDEs numerically.

## Key Features

- Multiple out of box solvers: Saint-Venant, Navier–Stokes, EHD, and more.
- Parallel Computing: Ready-to-use parallel support (MPI-OpenMP).
- Adaptive Mesh Refinement: Cartesian based uniform or Adaptive mesheseshes.
- *Minimal* dependencies: Requires just a C compiler

## :link: Helpful Links

Interested to learn more? Check out these resources:

- [Tutorial I.](https://basilisk.fr/Tutorial)
- [Tutorial II.](https://basilisk.fr/sandbox/jmf/tutorial)
- [Library Concepts Documentation](https://basilisk.fr/Basilisk%20C)
- [Extended Docs](https://basilisk.fr/sandbox/documentation)
- [Ready to run examples](https://basilisk.fr/src/examples/README)

## Running Basilisk

Now that basilisk is installed, we should first give a brief intro.

To compile a Basilisk program:

In a file named `bump.c`

```C
#include "saint-venant.h"

int main() {
  run();
}
```

Compile and run:

```Bash
qcc bump.c -o bump -lm
./bump
```

You should see

```Bash

# Quadtree, 0 steps, 0.000587 CPU, 0.000561 real, 0 points.step/s, 5 var
```

## Support

If you encounter issues, feel free to reach out:

- 📧 <test@gmail.com>
