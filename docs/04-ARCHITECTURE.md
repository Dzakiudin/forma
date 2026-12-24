# Architecture

One rule comes first: **the simulation does not know that graphics exist.**

```
        data/  (JSON: parameters, lifts, muscles, mechanisms)
                              │
                ┌─────────────▼─────────────┐
                │  forma core (C++20)       │
                │  no graphics, files,      │
                │  clock or network         │
                └───┬──────────┬────────┬───┘
                    │          │        │
            ┌───────▼───┐ ┌────▼─────┐ ┌▼─────────────┐
            │ forma_cli │ │ FORMA Lab│ │ 3D game      │
            │ mass runs │ │ WASM, TS │ │ Unreal       │
            │           │ │ three.js │ │ (prototype)  │
            └───────────┘ └──────────┘ └──────────────┘
```

## 1. The core

- Everything enters through arguments. Bad input returns a clear error instead of `NaN`.
- `advance_day` returns a report with **the reason for every change**: the mechanism, its size, its label and its sources. This is what answers "why?".
- Units are part of names (`fat_kg`, `rho_fat_mj_per_kg`), because mixing units is the easiest mistake here.
- No magic numbers. `tools/build_data.py` turns `data/` into C++ and stops the build when a number has no label, reason or source.

C++20 was chosen because it fits Unreal directly and compiles to WebAssembly.

## 2. The same input gives the same result

Going back in time, comparing plans and replaying all depend on this.

- Fixed time steps, `double` numbers, no fast-math, and `-ffp-contract=off`.
- Our own `exp`, `log`, `pow` and `sqrt`, because platform libraries can differ in the last bit. We saw this with MinGW's `sqrt`.
- Our own random generator with explicit seeds.
- Reference hashes in `core/tests/hash_reference.txt`. GCC and Clang builds, WebAssembly in Node and WebAssembly in the browser must all match.

A change to the model raises `kModelVersion` and updates the hashes with an explanation.

## 3. FORMA Lab

- **TypeScript without a UI framework**, plus [three.js](https://threejs.org) for the 3D gym. esbuild bundles them into one HTML file.
- **The simulation runs in the page.** Ranges for many people run in a Web Worker, so the page stays responsive.
- **Going back in time** means calculating again from day 0.
- **The 3D gym** draws bodies from simulated muscle and fat. The body is procedural and needs no downloaded model. Its volume is fitted to body weight and fat with fixed densities for fat and lean tissue, and its shape changes with every muscle. Colour carries no data on the body. Charts stay flat, because 3D charts are harder to read accurately.
- **No 3D? No problem.** Without WebGL the page still works. With reduced motion, the scene stands still.
- **Private.** A strict content security policy blocks network connections. Experiments are saved in the browser's local storage, and one button deletes them.

## 4. Tests

| Kind | Example |
|---|---|
| Unit | The energy balance closes to 1e-9 |
| Property | More sets never lower the target size; mass is never negative |
| Scientific validation | Targets V-01 to V-24 from the literature |
| Endurance | 10,000 random characters for 5 years without an impossible value |
| Reproducibility | Identical hashes across compilers and platforms; one fixed squat gives the same fingerprint in GCC, Clang, WebAssembly and inside Unreal (MSVC) |
| Data and code rules | Labels and sources present; banned functions absent |
| Browser | Keyboard only, 375-pixel screen, 200% text, damaged or blocked storage, no WebGL, reduced motion, no network requests |

Compiler warnings count as errors. AddressSanitizer and UndefinedBehaviorSanitizer run through Clang.

## 5. The 3D game

The [squat prototype](../game/README.md) in Unreal Engine 5.9 follows these rules:

- Unreal compiles the core sources from `core/` without changes. The game code contains no physiology.
- The lift runs at 120 fixed steps per second, whatever the frame rate. The picture is drawn between two steps.
- Bar position, trunk lean, hip and knee positions come from the simulation. Arms and legs follow with inverse kinematics. There are no animation files.
- Trembling, breathing, sound and the closing camera are presentation. They read the effort of the simulation and never change it. The bend of the bar uses textbook beam bending and changes nothing either.
- Materials, meshes and the level are built by a script, so they can be reviewed and rebuilt as text.

Planned for later stages:

- One body mesh with measured morphs per muscle group and fat region. The mesh volume must match the simulated mass within 5%.
- Target: 60 frames per second at 1080p on a mid-range graphics card. **Not measured yet.**

## 6. Planned: saving and online play

- Local saves in SQLite. They store inputs and occasional snapshots; the rest can be calculated again.
- Scientific content stays in text files, so changes can be reviewed.
- If online play comes, the client sends inputs and the server recalculates the result. Shared worlds run on real time while each character keeps their own biological calendar.
- Data about a player's real body would stay in a separate encrypted file on their own computer. It would be off by default and never sent to a server. This needs expert and legal review first.
