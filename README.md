# Surfing the Ripple

*A hands-on introduction to* **[Basilisk](http://basilisk.fr/)** *for thin-film
and free-surface flows [EuroMech Colloquium pre-training workshop](https://666.euromech.org/pre-conference-training/).*

![logo](.assets/pre_training_logo.png)

---

## What's in this repo

| Path | Description |
|------|-------------|
| [`INSTALL.md`](INSTALL.md) | Step-by-step Basilisk installation (Linux / WSL / macOS notes). |
| [`fast_install.sh`](fast_install.sh) | One-shot installer — downloads, builds, and configures Basilisk. |
| [`part1/part1.md`](part1/part1.md) | **Session 1** — Basilisk from zero to running: grids, Saint-Venant, Navier–Stokes. |
| [`part2/part2.md`](part2/part2.md) | **Session 2** — Thin-film and free-surface applications. |

## Quick start

Clone and install Basilisk:

```bash
git clone https://github.com/<your-user>/surfing_the_ripple.git
cd surfing_the_ripple
./fast_install.sh
source ~/.bashrc
qcc --version    # should print the gcc banner
```

If the fast installer fails on your platform, follow the manual steps in
[`INSTALL.md`](INSTALL.md).

Optional but recommended for visualisation:

```bash
sudo apt install -y gnuplot gnuplot-x11 ffmpeg
```

---

## Working through the material

Each part is a self-contained Markdown tutorial. Code snippets are meant to be
copied into a `.c` file and built with:

```bash
qcc my_program.c -o my_program -lm
./my_program
```

See the *Build Commands* section of [`INSTALL.md`](INSTALL.md) for OpenMP and
MPI variants.

## Repository layout

```
.
├── INSTALL.md            # install guide
├── fast_install.sh       # automated installer
├── part1/                # session 1 — fundamentals
│   └── part1.md
├── part2/                # session 2 — thin films & free surfaces
│   └── part2.md
└── .assets/              # figures used in the docs
```

## Contributing / feedback

Issues and pull requests are welcome. For workshop-related questions, open an
issue on this repo.
