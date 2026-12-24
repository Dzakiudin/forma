# Roadmap

Each stage answers one expensive question, produces something usable and has a gate. The next full stage does not start before the gate is passed. One exception: the small M3 prototype started while M2 is still waiting for testers, because it answers a separate question. M4 waits for both gates.

| Stage | Question | Result | Status |
|---|---|---|---|
| **M1** Core | Can the physiology be trusted? | C++ library and [validation report](reports/M1-validation.md) | Done, with four known mismatches |
| **M2** FORMA Lab | Is it interesting without a full 3D game? | [Browser app](https://dzakiudin.github.io/forma/) | Built; **needs 5–10 testers** |
| **M3** One repetition | Does lifting feel heavy? | [Prototype in Unreal](../game/README.md): eight movements, blind test with the squat | Playable; **needs 10 testers** |
| **M4** A changing body | Is the change believable? | One body, from very lean to muscular and obese | Not started |
| **M5** Vertical slice | Is this a good game? | One gym, six lifts, 12-week career | Not started |

There are no dates. The pace depends on who joins.

## Order of work in the Unreal version

1. **Movements:** six barbell and pull-up lifts plus push-up and dip. Done as a first version.
2. **A body that changes** with training, on screen.
3. **Food, sleep and a "Why?" screen** that explains each result.
4. **Polish:** face, hands, clothes, sound, the walk to the bar.
5. **A 12-week career** with one meet.
6. **A download for testers.** We do not package the game before the small version feels complete.

Other sports follow in the order explained in [movements](07-MOVEMENTS.md): holds and skills, fitness racing, yoga, boxing, arm wrestling.

## Gates

**M2.** Five to ten people try the Lab. Most can explain one finding in their own words and open a second question without being asked. If testers are still bored within 10 minutes after two rounds of changes, we rethink the core idea before building more 3D.

**M3.** The prototype has a built-in blind test for this. Eight of ten testers can tell a light set from a heavy one without numbers, and two body proportions feel different. If it still feels like a button-pressing minigame after three rounds, the fallback is a management game with lifts you watch.

**M4.** Testers can put 12 body images in the right order, and the mesh volume matches the simulated mass within 5%. The fallback is a narrower range of bodies or a simpler visual style.

**M5.** The four signs in the [game design](01-GAME-DESIGN.md#11-the-vertical-slice) are met, and exercise scientists and doctors have reviewed the claims.

## Where help matters most now

1. Expert review of the [science model](03-SCIENCE-MODEL.md) and its [open gaps](03-SCIENCE-MODEL.md#16-open-gaps).
2. Honest testers for FORMA Lab and for the Unreal prototype.
3. Testing on Firefox, Safari, phones and screen readers.
4. Unreal developers, animators and artists who want to shape M3 and M4.

## After the vertical slice

In rough order, and only with enough players, people and funding: the branches in [movements](07-MOVEMENTS.md); health checks and the educational substance module after expert review; sharing and replays; small co-op; more sports; a larger world.

**Not promised without a team and funding:** an open world, large multiplayer, dozens of fully animated sports, or AAA visual quality across the whole game.
