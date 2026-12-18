#include <cmath>
#include <iomanip>
#include <iostream>

#include "CLHEP/Random/MTwistEngine.h"

int main()
{
    constexpr long long numberOfPoints = 1000000000LL;
    constexpr int numberOfReplicates = 10;

    for (int replicate = 1; replicate <= numberOfReplicates; ++replicate) {
        CLHEP::MTwistEngine engine;

        long long inside = 0;

        for (long long i = 0; i < numberOfPoints; ++i) {
            const double x = 2.0 * engine.flat() - 1.0;
            const double y = 2.0 * engine.flat() - 1.0;
            const double z = 2.0 * engine.flat() - 1.0;

            if (x * x + y * y + z * z <= 1.0)
                ++inside;
        }

        const double volume =
            8.0 * static_cast<double>(inside) /
            static_cast<double>(numberOfPoints);

        const double surface = 3.0 * volume;

        std::cout << std::setprecision(15)
                  << "Replicate " << replicate
                  << ": " << surface << '\n';
    }
}