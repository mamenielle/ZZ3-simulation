#include <iomanip>
#include <iostream>
#include <string>

#include "CLHEP/Random/MTwistEngine.h"

namespace {

const int numberOfStatuses = 10;
const long drawsBetweenStatuses = 3000000000;

std::string statusName(int number)
{
    return std::string("status") + std::to_string(number);
}

} // namespace

int main()
{
    CLHEP::MTwistEngine generator;

    for (int i = 1; i <= numberOfStatuses; ++i) {
        const std::string filename = statusName(i);
        generator.saveStatus(filename.c_str());

        for (long j = 0; j < drawsBetweenStatuses; ++j) {
            generator.flat();
        }
    }

    CLHEP::MTwistEngine reference;
    const std::string firstFilename = statusName(1);
    reference.restoreStatus(firstFilename.c_str());

    for (int i = 1; i <= numberOfStatuses; ++i) {
        const std::string filename = statusName(i);

        CLHEP::MTwistEngine block;
        CLHEP::MTwistEngine replay;
        block.restoreStatus(filename.c_str());
        replay.restoreStatus(filename.c_str());

        //std::cout << filename << ": ";

        for (long j = 0; j < drawsBetweenStatuses; ++j) {
            const double expected = reference.flat();
            const double value = block.flat();
            const double repeatedValue = replay.flat();

            if (value != expected || value != repeatedValue) {
                //std::cerr << "\nErreur de vérification pour " << filename << '\n';
                return 1;
            }

            //std::cout << std::setprecision(17) << value << ' ';
        }

        //std::cout << '\n';
    }

    std::cout << "Tous les statuts ont été vérifiés.\n";
    return 0;
}
