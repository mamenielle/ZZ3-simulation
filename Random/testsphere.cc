#include <cmath>
#include <iomanip>
#include <iostream>
#include <string>

#include "CLHEP/Random/MTwistEngine.h"

int main(int argc, char * argv[])
{
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " StatusXX\n";
        return 1;
    }

    const std::string statusFile = argv[1];

    CLHEP::MTwistEngine engine;
    engine.restoreStatus(statusFile.c_str());

    constexpr long long numberOfPoints = 1000000000LL;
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

    std::cout << std::setprecision(15) << surface << '\n';
    return 0;
}