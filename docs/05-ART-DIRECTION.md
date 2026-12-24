# Art direction

## 1. The idea

**A tropical neighbourhood gym in daylight, read with the precision of a measuring instrument.**

Many fitness games look like dark neon arenas. FORMA picks a real place: rubber floor, cement walls, a half-open shutter, a large fan, slanted sunlight and a chalkboard. Over that warm, rough world, the interface is quiet: thin lines, clear numbers, no decoration.

1. **The body is evidence, not decoration.** Changes must be readable, plausible and true to the simulation.
2. **Effort shows in movement,** not in particle effects.
3. **Every colour means something.** If it means nothing, use a neutral colour.

## 2. Colour

Colours come from competition weight plates.

| Name | Light | Dark | Used for |
|---|---|---|---|
| Chalk | `#EEF1F0` | | Light background |
| Rubber | | `#16191B` | Dark background |
| Plan A | `#2A66A8` | `#5A9BE0` | First plan, main actions |
| Plan B | `#B93A2B` | `#DB6A50` | Second plan |
| Plan C | `#5B3F8F` | `#A678D0` | Third plan |
| Plan D | `#A87400` | `#B58E22` | Fourth plan |

**Red and green never mean bad and good.** Weight, fat and muscle are never coloured as success or failure. Information never depends on colour alone.

## 3. Bodies

- **Realistic, not caricature.** The planned game takes its proportions and volume from the simulation. The current Lab body is a simple illustration. If a change is drawn larger than the model predicts, the screen says by how much and offers real size.
- **Every body is shown with respect.** Lean, heavy and muscular bodies get the same light, pose and camera.
- **Change is slow.** Players notice it over months, not days.
- **Clothing and skin** cover a wide range from the start, including a sports hijab and skin from very light to very dark.

## 4. The first place

One hall of 60 × 44 metres, 7.6 metres high. It is clean and bright. Sun and sky come in through long roof lights, a band of windows under the roof and concrete block windows in the west wall; light tubes only fill in. Light, reflections and mirrors are ray traced on graphics cards that can do it.

Each kind of training has its own area and its own floor: rubber tiles for lifting and machines, wood for yoga, a running track along the north wall, a canvas ring for boxing. The middle stays free to walk. Common equipment stands there two or more times. What waits for its simulation says so.

## 5. Movement and camera

- During a lift the camera stays at hip height and almost still.
- The character shows how much is left through breathing, face, bar speed and tremor.
- Failure is always safe to watch. There are no graphic injuries.
- Camera movement, shake and flashes can be reduced.

## 6. Interface

**One question per screen, with the details one tap below.**

```
  Squat strength rose 0.6% this week
  ├─ More skilled at this lift           most of it         Evidence
  ├─ Thigh muscles slightly larger       a small part       Estimate
  └─ Short sleep                         held it back       Evidence
  Sources and limits
```

*(The numbers are only a layout example.)*

- Uncertainty is drawn as a band, not hidden behind a single line.
- Text is short, names the next action and does not judge: "energy a little low", not "you missed your target".
- Text can grow to 200%, and everything works with a keyboard.

## 7. Sound

Fan, rain on a metal roof, plates, breathing. Breath and bar sounds carry information, so they get their own volume control. Music comes from the gym radio and must be original or clearly licensed.

## 8. What we avoid

- Neon, sparks, screen shake and "LEVEL UP".
- Before-and-after photos with misleading light.
- An ideal body on the menu screen.
- Medical icons that suggest a diagnostic tool.
- Placeholder assets in a finished release.
