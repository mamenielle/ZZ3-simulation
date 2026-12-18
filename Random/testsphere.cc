#include <cmath>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "CLHEP/Random/MTwistEngine.h"

double mean(const std::vector<double>& values)
{
    if (values.empty()) return 0.0;
    double sum = 0.0;
    for (double v : values) sum += v;
    return sum / static_cast<double>(values.size());
}

// Variance empirique corrigée (division par n - 1)
double variance(const std::vector<double>& values)
{
    const std::size_t n = values.size();
    if (n < 2) return 0.0;

    const double m = mean(values);
    double sum = 0.0;
    for (double v : values) sum += (v - m) * (v - m);
    return sum / static_cast<double>(n - 1);
}

// Demi-largeur de l'intervalle de confiance sur la moyenne
double confidenceInterval(const std::vector<double>& values, double z = 1.96)
{
    const std::size_t n = values.size();
    if (n < 2) return 0.0;
    return z * std::sqrt(variance(values) / static_cast<double>(n));
}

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