# Game design

## 1. Vision

> **FORMA is a body simulator that can always answer "why?".** You train one person for months, make decisions like a coach, and watch their body change for reasons you can trace.

The feeling we aim for is not "I am getting bigger" but "I am starting to understand how this works".

A feature that supports none of these four pillars is not built.

| Pillar | What it means in play |
|---|---|
| Honest cause and effect | Every change has a reason, an evidence label and a source |
| Effort you can feel | A heavy set is a moment, not a progress bar |
| Time is both opponent and friend | Progress takes weeks and months; players plan rather than click |
| Every body deserves respect | There is no ideal body and no penalty for body weight |

**Intended players (an assumption, not tested):** people who train or want to start, fans of simulation and management games, and students and coaches interested in physiology.

## 2. How it differs from other gym games

Many gym games reward training with exploding numbers and multipliers. FORMA keeps the parts that motivate and changes what drives them.

| Kept | Changed |
|---|---|
| The next goal is always clear | Goals are real abilities, not exploding numbers |
| The body visibly changes | Changes follow simulated mass |
| A new gym is a milestone | It adds choice and comfort, not a multiplier |
| Trainers help | They explain and plan; they give no muscle bonus |
| Competitions are the peak | They use performance calculated by the simulation |

There are no multipliers, because real training volume gives smaller and smaller returns ([science model, section 7](03-SCIENCE-MODEL.md#7-muscle-growth)).

## 3. Core loop

```
  PLAN  →  TRAIN  →  LIVE  →  RESULT  →  "WHY?"
          (key sets) (food,    (trend,    (learn,
                     sleep,    body,      change
                     work)     strength)  the plan)
     ▲────────────────────────────────────────┘
```

| Scale | Interesting decisions |
|---|---|
| One repetition | Hold position, control speed, push, or stop |
| One session | How much weight, when to stop, what to skip when tired |
| One week | Sets per muscle, rest days, work hours, shopping |
| One month | Eat more, less or the same; change focus; compete |
| One year | Become strong, fit, balanced or specialised |

Players perform only the key sets; the rest resolves automatically at the quality they usually play. Target: 12–15 minutes for one game week.

## 4. Lifting

All lifts share four controls: brace, move, balance and stop.

- **Strength comes from the character, quality from the player.** Clean play makes a set more efficient but never lifts more than the character can.
- Quality changes the training stimulus only within a narrow band, 85–100% (a design assumption). Full assistance is available without losing progress.
- **There is no stamina bar.** Players read what is left from bar speed, breathing and tremor.
- A failed lift is not a defeat screen. The safeties catch the bar and the game explains where strength ran out.
- Body proportions change the movement. Leaning forward because of long thighs is not a mistake.

## 5. Life outside the gym

- **Work** trades time and energy for money. Overtime takes hours of sleep.
- **A low budget still works.** Equipment type has no consistent effect on results (HYP-05), so a simple gym gives the same progress. Cheap protein works as long as there is enough of it.
- **Food** means shopping, cooking and choosing portions, not filling in a calorie table.
- **Friends and family** affect schedule and motivation.
- **Mental fatigue** lowers endurance, not maximal strength (FAT-05).

## 6. Player safety

These rules bind every feature. Their basis is in the [science model, section 14](03-SCIENCE-MODEL.md#14-psychology-supplements-and-performance-enhancing-substances).

1. Calorie numbers are hidden by default.
2. No body score, no "ideal" percentage and no praise for losing weight.
3. No ranking of body weight, body fat or muscle size.
4. Very low body fat and eating too little have real costs (HEA-05). They are never a winning strategy.
5. No daily login rewards and no streaks that are lost by resting.
6. Muscle soreness gives no points.
7. The game reminds players to take a break and sends no pressing notifications.
8. Characters are adults. The digital twin and the module on performance-enhancing substances are for adults only and off by default.
9. A help page will list professional services by country. **These contacts have not been researched yet** and must be verified before release.
10. "Educational model, not medical advice" appears at first launch and wherever health data is shown.

## 7. Modes

| Mode | Content | Stage |
|---|---|---|
| **FORMA Lab** | Experiments and side-by-side comparisons | M2, now |
| **Free training** | The gym without money or schedule | M3–M5 |
| **Career** | Life, programmes and competitions | M5, a 12-week version |
| **Competitive and online** | Ranked events, sharing, then a shared gym | After the vertical slice |

## 8. FORMA Lab

- **Clone** a character and change one thing.
- **Fast-forward** for years, **go back** to any day, then branch.
- **Repeat** hundreds of times, so the result is a range.
- **Compare** up to four plans.
- **Open the model:** every parameter shows its label, source and range.

| Opening question | Lesson |
|---|---|
| Two twins, 5 and 20 sets a week | More results, but not four times as much |
| Stop for 10 weeks, then return | A break does not erase everything |
| 100 people, the same programme | Some appear to fail because of measurement error |
| The scale jumps overnight | Mostly stored carbohydrate and water, not fat |
| The same energy shortfall, with and without lifting | What else is lost |
| The same diet, 5.5 or 8.5 hours of sleep | Sleep matters, but the evidence is small |

When evidence is weak, the Lab says so. That is part of the lesson.

## 9. Competition and business model

Powerlifting comes first, because its result follows directly from simulated strength. Bodybuilding comes last, because it carries the most risk for body image. Rapid dehydration to make weight is given no advantage.

**No pay-to-win.** Real money never buys strength, recovery or time. The current proposal is a one-time purchase without ads.

## 10. Balance

1. Physiology is never changed for balance. We tune money, time, life events and goals.
2. Every sensible strategy must be able to work, at a different speed and cost.
3. Extreme strategies have consequences that can be explained.
4. If something is realistic but boring, speed up time. Do not change the body.

## 11. The vertical slice

**In:** one gym, one 3D body, six lifts (squat, bench press, deadlift, pull-up, overhead press, row), a 12-week career, simple food and sleep, one job, one local powerlifting meet, and the "Why?" screen.

**Out:** city, vehicles, online play, bodybuilding, blood tests, performance-enhancing substances, digital twin and other sports.

| Sign that the design works | Target |
|---|---|
| After 30 minutes, players can explain one reason their character improved or stalled | 8 of 10 testers |
| Players can tell a light set from a heavy one without numbers | 8 of 10 |
| Players want to start the next week without being asked | 7 of 10 |
| Players feel judged about the character's body | 0 of 10 |
