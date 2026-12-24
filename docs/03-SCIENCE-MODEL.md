# Science model

What the FORMA simulation calculates, where the numbers come from and how sure we are.

- Codes such as `HYP-01` point to the [evidence register](research/evidence-register.md), which lists DOI, population, strength of evidence and limitations.
- Every parameter is in `data/params`, with its label, range, reason and source.
- Results and known mismatches are in the [validation report](reports/M1-validation.md).
- This document covers the planned game too. Parts that are not in the code yet are marked **planned**.

**FORMA is an educational model. It does not predict what will happen to your body and does not replace a doctor or another professional.**

## 1. Honesty rules

Every mechanism carries one label, which players can also see.

| Label | Meaning | Parameters |
|---|---|---|
| **Evidence** | Direction and approximate size are supported by human research | 33 |
| **Estimate** | The direction is supported; we calibrated the formula or the number | 56 |
| **Assumption** | A design choice, because data are missing or not read yet | 117 |
| **Simplification** | Known to be more complicated, kept simple on purpose | 20 |

1. A number without a label and reason, or an Evidence number without a source, stops the build.
2. Before a number enters the code, we read the full text. If it is not accessible, only numbers in the abstract may be used. Of 122 sources, 24 have been read in full text or in part, and 98 as abstracts.
3. Results are shown as ranges where individuals differ.
4. A validation target is written before a number is tuned.
5. A mechanism that cannot be simulated honestly goes to [section 15](#15-deliberately-not-simulated).

The approach follows the ideas in MET-02: state the purpose, record versions, report uncertainty and write down limits.

## 2. Three time scales

| Scale | Step | What is calculated | Status |
|---|---|---|---|
| Repetition | 1/120 second | Bar path, joint loads, speed, balance, failure | Squat in the code |
| Session | Per set and rest period | Repetitions, fatigue, effective sets | In the code |
| Day | One day | Body composition, muscle, strength, fitness, sleep | In the code |

There is no shortcut from "played well" to "gained muscle". Sets create a stimulus, and the daily model decides what the body does with it.

## 3. Creating a character

Genetics sets the *starting point* and *speed*. It never rules out improvement.

| Property | How it is set | Label and basis |
|---|---|---|
| Starting muscle mass | From height, weight, sex and body fat | Estimate, ANT-01 |
| Speed of muscle growth | Varies between people, always above zero | Estimate, HYP-10, HYP-11 |
| Ceiling for muscle size | On average 1.35 times untrained size | Assumption, checked against HYP-16 |
| VO2max response | Varies widely; partly inherited | Estimate, CAR-01 |
| Baseline strength | Varies between people | Assumption, ANT-05 |

- **Men and women** gain a similar *percentage* of muscle. Women on average start with less absolute mass (HYP-13).
- **Heritability describes populations.** FORMA never says "your genetics are 47%".
- Characters are at least 18 years old.

## 4. Energy and body composition

```
energy in − energy out = 39.5·Δfat + 7.6·Δlean + 17.6·Δglycogen     (MJ per kg)     Evidence, END-01
```

| Part of energy out | Formula (kcal per day) | Label and basis |
|---|---|---|
| Rest, starting value | 370 + 21.6 × fat-free mass | Evidence, END-04 |
| Rest, change | 3.2 × Δfat + 22 × Δlean | Evidence, END-15 |
| Daily activity | 10 × activity level × weight | Evidence, END-15 |
| Exercise | (MET − 1) × weight × hours × (1 − 0.28) | END-13; compensation is an Estimate, END-06 |
| Digesting food | intake × (0.10 + 0.22 × (protein share − 0.15)) | Estimate, END-09 |
| Metabolic adaptation | Moves toward 0.14 × the change in intake, over 14 days | Estimate, END-15, END-10; the 14 days are an Assumption |
| Building tissue | 180 × Δfat + 230 × Δlean | Evidence, END-15 |

**Fat or lean?** The energy gap is split with the Forbes relation (END-15, END-03):

```
Δlean / Δfat = (10.4 / fat mass) × φ
```

φ is 1 without lifting and falls to 0.55 when a person lifts in a deficit. This is an **Estimate**, calibrated so that lifting in a deficit of about 500 kcal keeps fat-free mass roughly stable, as in NUT-02. Too little protein (NUT-05), very fast weight loss (NUT-03) or short sleep weaken the protection.

The sleep effect is small on purpose. SLP-03 had 10 people for 14 days, and by our calculation the tissue energy did not balance between its conditions, so part of the "lean" loss was probably water.

Eating more than needed does not speed up muscle growth in the model. A faster surplus mainly adds fat (NUT-04).

## 5. Why the scale moves

Scale weight = tissue + glycogen and its water + gut content + fluid + scale error.

- Each gram of glycogen is stored with about 2.7 g of water (END-01), or at least 3 g according to END-11. A 400 g change moves the scale by about 1.5 kg without any change in fat.
- Gut content and daily fluid changes are **Assumptions**.

## 6. Stimulus from a set

```
effective sets = Σ role × closeness to failure × rest × load range
```

| Factor | Value | Label and basis |
|---|---|---|
| Role | 1 for main muscles, 0.5 for assisting muscles | Evidence, HYP-01 |
| Closeness to failure | Full with 0–2 repetitions left, then slowly less | Direction HYP-03, HYP-04; slope is an Assumption |
| Rest between sets | Full from 90 seconds, 0.86 at 60 seconds | Estimate, HYP-08 |
| Load | Equal from light to heavy as long as sets are hard | HYP-06; the lower limit is an Assumption |
| Frequency, tempo, equipment | No bonus when weekly sets are equal | HYP-01, HYP-05, HYP-07 |

Training to failure is not required for growth. It slows recovery for 24–48 hours (FAT-03).

## 7. Muscle growth

Each muscle moves toward the size its weekly training can maintain:

```
target size = 1 + (ceiling − 1) · (1 − e^(−sets/8))
change per week = 0.0226 · response · nutrition · (target size − size)
```

| Effective sets per week | 2 | 5 | 10 | 12 | 20 | 30 |
|---|---|---|---|---|---|---|
| Size gain after 12 weeks, average beginner | 1.8% | 3.9% | 5.9% | 6.4% | 7.6% | 8.1% |

- **Evidence:** more sets give more growth with smaller and smaller returns (HYP-01, HYP-02).
- **Estimate:** the exponential shape, the 8 sets and the speed, calibrated to 12-week results.
- **Assumption:** the average ceiling of 1.35.

A plateau appears from the formula, without a level cap. Muscle soreness and muscle damage do **not** cause growth in the model (HYP-14, FAT-04).

## 8. Strength

```
1RM = baseline × size of the muscles involved × (1 + skill)
skill(t) = 0.24·(1 − e^(−t/8)) + 0.27·(1 − e^(−t/45))        t = weeks of practising that lift
```

- **Evidence:** early strength gains come mainly from the nervous system (STR-03), and strength improves most in the lift that is trained (STR-04).
- **Estimate:** both skill parts are calibrated to STR-01, which followed 14,690 people.
- Loads of 80% of 1RM and above improve skill faster (HYP-05, HYP-06).

## 9. Stopping and returning

- With less training the target size drops, and muscle slowly shrinks at the same rate.
- **Muscle memory:** below a previous peak, growth is 1.5 times faster. This is an **Assumption**. DET-02 supports fast recovery, but its abstract does not give a size, and the cell mechanism is not proven to help (DET-03).

## 10. Repetitions and failure

Repetitions at a given load follow the table in STR-05: on average about 5 at 90% of 1RM and 15 at 70%, with large differences between people. The bench press and leg press have their own curves.

### One squat, 120 times a second

`core/src/lift.cpp` simulates one squat repetition by repetition. The day and session models decide how strong the lifter is. The squat model decides where the lift gets hard and why it ends.

- **Posture.** A flat side view with shin, thigh and trunk. The trunk leans exactly as far as is needed to keep the weight over the middle of the foot, so longer thighs lead to more lean without a special rule (ANT-04).
- **Difficulty.** Load and body segments create moments at the hip and knee. The harder joint decides. One constant strength per joint is a **Simplification**: real strength changes with the angle.
- **Speed.** Force falls linearly with speed. Turning around quickly adds force that fades within about a tenth of a second.
- **Fatigue in a set.** Strength falls so that the last repetition in the table above is as hard as a single maximum. A lift ends where the bar stops, not when a counter runs out.
- **Balance.** An inverted pendulum with a pressure point that must stay under the foot (BIO-01). The reflexes, sway and steering strength are **Assumptions**.
- **Bracing.** A loose trunk costs a few percent of strength. The size is an **Assumption**.

Seven numbers were fitted together to published bar speeds: nine loads in 80 trained men (STR-10) and the last repetition of a three-repetition maximum (STR-11).

| Check | Study | Model |
|---|---|---|
| Average speed at 40, 60, 80, 90 and 100% of 1RM (V-17) | 1.19, 0.95, 0.67, 0.50, 0.32 m/s | 1.19, 0.95, 0.68, 0.52, 0.29 m/s |
| Slowest point of a last repetition (V-18) | 0.11 m/s at 24 cm | 0.14 m/s at 26 cm |
| Extra trunk lean between bottom and slowest point (V-18) | 7.8 degrees | about 7 degrees |
| Second speed peak (V-18) | 0.82 m/s | 1.00 m/s |
| Length of that repetition (V-18) | 2.8 s | 2.1 s |

These numbers were used for fitting, so this shows that the model can describe the studies. It is not an independent test. The model leaves the slow part too quickly, which is the clearest known error. The studies also measured young trained men, so other lifters are an extrapolation.

### Seven more movements

`core/src/move.cpp` adds the deadlift, bench press, overhead press, barbell row, pull-up, push-up and dip. They use the same engine for speed, fatigue and failure. The squat gives exactly the same numbers as before.

- **Deadlift.** Difficulty comes from the moment at the hip, as in the squat. The bar starts on the floor. Shin angle, shoulder position and hip height at the start are **Assumptions**; the order of knees first and hips later follows STR-14.
- **Arm movements.** We found no usable strength curves for the whole arm, so one curve per movement says where in the range it is hardest. It is fitted to bar speeds. This is a **Simplification**.
- **Body weight.** A pull-up or dip lifts the whole body, a **Simplification** because the forearms hardly move. In a push-up the load on the hands follows from the masses of the segments: 67% of body weight. STR-20 found more load in the low position than in the high one; the model uses one value.
- **Push-up and dip strength** is taken from the bench press, with 10% more for the dip. This is an **Assumption** without a study behind it.

| Check | Study | Model |
|---|---|---|
| Deadlift at 40, 60, 80, 90, 100% (V-20) | 1.02, 0.80, 0.57, 0.45 (STR-13), 0.24 m/s (STR-22) | 0.96, 0.82, 0.62, 0.47, 0.23 m/s |
| Bench press at the same loads (V-21) | 1.09, 0.79, 0.49, 0.34, 0.19 m/s (STR-15) | 1.09, 0.80, 0.51, 0.34, 0.12 m/s |
| Bench press at 1RM: slowest point (V-21) | 0.095 m/s at 50% of the range (STR-16) | 0.05 m/s at 43% |
| Overhead press at the same loads (V-22) | 1.15, 0.82, 0.50, 0.35, 0.19 m/s (STR-17) | 1.12, 0.82, 0.53, 0.36, 0.13 m/s |
| Overhead press at 1RM: slowest point (V-22) | 0.11 m/s at 46% (STR-17) | 0.04 m/s at 44% |
| Row at the same loads (V-23) | 1.20, 0.95, 0.70, 0.58, 0.46 m/s (STR-18, lying on a bench) | 1.20, 0.96, 0.73, 0.60, 0.39 m/s |
| Pull-up at 1RM (V-23) | 0.20 m/s (STR-19) | 0.15 m/s |
| Range of a dip (V-24) | 0.35 m (STR-21) | 0.39 m |

Again these are fits, not independent tests. **Known mismatches:**

- A true maximum is too slow in every arm movement. Matching it would need several percent of spare strength at 1RM, and then sets no longer end where the repetition table says. We chose the correct number of repetitions. The tests allow 0.10 m/s here and 0.04 to 0.065 m/s at lighter loads.
- The two deadlift studies disagree at 1RM: 0.33 m/s in STR-13 and 0.24 m/s in STR-22. The model sits at the lower one.
- An average untrained man in the model cannot do a single push-up, pull-up or dip. For the push-up that is probably too pessimistic. It follows from the starting strength in the bench press and the assumption above.
- Grip strength is missing, although it limits heavy deadlifts (STR-23).

## 11. Recovery, sleep and soreness

| Mechanism | Design | Label and basis |
|---|---|---|
| Local fatigue | Per muscle, halves in about a day; more after failure | Estimate, FAT-03 |
| Whole-body fatigue | From total training and lost sleep | Assumption; the classic model is known to be unstable (FAT-02) |
| Short sleep | Lowers strength and endurance; a night without sleep lowers protein synthesis | Evidence for the direction, SLP-01, SLP-02 |
| Muscle soreness | From unfamiliar work; affects comfort only | Assumption for size; not a measure of success, FAT-04 |

FORMA has no "overtraining meter", because no single test identifies overtraining (FAT-01).

## 12. Cardio

- Training raises VO2max by an amount calibrated to CAR-01 and CAR-02, with large differences between people.
- Average maximum heart rate is 208 − 0.7 × age (CAR-04).
- After stopping, VO2max falls: −7% by day 21 and −16% by day 56 in CAR-03, a study of only 7 people. Beyond 84 days the curve is an extrapolation.
- Cardio does not "kill gains": CON-01 found almost no loss of muscle growth or maximal strength, and a small loss of explosive strength.

## 13. Nutrition, health and injury

- **Protein** helps up to about 1.6 g per kg per day, then the curve flattens (NUT-01).
- **Too little energy** harms health and performance (HEA-05). FORMA Lab does not offer a deficit to characters who are already lean or underweight.
- **Injury** rates per 1,000 hours come from INJ-01 and INJ-02. Fatigue and sudden jumps in training shift the risk by 0.5–2 times, which is an **Assumption**. We do not use the acute:chronic workload ratio, because the evidence does not support it (INJ-03). Strength training itself is linked to fewer sports injuries (INJ-04).
- **Planned:** a virtual health check that shows trends and uncertainty, never the name of a disease. Reference ranges have no sources yet, so it is not ready.

## 14. Psychology, supplements and performance-enhancing substances

**Three findings shape the design:** calorie tracking can worsen eating disorders (PSY-03), comparing bodies online is linked to worse body image (PSY-04), and exercise addiction occurs more often alongside eating disorders (PSY-05). The resulting rules are in the [game design, section 6](01-GAME-DESIGN.md#6-player-safety).

**Supplements (planned).** Few have good evidence (SUP-01). Creatine and caffeine come first (SUP-02, SUP-03).

**Performance-enhancing substances (planned, educational, off by default).** Exposure appears only as an abstract category: none, low, moderate or high. Benefits always come with their consequences for the heart, mortality and hormones (AAS-01 to AAS-05). Substance names, doses, cycles, combinations and methods of use are banned from all text and data, and the Lab may never search for an "optimal" exposure.

## 15. Deliberately not simulated

| Topic | Reason |
|---|---|
| Menstrual phase as a performance modifier | A meta-analysis found a very small average effect with large differences between studies ([McNulty et al. 2020](https://doi.org/10.1007/s40279-020-01319-3)) |
| Daily hormones as the driver of growth | No source in the register supports numbers for one person |
| Exact shifts between muscle fibre types | The evidence is not uniform (HYP-15) |
| Muscle activation (EMG) as a measure of growth | EMG cannot be read directly as growth or strength (BIO-03) |
| Life expectancy, diagnosis and personal disease risk | Cannot be justified, and it is medical |

## 16. Open gaps

| Gap | Needed before |
|---|---|
| Body fat affects lean mass too strongly during a diet, especially in lean athletes (V-05, NUT-03) | The model is presented as more than a prototype |
| Muscle growth over 5–6 months is probably too fast (V-07) | The same |
| Full texts of HYP-01, HYP-03, CAR-03, STR-01 and NUT-02 | The same |
| Measurement error of scales, tape measures and body fat devices | The same |
| **Review by exercise physiologists and doctors** | The same |
| Maximum joint strength at each angle; for now one constant per joint | M4 |
| How fat storage differs between body regions and people | M4 |
| Strength curves of the arm movements, grip strength, and measured push-up and dip strength | M5 |
| Recovery time by type of injury | M5 |
| Reference ranges for blood markers | Health check module |
| Effects of substances on blood lipids, liver, kidneys and fertility | Substance module |

If you can help close one of these gaps, please [open an issue](https://github.com/Dzakiudin/forma/issues).
