// Prints the person of the prototype as JSON for export_figure.mjs.
#include <cstdio>
#include "../Source/Forma/Core/lifter.hpp"
int main() {
    using namespace forma;
    const Params p{};
    const Character c = trained_lifter(p);
    std::printf("{\"height\":%.17g,\"weight\":%.17g,\"fatKg\":%.17g,\"startFatKg\":%.17g,\"startWeight\":%.17g,\"oneRm\":%.17g,\"day\":%llu,\"growth\":[", c.height_cm, body_weight_kg(c, p), c.fat_kg, c.start_fat_kg, c.start_weight_kg, one_rm_kg(c, Lift::squat, p), static_cast<unsigned long long>(c.day));
    for (int m = 0; m < kMuscleCount; ++m) std::printf("%s%.17g", m ? "," : "", (c.size[static_cast<std::size_t>(2 * m)] + c.size[static_cast<std::size_t>(2 * m + 1)]) / 2 - 1);
    std::printf("]}\n");
}
