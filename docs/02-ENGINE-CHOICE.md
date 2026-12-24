# Engine choice

**Decision:** a separate C++20 simulation core, a web app (FORMA Lab) first, and Unreal Engine 5 for the 3D game.

## Approaches considered

| Approach | For | Against |
|---|---|---|
| A. Build the 3D game in Unreal right away | Visuals appear early | Simulation mixes with game code and is hard to test |
| **B. Separate core, then the Lab, then Unreal (chosen)** | Thousands of scenarios can be tested without graphics; people can use something early | The 3D game comes later, and there are two interfaces to maintain |
| C. Everything on the web or in Godot | Lightest for a small team | Our target for bodies and animation is probably out of reach |

## Scores

Scores from 1 to 5 are **our own judgement**, not test results. We did not research Godot's 3D character features, so its scores have the weakest basis.

| Criterion | Weight for the 3D game | Weight for fast solo work | UE5 | Unity | Godot | Web 3D |
|---|---|---|---|---|---|---|
| Character deformation | 20 | 10 | 5 | 3 | 2 | 2 |
| Animation and body physics | 15 | 10 | 5 | 3 | 2 | 1 |
| Rendering | 15 | 10 | 5 | 4 | 3 | 2 |
| Speed of solo work | 15 | 30 | 2 | 4 | 4 | 5 |
| Easy use of a C++ core | 10 | 5 | 5 | 3 | 4 | 4 |
| Runs on mid-range computers | 10 | 20 | 2 | 4 | 5 | 5 |
| Licence and cost | 5 | 5 | 4 | 3 | 5 | 5 |
| Networking | 5 | 5 | 5 | 4 | 3 | 3 |
| Long-term maintenance | 5 | 5 | 3 | 4 | 4 | 4 |
| **Total for the 3D game** | 100 | | **4.10** | 3.50 | 3.25 | 3.10 |
| **Total for fast solo work** | | 100 | 3.35 | 3.70 | 3.70 | **3.80** |

The winner depends on what matters most. That is why the Lab runs on the web and the 3D game will use Unreal. Both use the same core.

## Third-party assets

| Component | Used for | Licence | Status |
|---|---|---|---|
| [three.js](https://threejs.org) | 3D view in FORMA Lab | MIT | In use |
| [USDA FoodData Central](https://fdc.nal.usda.gov/api-guide) | Food data | CC0 | Planned |
| [MakeHuman / MPFB](https://static.makehumancommunity.org/about/license.html) | Possible starting mesh | Core assets and exports CC0; code GPLv3 | Check community assets one by one |
| [Z-Anatomy](https://github.com/Z-Anatomy/Models-of-human-anatomy) | Anatomy reference | CC BY-SA 4.0, some parts non-commercial | Reference only |

## Still to be proven

1. **One repetition (M3).** Does a squat with calculated joint loads feel heavy and learnable?
2. **A changing body (M4).** Can one mesh move from very lean to very muscular or obese without breaking?

One earlier question is answered: the C++ core gives identical results on Windows and in the browser.
