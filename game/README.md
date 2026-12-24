# FORMA: eight movements

![The gym: a bright hall seen from the door, the rows of machines, and the yoga floor with its mirrors](../docs/images/gym.jpg)

![Six of the movements: deadlift, bench press, overhead press, pull-up, push-up and dip](../docs/images/movements.jpg)

![The squat: a lifter under a loaded barbell in a rack, with sunlight falling through a wall of concrete blocks](../docs/images/squat.jpg)

The first playable 3D piece of FORMA. One gym hall of 60 by 44 metres that you can walk through, one person, and eight movements: squat, deadlift, bench press, overhead press, barbell row, pull-up, push-up and dip. Every movement has two to five stations, so that later, with more people in the hall, nobody has to wait for a free one. It exists to answer one question: **does lifting feel heavy?**

The person is not drawn from a table of game stats. They trained for two simulated years in the [FORMA core](../docs/03-SCIENCE-MODEL.md), and that gives them their strength, weight and muscle size. Every repetition then runs through joint loads, balance and fatigue, 120 times a second. There is no stamina bar. Watch the bar speed, the breathing and the trembling.

## Walking around

The game starts at the door. Walk with W, A, S, D (left stick), look with the mouse (right stick), and hold Shift (left trigger) to go faster. Close to a station its name appears: press E (A) to train there. Press F (View) to walk again. The hall is long, so the keys 1 to 9 take you straight to an area: powerlifting, barbell and bench, machines, running, fitness racing, bodyweight, boxing, arm wrestling and yoga.

Everything else stands there for [later branches](../docs/07-MOVEMENTS.md), mostly in pairs or more: benches at three angles, machines for each muscle group, dumbbells, cardio machines, sleds, bags and a boxing ring, arm-wrestling tables, yoga mats and more. Come close and the game names it and the muscles it trains. **None of it works yet**, and the game says so.

## Controls at a station

| | Keyboard | Gamepad |
|---|---|---|
| Choose the movement | Q, E | D-pad down, right bumper |
| Brace the trunk (hold; standing lifts only) | Space | Left bumper |
| Go down or lower the bar (hold) | S or down arrow | Left trigger |
| Stand up, press or pull (hold) | W or up arrow | Right trigger |
| Weight towards heels, toes (standing lifts only) | A, D | Left stick |
| End the set; in the middle of a repetition: give up safely | R | B |
| Change the weight, or add a plate to the body | Left, right arrow | D-pad |
| Change body proportions | 1, 2, 3, 4 | D-pad up |
| Balance help, brace help | B, V | Y, X |
| Less camera movement | M | |
| Turn the camera | Right mouse button | Right stick |
| Fresh start | N | |
| Blind test | T | Menu |
| Quit (outside the editor) | Esc | |

The deadlift, overhead press, row and pull-up start at the bottom, so begin with W. The others start at the top, so begin with S. In the squat, go down until the hips are below the knees and turn around at once; pausing at the bottom costs strength. Failing is safe in every movement.

## The blind test

Press T. The test uses the squat. The weight is hidden and you do eight short sets. After each of the first four you say whether it was light or heavy. Then you compare two pairs of sets: in one pair the body proportions differ, in the other nothing changes. The answers stay on your computer. At the end, press O to open their folder.

The prototype passes its [gate](../docs/06-ROADMAP.md#gates) when eight of ten people can tell light from heavy and notice the different body. **Nobody has done this test yet.**

## Build it

You need Windows, Unreal Engine 5.9, Visual Studio 2022 with the C++ game workload and the .NET Framework 4.8 SDK, and Python 3.12 on the path. Use a folder without `#` or spaces in its path.

1. Build `FormaEditor` from `game/Forma.uproject`, or open the project and let Unreal build it.
2. Press Play. The level is `Maps/Gym`.

Almost all assets are made by scripts. Three machines are models by other people under CC BY 4.0; see the [credits](art/CREDITS.md).

- `tools/build_gym.py` and `tools/build_machines.py` build the materials and meshes inside Unreal, and `tools/import_art.py` brings in the three models. `tools/build_level.py` places them in the level, including the stations; the game reads the places from there.
- `tools/print_lifter.cpp` and `tools/export_figure.mjs` write `Content/Data/figure.bin`, the same procedural body as in FORMA Lab.

The project also enables Unreal's own MCP plugin in the editor, so an AI assistant on the same computer can inspect the scene and take pictures. It is off until you start it with the console command `ModelContextProtocol.StartServer`.

The automation test `Forma.Core` checks that the game computes exactly the same squat as the tested core.

## What is real and what is not

- **From the simulation:** strength, bar speed, trunk lean, where the lift gets hard, which joint gives out, balance, and the repetitions left.
- **Presentation only:** trembling, breathing, sound, camera, and the bend of the bar. They follow the simulation and never change it.
- **Hands:** the fingers close around the bar by geometry, not by a grip force. Weak grip never ends a set yet.
- **Push-up and dip** borrow their strength from the bench press. See [the model and its mismatches](../docs/03-SCIENCE-MODEL.md#seven-more-movements).
- **Known limits:** the view is flat, so knees caving in and twisting are not simulated. Each joint has one constant strength. The slow part of a hard repetition is shorter than in the [study we compared with](../docs/03-SCIENCE-MODEL.md#10-repetitions-and-failure).
- The body has no face, separate fingers or cloth yet, and you never see it walk: walking is a first-person view. At the very bottom of a failed lift the knees look too pointed.
- Speed so far: with ray tracing, about 13 ms per frame while walking and 19 ms while lifting at 1600 × 900 on one mid-range graphics card, with single slower frames. Sound, gamepad and walking with a real keyboard have not been checked by a person.

This is a model of an average trained adult. It is not training or medical advice.
