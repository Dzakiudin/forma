#include "framework.hpp"
#include <cstring>
#include <limits>
#include <string>
#include "helpers.hpp"
#include "forma/history.hpp"
#include "forma/scenario.hpp"
using namespace assist;

static DayInput example_day(const Character& c) {
    const int h = static_cast<int>(c.day);
    DayInput d = ordinary_day(c, h % 11 * 60.0 - 250, P);
    d.sleep_hours = 6 + h % 4;
    d.training = nth_session(c.day, 9);
    if (h % 7 == 5) d.cardio = {40, .7};
    return d;
}

TEST(reasons_explain_the_whole_scale_change) {
    Character c = person(80, .2, 178, Sex::male, 3, false); double max = 0;
    for (int i = 0; i < 300; ++i) {
        const double length = c.scale_kg; const auto r = advance_day(c, example_day(c), P);
        CHECK(r.ok()); double total = 0;
        for (const auto& a : r.value.reason) if (std::strcmp(a.unit, "kg") == 0) total += a.delta;
        max = std::max(max, std::fabs(total - (c.scale_kg - length))); NEAR(r.value.delta_scale_kg, c.scale_kg - length, 1e-12);
    }
    RANGE(max, 0, 1e-9);
}
TEST(every_reason_has_a_label_source_and_explanation) {
    Character c = person(); int n = 0;
    for (int i = 0; i < 60; ++i) for (const auto& a : advance_day(c, example_day(c), P).value.reason) {
        const auto& m = kMechanism[std::size_t(a.mechanism)]; ++n;
        CHECK(std::strlen(m.explanation) > 10 && std::strlen(a.object) > 0 && std::strlen(a.unit) > 0);
        CHECK(m.label == Label::Assumption || std::strlen(m.source) > 0); CHECK(std::isfinite(a.delta));
    }
    CHECK(n > 500);
}
TEST(hypertrophy_reasons_match_muscle_change) {
    Character c = person();
    for (int i = 0; i < 30; ++i) { const double length = trained_muscle_kg(c); double j = 0;
        for (const auto& a : advance_day(c, example_day(c), P).value.reason) if (a.mechanism == Mechanism::hypertrophy || a.mechanism == Mechanism::muscle_loss) j += a.delta;
        NEAR(j, trained_muscle_kg(c) - length, 1e-12); }
}
TEST(bad_input_is_rejected_without_changing_the_character) {  // Review focus 2
    const Character start = person(); const double nan = std::numeric_limits<double>::quiet_NaN(), inf = std::numeric_limits<double>::infinity();
    const auto try_ = [&](auto change, const char* name) {
        for (double x : {nan, inf, -inf, -1.0, 1e12}) {
            Character c = start; DayInput d = ordinary_day(c, 0, P); change(d, x); const auto r = advance_day(c, d, P);
            if (r.error != Error::InvalidInput) std::printf("  %s = %g accepted\n", name, x);
            CHECK(r.error == Error::InvalidInput && r.field[0] != '\0'); CHECK(hash_state(c) == hash_state(start));
        }
    };
    try_([](auto& d, double x) { d.intake_kcal = x; }, "intake"); try_([](auto& d, double x) { d.protein_g = x; }, "protein");
    try_([](auto& d, double x) { d.carb_g = x; }, "carb"); try_([](auto& d, double x) { d.sleep_hours = x; }, "sleep");
    try_([](auto& d, double x) { d.cardio.minutes = x; }, "minutes"); try_([](auto& d, double x) { d.cardio.intensity = x; }, "intensity");
    try_([](auto& d, double x) { d.training.effective_sets[4] = x; }, "effective_sets"); try_([](auto& d, double x) { d.training.total_sets[4] = x; }, "total_sets");
    try_([](auto& d, double x) { d.training.failed_sets[4] = x; }, "failed_sets"); try_([](auto& d, double x) { d.training.lift_sets[2] = x; }, "lift_sets");
    try_([](auto& d, double x) { d.training.max_load[2] = x; }, "max_load"); try_([](auto& d, double x) { d.training.duration_minutes = x; }, "duration");
    try_([](auto& d, double x) { d.training.set_count = x; }, "set_count"); try_([](auto& d, double x) { d.training.load_sum = x; }, "load_sum");
    Character c = start; DayInput d = ordinary_day(c, 0, P); d.intake_kcal = 500; d.protein_g = 400; CHECK(advance_day(c, d, P).error == Error::InvalidInput);
}
TEST(total_fasting_stops_with_an_error) {  // Review focus 1
    Character c = person(); DayInput d; d.sleep_hours = 8; Error g = Error::None; std::uint64_t h = 0; Character before = c;
    for (; h < 2000 && g == Error::None; ++h) { before = c; g = advance_day_fast(c, d, P); }
    std::printf("  no food: the model stops on day %llu, weight %.1f kg\n", static_cast<unsigned long long>(h), c.scale_kg);
    CHECK(g == Error::OutsideModelRange); CHECK(hash_state(c) == hash_state(before)); RANGE(c.fat_kg, .1, 20);
}
TEST(constant_overeating_does_not_break_the_model) {
    Character c = person(); Error g = Error::None; for (int i = 0; i < 4000 && g == Error::None; ++i) g = advance_day_fast(c, eat(c, 9000), P);
    CHECK(std::isfinite(c.scale_kg)); CHECK(check_limits(c, P).ok());
}
TEST(fast_and_full_paths_agree) {
    Character a = person(), b = a; for (int i = 0; i < 200; ++i) { const auto d = example_day(a); advance_day(a, d, P); advance_day_fast(b, d, P); }
    CHECK(hash_state(a) == hash_state(b));
}
TEST(rewind_gives_the_same_state) {
    History r(person(80, .2, 178, Sex::male, 8, false), P); std::vector<std::uint64_t> h{hash_state(r.now())};
    for (int i = 0; i < 250; ++i) { r.advance(example_day(r.now())); h.push_back(hash_state(r.now())); }
    for (std::size_t t : {0u, 1u, 29u, 30u, 31u, 137u, 250u}) CHECK(hash_state(r.to_day(t).value) == h[t]);
    CHECK(r.to_day(251).error == Error::InvalidInput);
    CHECK(r.rewind(100) == Error::None && hash_state(r.now()) == h[100]);
    for (int i = 0; i < 150; ++i) r.advance(example_day(r.now()));
    CHECK(hash_state(r.now()) == h[250]);
    CHECK(r.rewind(60) == Error::None); DayInput d = example_day(r.now()); d.intake_kcal += 800; r.advance(d);   // new branch
    CHECK(hash_state(r.now()) != h[61]); CHECK(hash_state(r.to_day(60).value) == h[60]);
}
TEST(failed_input_does_not_enter_history) {
    History r(person(), P); DayInput d; d.sleep_hours = -1; CHECK(!r.advance(d).ok()); CHECK(r.now().day == 0 && r.to_day(0).ok() && !r.to_day(1).ok());
}
TEST(thread_count_does_not_change_results) {
    Scenario s; s.day_count = 200; s.spec = [](Seed) { return CharacterSpec{}; };
    s.day = [](const Character& c, std::uint64_t, const Params&) { return example_day(c); };
    const auto a = run_scenario(s, 60, 77, P, 1), b = run_scenario(s, 60, 77, P, 8), c = run_scenario(s, 60, 78, P, 8); bool diff = false;
    for (std::size_t i = 0; i < 60; ++i) { CHECK(hash_state(a.run[i].end) == hash_state(b.run[i].end)); diff = diff || hash_state(a.run[i].end) != hash_state(c.run[i].end); }
    CHECK(diff && a.error_count() == 0);
}
TEST(real_sessions_feed_the_day) {  // set by set -> day, no shortcuts
    Character c = person(); const double start = one_rm_kg(c, Lift::squat, P);
    for (int i = 0; i < 84; ++i) {
        DayInput d = ordinary_day(c, 0, P);
        if (i % 7 == 0 || i % 7 == 2 || i % 7 == 4) {
            SessionState s = begin_session(c); const double q = load_for(s, Lift::squat, 8, 2, P);
            for (int k = 0; k < 3; ++k) CHECK(resolve_set(s, {Lift::squat, q * (1 - .04 * k), 8, 150}, 1, P).value.repetitions >= 6);
            d.training = end_session(s, 25);
        }
        CHECK(advance_day(c, d, P).ok());
    }
    const auto q = std::size_t(slot(Muscle::quadriceps, 0)), b = std::size_t(slot(Muscle::biceps, 0));
    std::printf("  12 weeks of squats: 1RM +%.0f%%, thighs +%.1f%%, biceps +%.1f%%\n", 100 * (one_rm_kg(c, Lift::squat, P) / start - 1), 100 * (c.size[q] - 1), 100 * (c.size[b] - 1));
    RANGE(c.size[q], 1.03, 1.09); CHECK(c.size[b] == 1); CHECK(one_rm_kg(c, Lift::squat, P) > start * 1.1);
}
