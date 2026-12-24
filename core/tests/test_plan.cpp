#include "framework.hpp"
#include "helpers.hpp"
#include "forma/plan.hpp"
using namespace assist;

static Character run_plan(Character c, const Plan& r, int day, int* held = nullptr) {
    for (int i = 0; i < day; ++i) { const auto h = compose_day(c, r, P); if (held) *held += h.deficit_held; const auto g = advance_day_fast(c, h.input, P); CHECK(g == Error::None); if (g != Error::None) break; }
    return c;
}
TEST(phase_is_chosen_by_day) {
    Plan r(3); r[1].start_day = 10; r[2].start_day = 20;
    CHECK(&phase_at(r, 0) == &r[0]); CHECK(&phase_at(r, 9) == &r[0]); CHECK(&phase_at(r, 10) == &r[1]); CHECK(&phase_at(r, 500) == &r[2]);
}
TEST(weekly_volume_and_time) {
    Character c = person(); Plan r(1); r[0].weekly_sets = 12; r[0].cardio_minutes = 90; double set = 0, minutes = 0, cardio = 0;
    for (int i = 0; i < 7; ++i) { const auto h = compose_day(c, r, P).input; set += h.training.effective_sets[3]; minutes += h.training.duration_minutes; cardio += h.cardio.minutes; advance_day_fast(c, h, P); }
    NEAR(set, 12, 1e-9); NEAR(minutes, 12 * kLiftCount * P.minutes_per_set, 1e-9); NEAR(cardio, 90, 1e-9);
}
TEST(appetite_keeps_weight_and_a_deficit_lowers_it) {
    const Character a = person(); Plan r(1); r[0].weekly_sets = 0;
    NEAR(tissue_weight_kg(run_plan(a, r, 200), P), tissue_weight_kg(a, P), 0.8);
    r[0].offset_kcal = -500; RANGE(run_plan(a, r, 84).fat_kg - a.fat_kg, -5, -2.5);
}
TEST(same_deficit_with_or_without_training) {
    const Character a = person(); Plan r(1); r[0].offset_kcal = -500; r[0].weekly_sets = 0; const auto without = run_plan(a, r, 84); r[0].weekly_sets = 10; const auto with_ = run_plan(a, r, 84);
    CHECK(with_.lean_kg > without.lean_kg + 0.8);
}
TEST(lean_characters_do_not_run_deficits) {
    int held = 0; Plan r(1); r[0].offset_kcal = -700;
    const auto thin = run_plan(person(56, .12, 178), r, 60, &held); CHECK(held == 60); CHECK(tissue_weight_kg(thin, P) > 54);
    held = 0; const auto length = run_plan(person(75, .15, 178), r, 365 * 5, &held); CHECK(held > 0); CHECK(fat_share(length, P) > P.fat_min_male);
}
TEST(macronutrients_are_always_valid) {
    for (double offset : {-3000., -800., 0., 1500.}) for (double carb : {0., .5, .9}) for (double protein : {0., 1.6, 4.}) {
        Plan r(1); r[0].offset_kcal = offset; r[0].carb_share = carb; r[0].protein_g_per_kg = protein; run_plan(person(), r, 10);
    }
}
