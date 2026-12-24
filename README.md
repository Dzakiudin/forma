# FORMA

**FORMA is a research and game development project: a strength training game built on a physiology model that can always answer "why?".**

**[Open FORMA Lab in your browser](https://dzakiudin.github.io/forma/)** · dev Jackie

![The FORMA Lab home page: a time slider beside a virtual lifter holding a barbell in a 3D gym](docs/images/home.jpg)

You coach one virtual person for weeks or years. Their body changes because of training, food and sleep, and every change can be traced back to a mechanism, a label that says how sure we are, and the research behind it.

## Where it stands

| Part | Status |
|---|---|
| Physiology core (C++20, no graphics) | Working and tested |
| FORMA Lab, the browser app | First public prototype |
| Playtests with real people | Not done yet |
| Review by exercise scientists or doctors | Not done yet |
| [Eight movements in Unreal Engine 5](game/README.md) | First playable prototype, not tested by players yet |

## What FORMA Lab does

- **Slide a barbell through five simulated years.** The plates, the muscles and the body fat of the 3D lifter come from the simulation.
- **Six questions.** Guess first, then see the result, the reasons, the limits and the sources. For example: does four times the training give four times the muscle?
- **Your own character.** Set sex, age, height, weight and body fat for the simulation, and chest, waist, hips, arm and thigh for the figure.
- **Your own experiment.** Your character or five ready ones, up to four plans side by side, up to five years, and a new branch from any day.
- **Open the model.** All 226 parameters with their plausible range, reason and source.

It is one HTML file. It has no account and no tracking, and it sends nothing you enter anywhere.

## Please read this first

FORMA is an educational model. Its characters are virtual and adult, and the model is simplified. It cannot predict your body and does not replace a doctor or another professional.

- 117 of the 226 parameters are our own assumptions. They are labelled as such.
- Most of the 122 sources have only been read as abstracts.
- Some targets from the literature are missed. They are listed in the [validation report](docs/reports/M1-validation.md).
- The shape of the 3D body is an illustration. Muscle growth and fat mass come from the simulation. Where they sit on the body is drawn by hand, and tape measurements never enter the simulation.
- By default the change in shape is drawn 3× larger than the model predicts, so that it can be seen. The page says so, and one button switches to real size.

If thoughts about food, weight or exercise are getting in the way of daily life, please talk to a doctor or psychologist.

## Join the team

One developer has built this so far, with AI assistance. The next steps need more people:

| We need | To do what |
|---|---|
| Exercise scientists, physiologists, dietitians, doctors | Challenge the model, its sources and its health messages |
| C++ and Unreal Engine developers | Turn the core into a game: movement, sessions, tools |
| Web developers | Make FORMA Lab clearer, faster and more accessible |
| 3D artists, animators, sound designers | A believable body, a real gym, lifts that feel heavy |
| Players and coaches | Test it and say what is confusing |

Introduce yourself in [Discussions](https://github.com/Dzakiudin/forma/discussions), or open an [issue](https://github.com/Dzakiudin/forma/issues) with an idea, a bug or a paper we should read. This is an unpaid, early-stage project. See [CONTRIBUTING.md](CONTRIBUTING.md) for how to start.

## Build and test

You need CMake 3.25 or newer, Ninja, a C++20 compiler (GCC or Clang) and Python 3.12. FORMA Lab also needs Node 24 and [Emscripten](https://emscripten.org). The scripts run in Bash; on Windows, use Git Bash. Only Windows has been tested so far.

```bash
bash tools/test_all.sh release          # build the core and run its tests
export EMSDK=/path/to/emsdk
bash tools/test_all.sh wasm             # build the core as WebAssembly
npm ci --prefix lab
bash tools/test_all.sh lab              # build the Lab and test it in Node, and in Edge or Chrome
```

The finished page is `build/lab/forma-lab.html`. You can open it with a double click.

## Find your way around

| Folder | Content |
|---|---|
| `core/` | The simulation: energy, muscle, strength, recovery, cardio, injury, and its tests |
| `cli/` | Runs simulations without a screen |
| `data/` | Every model parameter with its label, range and source |
| `game/` | [Eight movements in Unreal Engine 5.9](game/README.md), driven by the same core |
| `lab/` | FORMA Lab: TypeScript, three.js, WebAssembly bridge and tests |
| `docs/` | [Game design](docs/01-GAME-DESIGN.md), [engine choice](docs/02-ENGINE-CHOICE.md), [science model](docs/03-SCIENCE-MODEL.md), [architecture](docs/04-ARCHITECTURE.md), [art direction](docs/05-ART-DIRECTION.md), [roadmap](docs/06-ROADMAP.md), [movements](docs/07-MOVEMENTS.md) |
| `docs/research/` | [Evidence register](docs/research/evidence-register.md): 122 sources with DOI, population and limitations |

## Licence

No open-source licence has been chosen yet, so the usual copyright rules apply: you can read the code and fork it on GitHub, but please ask before you use it elsewhere. FORMA Lab includes [three.js](https://threejs.org) under the MIT licence.
