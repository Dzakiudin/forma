# FORMA: one squat

![The squat prototype: a lifter under a loaded barbell in a rack, with sunlight falling through a wall of concrete blocks](../docs/images/squat.jpg)

The first playable 3D piece of FORMA. One gym, one person, one barbell. It exists to answer one question: **does lifting feel heavy?**

The person is not drawn from a table of game stats. They trained for two simulated years in the [FORMA core](../docs/03-SCIENCE-MODEL.md), and that gives them their strength, weight and muscle size. Every squat then runs through joint loads, balance and fatigue, 120 times a second. There is no stamina bar. Watch the bar speed, the breathing and the trembling.

## Controls

| | Keyboard | Gamepad |
|---|---|---|
| Brace the trunk (hold) | Space | Left bumper |
| Go down (hold) | S or down arrow | Left trigger |
| Stand up (hold) | W or up arrow | Right trigger |
| Weight towards heels, toes | A, D | Left stick |
| Rack the bar; while under the bar: leave it on the safeties | R | B |
| Change the weight | Left, right arrow | D-pad |
| Change body proportions | 1, 2, 3 | D-pad up |
| Balance help, brace help | B, V | Y, X |
| Less camera movement | M | |
| Turn the camera | Right mouse button | Right stick |
| Fresh start | N | |
| Blind test | T | Menu |
| Quit (outside the editor) | Esc | |

Go down until the hips are below the knees, then turn around at once. Pausing at the bottom costs strength. Failing is safe: the safeties take the bar.

## The blind test

Press T. The weight is hidden and you do eight short sets. After each of the first four you say whether it was light or heavy. Then you compare two pairs of sets: in one pair the body proportions differ, in the other nothing changes. The answers stay on your computer. At the end, press O to open their folder.

The prototype passes its [gate](../docs/06-ROADMAP.md#gates) when eight of ten people can tell light from heavy and notice the different body. **Nobody has done this test yet.**

## Build it

You need Windows, Unreal Engine 5.9, Visual Studio 2022 with the C++ game workload and the .NET Framework 4.8 SDK, and Python 3.12 on the path. Use a folder without `#` or spaces in its path.

1. Build `FormaEditor` from `game/Forma.uproject`, or open the project and let Unreal build it.
2. Press Play. The level is `Maps/Gym`.

All assets are made by scripts, and nothing is downloaded:

- `tools/build_gym.py` builds the materials and meshes inside Unreal. `tools/build_level.py` places them in the level.
- `tools/print_lifter.cpp` and `tools/export_figure.mjs` write `Content/Data/figure.bin`, the same procedural body as in FORMA Lab.

The project also enables Unreal's own MCP plugin in the editor, so an AI assistant on the same computer can inspect the scene and take pictures. It is off until you start it with the console command `ModelContextProtocol.StartServer`.

The automation test `Forma.Core` checks that the game computes exactly the same squat as the tested core.

## What is real and what is not

- **From the simulation:** strength, bar speed, trunk lean, where the lift gets hard, which joint gives out, balance, and the repetitions left.
- **Presentation only:** trembling, breathing, sound, camera, and the bend of the bar. They follow the simulation and never change it.
- **Known limits:** the view is flat, so knees caving in and twisting are not simulated. Each joint has one constant strength. The slow part of a hard repetition is shorter than in the [study we compared with](../docs/03-SCIENCE-MODEL.md#10-repetitions-and-failure).
- The body has no face, fingers or cloth yet, and it does not walk to the rack. At the very bottom of a failed lift the knees look too pointed.
- Speed so far: about 14 ms per frame at 1600 × 900 on one mid-range graphics card, with single slower frames. Sound and gamepad have not been checked by a person.

This is a model of an average trained adult. It is not training or medical advice.
