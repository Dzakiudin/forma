# M2 report: FORMA Lab

Model version 2, December 2026.

**The app is built, but the M2 gate is still open.** It requires 5–10 people to try the Lab. Until then, there is no evidence that it is interesting or easy to understand.

## What it does

- A 3D gym where a barbell slider moves a virtual lifter through five years.
- Six questions: guess first, then see the answer, chart, causes, confidence and sources.
- Your own character: sex, age, height, weight and body fat go into the simulation. Chest, waist, hips, arm and thigh only shape the figure. Bodies the model does not cover are refused with a reason.
- Your own experiment: your character or five ready ones, up to four plans, up to five years, and a branch from any day.
- All 177 parameters with label, range, reason and source.
- Light and dark themes, reduced motion and full keyboard use.

## Answers to the six questions

| Question | Model result |
|---|---|
| Four times the training | 2.0 times the muscle (1.1 and 2.1 kg), for 15 and 60 hours in the gym |
| Stopping for 10 weeks | 83% of the gained muscle is still there |
| 100 people, one programme | 10 appear not to improve; in fact, all did |
| The scale jumps 1.5 kg overnight | 0.04 kg of it is fat |
| A deficit with and without lifting | Fat-free mass +0.5 kg and −1.5 kg |
| 5.5 or 8.5 hours of sleep on a diet | 11% more fat-free mass lost; the original study found about 60%, in 10 people |

These are results for virtual characters, not predictions for real people.

## Change in model version 2

The sleep question exposed a mistake: in version 1, short sleep only affected people who lift, while the participants of the study (SLP-03) did not lift. Version 2 corrects this. The effect is far smaller than in the study on purpose, because the study was small and short. The mismatches from M1 remain.

## Not done yet

- No playtests, and no review by exercise physiologists or doctors.
- Not tested in Firefox or Safari, on real phones, on weak graphics hardware or with a screen reader.
- Creatine and caffeine are not included.
- The contacts for eating disorder support have not been researched, so the Lab only suggests talking to a doctor or psychologist.

## How to test it with people

Look for adults, both people who like the gym and people who do not. **Do not invite anyone who has or has had an eating disorder,** because the Lab discusses body weight and energy deficits.

1. Share the link and say only: "Try this and say what you are thinking." Do not explain how it works.
2. Stay quiet. Note which question they open first, where they get stuck, when they stop, and whether they open a second question on their own.
3. Then ask: "What is one thing you learned?" Write down their words exactly.
4. Do not record their weight or any health data.

Please share what you learn, without names, in [Discussions](https://github.com/Dzakiudin/forma/discussions).

## Run the tests again

```bash
bash tools/test_all.sh wasm
bash tools/test_all.sh lab
```
