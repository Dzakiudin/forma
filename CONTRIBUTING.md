# Contributing to FORMA

Thank you for looking. FORMA is early, small and open to being told it is wrong.

## Start here

1. Try [FORMA Lab](https://dzakiudin.github.io/forma/) and read the [README](README.md).
2. Say hello in [Discussions](https://github.com/Dzakiudin/forma/discussions). Tell us what you do and what you would like to work on.
3. For anything larger than a small fix, open an issue before you start, so nobody works on the same thing twice.

Everything public in this project is written in English. Simple English is fine.

No licence has been chosen yet. Before we merge a larger contribution, we will agree in the issue on how it may be used.

## If you know the science

Useful issues, in order of value:

- a number or claim that is wrong, with a source;
- a source that contradicts one of ours;
- a full text we have only read as an abstract (see *Read as* in the [evidence register](docs/research/evidence-register.md));
- one of the known gaps in the [science model](docs/03-SCIENCE-MODEL.md#16-open-gaps).

## Rules for the model

1. No number without a label and a reason. **Evidence** also needs a source. The build refuses anything else.
2. Never invent a reference, equation or statistic. If something is unknown, label it an **Assumption** and say so.
3. Write the validation target before you tune a number.
4. A change in results raises `kModelVersion` and needs a new reference hash, with an explanation.
5. `core/` stays free of graphics, files, clocks, networks and global state.

## Rules for the player

These protect people, and we do not trade them for features:

- no ideal body, no body score, no praise for losing weight, no ranking of body shape;
- no substance names, doses, cycles, combinations or methods of use;
- no diagnosis and no personal medical advice;
- adult characters only;
- pain and muscle soreness are never a sign of success.

## Before you open a pull request

- Run the tests listed in the [README](README.md#build-and-test).
- Add a test for behaviour you change.
- Keep the pull request to one subject and say what you did not test.
