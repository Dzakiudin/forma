# M1 validation report: the simulation core

Model version 1, December 2026. Model version 2 later corrected the effect of sleep during a diet; see the [M2 report](M2-forma-lab.md).

## Conclusion

**M1 passed its gate, with four mismatches listed below.** Energy, muscle and strength targets can be met together without impossible numbers.

The model is suitable for showing the direction and approximate size of effects in average people. It is **not suitable** for saying what will happen to one real person.

## Results

"Calibrated" means we tuned numbers until they matched. That shows the formula is able to fit, not that it is right.

| ID | Target from the literature | Result | Status |
|---|---|---|---|
| V-01 | About 100 kJ per day for each kg (END-02); accepted 80–120 | 96–114 | Passed |
| V-02 | Half the weight change in about 1 year, 95% in about 3 years (END-02) | 0.60–0.85 and 2.6–3.7 years | **Passed narrowly** at 80 kg |
| V-03 | +0.37 percentage points of muscle per weekly set (HYP-02) | 0.37 | Passed (calibrated) |
| V-04 | +1.30 to +1.76 kg of muscle (HYP-09) | +1.31 kg | **Passed narrowly** |
| V-05 | Lean mass stable in a 500 kcal deficit with lifting (NUT-02) | 0.00 kg in people like the participants | Passed; see note 1 |
| V-06 | Minimal-dose strength over 6 years (STR-01) | +46% in year 1, +56% by year 6 | Passed (calibrated) |
| V-07 | Muscle response of 4.8 ± 6.1% (HYP-10) | 7.7 ± 6.4% | **Spread passed (calibrated), average failed**; note 2 |
| V-08 | A 10-week break does not hurt the final result (DET-02) | +9.3% with, +9.8% without | Passed |
| V-09 | Fat-free mass index of non-users up to about 25 (HYP-16) | 95th percentile 23.8, highest 25.8 | Passed |
| V-10 | VO2max −7% on day 21, −16% on day 56 (CAR-03) | −7.9% and −14.5% | Passed (calibrated) |
| V-11 | 400 g of glycogen moves the scale by 1.2–2.0 kg (END-11) | 1.5 kg | Passed |
| V-12 | Repetition table (STR-05) | Within 0.5 repetitions | Passed (table used directly) |
| V-13 | Sticking points in the bench press and squat (STR-08, STR-09) | Not tested | M3 |
| V-14 | Injuries per 1,000 hours: 0.24–1 light, 1–4.4 heavy (INJ-01, INJ-02) | 0.66 and 2.49 | Passed (rates taken from the sources) |
| V-15 | Three-lift total relative to body weight after 5 years (STR-02) | Men 4.91, women 4.11 | Average passed; note 3 |
| V-16 | VO2max +0.40 (CAR-01) and +0.51 L/min (CAR-02) | +0.40 and +0.54 | Passed (calibrated) |

## Known mismatches

The tests print these every time they run, so they are not forgotten.

**1. Diets in people unlike the study participants (V-05, NUT-03).** The model matches people similar to those in NUT-02, but:

- a man of 92 kg with 28% body fat *gains* 0.74 kg of lean mass, where the target was within 0.3 kg of zero;
- a 72 kg athlete with 17% body fat who loses weight slowly *loses* 0.7% of lean mass, while NUT-03 reported +2.1% in 24 athletes.

Body fat probably affects the result of a diet too strongly in the model.

**2. Average growth over 24 weeks (V-07).** The model gives 7.7%, the source 4.8%. Part of the gap comes from mixed measuring methods, and we had to assume the number of weekly sets. Even compared with the MRI results alone the model is faster, so it is probably too optimistic for 5–6 months of training.

**3. The weakest characters (V-15).** The average man falls within the range of powerlifters, but the weakest 10% are at 3.97, below the lowest quartile of 4.57. Competitors are a selected group, and we did not tune numbers to hide the difference.

**4. Larger energy changes (V-02).** The target applies to small changes. At 1,000 kJ per day, an 80 kg person reaches half the change in 0.56 years, slightly faster than the accepted range.

## Tests we changed after seeing results

Readers have a right to know.

| Test | Change | Reason |
|---|---|---|
| V-01, V-02 | Energy change of 100 kJ instead of 1,000 kJ per day | The written definition was 100 kJ; the first test was wrong. Limits and parameters stayed the same |
| V-05 | Added a scenario similar to the participants of NUT-02 | The first scenario used bodies we had picked. Its misses are still recorded |
| V-15 | Judged by the average instead of the 10th and 90th percentiles | The plan only said "within the range". The 10th percentile is still recorded |

## Technical checks

| Check | Result |
|---|---|
| 10,000 random characters for 5 years | 18.2 million days, no impossible value |
| The same with extreme behaviour forced | No impossible value; 136 characters (1.4%) stopped with a clear error |
| Energy balance closes | Within 1e-9 MJ per day |
| Daily reasons add up to the change in weight | Within 1e-9 kg |
| Removing one source from a parameter | Stops the build, as intended |
| 200 characters for 5 years on one thread | 1.25 seconds on the development machine |

## Run it again

```bash
bash tools/test_all.sh release
```
