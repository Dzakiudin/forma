// One squat, 120 times a second. How strong the lifter is comes from the daily simulation; where the lift gets
// hard comes from joint loads and body proportions. No graphics, no clock: the caller supplies input per step.
#pragma once
#include <array>
#include "forma/data_gen.hpp"
#include "forma/random.hpp"
#include "forma/result.hpp"
#include "forma/session.hpp"

namespace forma {

inline constexpr int kLiftStepsPerSecond = 120;
inline constexpr double kLiftStep = 1.0 / kLiftStepsPerSecond;
inline constexpr int kDepthPoints = 61;          // table between standing and the bottom
inline constexpr int kLiftBisectSteps = 14;       // about 0.01%
inline constexpr int kRepetitionLog = 64;
inline constexpr double kLiftProgress = 0.001;       // metres that count as still moving up
inline constexpr double kLiftTopTolerance = 0.005;   // metres from standing that end a repetition
inline constexpr double kLiftHeightMin = 120, kLiftHeightMax = 230, kLiftWeightMin = 30, kLiftWeightMax = 300;
inline constexpr double kLiftShapeMin = 0.85, kLiftShapeMax = 1.15;

/// Relative segment lengths; 1 is average.
struct Proportions { double thigh = 1, shank = 1, back = 1; };

struct Frame {
    double height_cm = 175, weight_kg = 75;
    Proportions shape{};
};

/// Side view. Metres, ankle at the origin, x points forward. Angles are stored as sine and cosine from vertical.
struct Posture {
    double shin_sin = 0, shin_cos = 1, thigh_sin = 0, thigh_cos = 1, trunk_sin = 0, trunk_cos = 1;
    double knee_x = 0, knee_y = 0, hip_x = 0, hip_y = 0, bar_x = 0, bar_y = 0;
    double hip_moment = 0, knee_moment = 0;      // newton metres, both legs together
    double centre_y = 0;                         // height of the common centre of mass
};
/// depth: 0 standing, 1 bottom. sway_m: centre of mass in front of the middle of the foot.
Posture posture(const Frame& f, double load_kg, double depth, double sway_m, const Params& p);

enum class LiftPhase { standing, lowering, rising, failed };
enum class LiftLimit { none, hips, thighs, balance, stopped };      // why the safeties took the bar

struct LiftSetup {
    Frame frame{};
    double load_kg = 0;
    double one_rm_kg = 0;            // right now, including fatigue from earlier sets
    double possible_repetitions = 1; // from the repetition table, not rounded
    bool help_balance = false, help_brace = false;
    Seed seed = 0;
};

struct LiftInput {
    double push = 0;                 // 0..1
    double lower = 0;                // 0..1
    double steer = 0;                // -1 towards the heels, 1 towards the toes
    bool brace = false;
    bool stop = false;               // give the bar to the safeties
};

struct RepetitionLog {
    double mean_speed = 0, slowest_speed = 0, slowest_height_m = 0, seconds = 0, sway_m = 0, brace = 0;
    bool deep = false;               // hip below knee; only these count
};

struct LiftState {
    LiftSetup setup{};
    LiftPhase phase = LiftPhase::standing;
    LiftLimit limit = LiftLimit::none;
    double height_m = 0, speed = 0;              // bar above its lowest point
    double range_m = 0;                          // bar travel from bottom to standing
    double sway_m = 0, sway_speed = 0, pressure_m = 0;
    double brace = 0;
    double effort = 0;                           // needed / available strength; above 1 the bar slows down
    double strength = 1;                         // what is left compared with the start of the set
    double seconds = 0;
    int repetitions = 0, shallow = 0;            // counted, and not deep enough
    std::array<RepetitionLog, kRepetitionLog> log{};

    // working values
    std::array<double, kDepthPoints> table{};    // bar height for each depth, from standing to bottom
    double hip_strength = 0, load_ratio = 1;
    double held_seconds = 0, since_turn = 0, stalled_seconds = 0, highest_m = 0, drift = 0;
    LiftLimit harder = LiftLimit::thighs;        // the joint closest to its limit at the highest point
    RepetitionLog current{};
    bool trial = false;              // finds the needed strength; no balance
    Random random{0, Stream::Measure};
};

Result<LiftState> begin_lift(const LiftSetup& setup, const Params& p);
void step_lift(LiftState& s, const LiftInput& input, const Params& p);
double lift_depth(const LiftState& s);                    // 0 standing, 1 bottom
Posture lift_posture(const LiftState& s, const Params& p);
double lift_quality(const LiftState& s, const Params& p); // 0..1, average of the counted repetitions
/// Setup for the next set of a session, so that both agree on strength and possible repetitions.
LiftSetup lift_setup(const SessionState& session, const Proportions& shape, double load_kg, double rest_seconds, Seed seed, const Params& p);
/// Adds the finished set to the session through the same rules as an automatic set.
Result<SetResult> finish_lift(SessionState& session, const LiftState& s, double rest_seconds, const Params& p);

}  // namespace forma
