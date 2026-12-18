#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

// Define constants
#define NUM_SIMULATIONS  1000
#define MEAN_FREE_PATH      2.86 // Mean free path in cm for Water
#define ABSORPTION_PROB     0.2  // Probability of absorption per collision
#define MAX_DISTANCE       20.0  // Boundary limit of the material (in cm)

// Global variables

int NbOfEscapes      = 0;
int NbOfScatterings  = 0;
int NbOfAbsorbptions = 0;

// Function to generate a random number between 0 and 1
double rand_double() {
    return (double)rand() / RAND_MAX;
}

// Function to generate a random direction in radians (0 to 2*pi)
double rand_direction() {
    return rand_double() * 2 * M_PI;
}

// Function to simulate a single neutron track in 2D
void simulate_neutron() {
    // Initial neutron position
    double x = 0.0;
    double y = 0.0;
    
    // Track the neutron's path until it's absorbed or leaves the boundary
	// The material geometry is a disk
	while (sqrt(x*x + y*y) < MAX_DISTANCE) 
	{
        // Generate a random step length with exponential distribution
        double step = -MEAN_FREE_PATH * log(1 - rand_double());
        
        // Generate a random scattering angle
        double angle = rand_direction();
        
        // Update the neutron's position
        x += step * cos(angle);
        y += step * sin(angle);
        
        // Check if the neutron is absorbed
        if (rand_double() < ABSORPTION_PROB) {
            printf("Neutron absorbed at position (%.2f, %.2f)\n", x, y);
			NbOfAbsorbptions++;
            return;
        }
        
        // Print the neutron's new position
        printf("Neutron scattered to position (%.2f, %.2f)\n", x, y);
		NbOfScatterings++;
    }
    
    // If the neutron leaves the boundary
    printf("Neutron escaped at position (%.2f, %.2f)\n", x, y);
	NbOfEscapes++;
}

int main() 
{
    // Bad seeding of the random number generator
    srand(time(NULL));
    
    // Run the simulation for a number of neutrons
    for (int i = 0; i < NUM_SIMULATIONS; i++) {
        printf("Simulation %d:\n", i + 1);
        simulate_neutron();
        printf("\n");
    }
	
    // Output results
    printf("Escaped neutrons     : %d\n", NbOfEscapes);
    printf("Absorbed neutrons    : %d\n", NbOfAbsorbptions);
    printf("Number of scatterings: %d\n", NbOfScatterings);

    return 0;
}
