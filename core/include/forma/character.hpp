// Character state. Every member is 8 bytes wide so snapshots and hashes contain no padding.
#pragma once
#include <array>
#include <cstdint>
#include "forma/random.hpp"
#include "forma/data_gen.hpp"
#include "forma/result.hpp"
#include "forma/units.hpp"

namespace forma {

inline constexpr std::uint64_t kModelVersion = 2;   // 2: short sleep shifts diet results even without training
inline constexpr int kSides = 2;                                  // left and right
inline constexpr int kSlotCount = kMuscleCount * kSides;                // slot = muscle * 2 + side
constexpr int slot(Muscle o, int side) { return static_cast<int>(o) * kSides + side; }
template <class T> using PerSlot = std::array<T, static_cast<std::size_t>(kSlotCount)>;
template <class T> using PerLift = std::array<T, static_cast<std::size_t>(kLiftCount)>;
template <class T> using PerDay = std::array<T, static_cast<std::size_t>(kDaysPerWeek)>;

enum class Sex : std::uint64_t { male, female };

struct CharacterSpec {
    Sex sex = Sex::male;
    double age_years = 25;
    double height_cm = 175;
    double weight_kg = 75;
    double fat_share = 0.20;
    double activity = 1;        // multiplier for daily movement outside exercise
    bool average_talent = false;     // true: every talent at its average, for experiments
};

struct Talent {                   // never shown to players as numbers
    double muscle_response = 1, muscle_ceiling = 1, strength = 1, repetitions_z = 0;
    double adaptation = 0, sleep_need_hours = 0, vo2_response = 1, hr_offset = 0;
};

struct Character {
    std::uint64_t model_version = kModelVersion;
    Seed seed = 0;
    std::uint64_t day = 0;      // number of days already lived
    Sex sex = Sex::male;
    double start_age_years = 0, height_cm = 0, activity = 1;
    Talent talent{};

    // tissue (kg)
    double fat_kg = 0, lean_kg = 0, glycogen_kg = 0, gut_kg = 0, fluid_kg = 0;
    double lean_energy_kg = 0;        // lean change from the energy balance since the start
    double lean_protected_kg = 0;   // the part training saved, decaying slowly
    double scale_kg = 0;          // last reading

    // starting reference
    double start_fat_kg = 0, start_lean_kg = 0, start_weight_kg = 0, start_ree_kcal = 0, start_maintenance_kcal = 0;
    double adaptation_kcal = 0;

    // muscle and strength
    double start_muscle_kg = 0;
    PerSlot<double> size{}, peak{};             // relative to untrained size
    PerDay<PerSlot<double>> muscle_sets{};            // effective sets over the last seven days
    PerLift<double> neural_fast{}, neural_slow{};
    PerDay<PerLift<double>> lift_sets{};
    PerLift<double> last_load{};            // fraction of 1RM when the lift was last trained

    // recovery
    PerSlot<double> local_fatigue{}, pending_soreness{}, soreness{}, familiarity{};
    double systemic_fatigue = 0, sleep_debt_hours = 0;

    // fitness
    double vo2max_l = 0, vo2_base_l = 0, vo2_ref_l = 0;
    PerDay<double> cardio_dose{};

    std::array<double, static_cast<std::size_t>(kDaysPerWeek)> tissue_weight{};
};
static_assert(sizeof(Character) % sizeof(double) == 0);

Result<Character> create_character(const CharacterSpec& spec, const Params& p, Seed seed);

double tissue_weight_kg(const Character& c, const Params& p);   // without gut content and fluid
double body_weight_kg(const Character& c, const Params& p);      // without scale error
double trained_muscle_kg(const Character& c);                      // muscle added by training
double muscle_percent(const Character& c);                          // average gain in muscle size
double measured_muscle_percent(const Character& c, const Params& p); // same, but through an imperfect measuring device
double ffmi(const Character& c, const Params& p);
double fat_share(const Character& c, const Params& p);
double age_years(const Character& c);
std::uint64_t hash_state(const Character& c);
/// Error::None while the state is inside the model's range; field names what was violated.
Result<int> check_limits(const Character& c, const Params& p);

}  // namespace forma
