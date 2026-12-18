/** ---------------------------------------------------------------------- *
  * neutronSimulation.c  Function to simulate a single neutron track in 1D *
  *                      (through water)                                   *
  *                                                                        *
  * This function updates variables to know how many neutrons will go      *
  * through water (escaped), how many were absorbed and how many           *
  * scatterings occured.                                                   *
  * ---------------------------------------------------------------------- **/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

// ---- Simulation constants 

#define NUM_NEUTRONS       1000000    // Number of neutrons to simulate
#define MATERIAL_THICKNESS      30.0  // Thickness of the material (cm)
#define MEAN_FREE_PATH           2.86 // Mean free path of thermal neutron in Water
#define P_SCAT                   0.7  // Probability of scattering
#define P_ABS                    0.3  // Probability of absorption (1 - P_SCAT)

// Next is a bad function to generate a random number between 0 and 1
// often coined by generative IA, they produce bad Scientific results
// Switch to the use of a generator adequate for scientific computing

/** ---------------------------------------------------------------------- *
  * randomUniform()                                                        *
  *                                                                        *
  * @brief  This function returns a double value uniformly distributed     *
  *         between 0 and 1                                                *
  *                                                                        *
  * @return An pseudorandom number between 0 and 1                         *
  * ---------------------------------------------------------------------- **/

double randomUniform() 
{
    return (double) rand() / (double)RAND_MAX;
}

/** ---------------------------------------------------------------------- *
  * sampleDistance()                                                       *
  *                                                                        *
  * @brief  Use a Negative Exponential distribution to sample the distance *
  *         to the next interaction (exponentially distributed)            *
  *                                                                        *
  * @param  The Mean free path of thermal neutron in this case it will be  *
  *         through water in cm                                            *
  *                                                                        *
  * @return An pseudorandom following the NegExp ditrib.                   *
  * ---------------------------------------------------------------------- **/

double sampleDistance(double meanFreePath) 
{
    return -meanFreePath * log(randomUniform());
}

/** ---------------------------------------------------------------------- *
  * The Main function launches the simulation and collects statistics      *
  * ---------------------------------------------------------------------- **/
  
int main() 
{
    // srand(time(NULL));  NEVER DO THIS FOR SCIENTIFIC COMPUTING AND DEBUGGING
	
    double neutron_paths[NUM_NEUTRONS];  // Array to store path lengths of each neutron

    int    escaped_neutrons  = 0;
    int    absorbed_neutrons = 0;
    int    numOfBouncing     = 0; // How many bouncing do we have

    // Loop over each neutron
    for (int i = 0; i < NUM_NEUTRONS; i++) 
    {
        double x_position    = 0.0;  // Starting position
        double path_length   = 0.0;  // Total distance traveled by the neutron
                                     // in 2 directions when bouncing
									 
        // Two possible issues > escpape of the neutron or absorbtion
        while (1) 
        {
            // Sample the distance to the next interaction with Neg Exp
            double distance = sampleDistance(MEAN_FREE_PATH);
			
            path_length += distance;
            x_position  += distance;

            // Check if neutron escapes the material
            if (x_position >= MATERIAL_THICKNESS) 
            {
                escaped_neutrons++;
                break;
            }

            // Randomly decide whether the neutron scatters or is absorbed
            double interaction_type = randomUniform();
            
            if (interaction_type < P_ABS)
            {
                absorbed_neutrons++;
                break;
            } 
            else // Neutron scatters, changes direction randomly (1D reflection)
			{
                if (randomUniform() < 0.5) 
                {
		            // Simulate bouncing back
                    x_position = fmax(0, x_position - 2 * distance);  
                    numOfBouncing++;
                }
            }
        }
		
        // The neutron path can be longer than the material thickness (when bouncing)
        neutron_paths[i] = path_length;
		
        // Remove comment when debugging
        // printf("neutron_paths[%d]= %f\n", i, neutron_paths[i]);
    }

    // Calculate and display the histogram of neutron path lengths
	
    int    num_bins = 30;           // 30 slots for the histogram
    int    histogram[num_bins];     // to study the distance distribution in cm
    double max_path_length = 30.0;  // Max path length for histogram
    double bin_width = max_path_length / num_bins;

    // Initialize the histogram bins
    for (int i = 0; i < num_bins; i++) 
    {
        histogram[i] = 0;
    }

    // Fill the histogram
    for (int i = 0; i < NUM_NEUTRONS; i++) 
    {
        int bin = (int)(neutron_paths[i] / bin_width);
		
        if (bin < num_bins) 
        {
            histogram[bin]++;
        }
    }

    // Print the histogram
    printf("\nNeutron Path Length Distribution:\n");

    for (int i = 0; i < num_bins; i++) 
    {
        double bin_start = i * bin_width;
        double bin_end   = (i + 1) * bin_width;
        
        printf("%.2f - %.2f cm: %d \n", bin_start, bin_end, histogram[i]);
    }

    // Output results
    printf("Escaped neutrons : %d\n", escaped_neutrons);
    printf("Absorbed neutrons: %d\n", absorbed_neutrons);
    printf("Number of bounces: %d\n", numOfBouncing);
    
    return 0;
}

/** ---------------------------------------------------------------------- **/
