/** ---------------------------------------------------------------------- *
  * neutronDroplet.c   Simulation Monte-Carlo du passage de neutrons       *
  *                    thermiques a travers une goutte d'eau (sphere 3D)   *
  *                                                                        *
  * Auteur : Claude (assistant IA d'Anthropic), a partir de                *
  *          neutronSimulation.c et neutronSimulation2D.c                  *
  *                                                                        *
  * Modele physique :                                                      *
  *   - la goutte est une sphere de rayon DROPLET_RADIUS centree en (0,0,0)*
  *   - un faisceau parallele (direction +z) eclaire la goutte ; chaque    *
  *     neutron entre en un point tire uniformement sur la section         *
  *     efficace geometrique (disque de rayon R)                           *
  *   - la distance entre deux interactions suit une loi exponentielle     *
  *   - a chaque interaction : absorption (P_ABS) ou diffusion isotrope 3D *
  *   - la sortie de la sphere est calculee exactement (intersection       *
  *     rayon/sphere) et non par un simple test apres le pas               *
  *                                                                        *
  * Compilation : gcc -O2 -o neutronDroplet neutronDroplet.c -lm           *
  * ---------------------------------------------------------------------- **/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>

/* ---- Constantes de simulation --------------------------------------- */

#define NUM_NEUTRONS     1000000    /* Nombre de neutrons simules            */
#define DROPLET_RADIUS        1.0   /* Rayon de la goutte (cm)               */
#define MEAN_FREE_PATH        2.86  /* Libre parcours moyen dans l'eau (cm)  */
#define P_ABS                 0.3   /* Probabilite d'absorption / collision  */
#define RNG_SEED          12345ULL  /* Graine fixe : resultats reproductibles*/

#define NUM_BINS             40     /* Nombre de classes de l'histogramme    */
#define MAX_PATH_HISTO        8.0   /* Longueur de trajet maximale affichee  */

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* ---- Generateur pseudo-aleatoire (xoshiro256**) ----------------------- *
 * Bien meilleur que rand() pour le calcul scientifique : longue periode,  *
 * bonne qualite statistique, et totalement reproductible.                 *
 * ---------------------------------------------------------------------- */

static uint64_t rngState[4];

static uint64_t rotl(uint64_t x, int k)
{
    return (x << k) | (x >> (64 - k));
}

/* SplitMix64 : sert uniquement a initialiser l'etat de xoshiro256** */
static uint64_t splitMix64(uint64_t *s)
{
    uint64_t z = (*s += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

static void rngSeed(uint64_t seed)
{
    for (int i = 0; i < 4; i++)
        rngState[i] = splitMix64(&seed);
}

static uint64_t rngNext(void)
{
    uint64_t result = rotl(rngState[1] * 5, 7) * 9;
    uint64_t t      = rngState[1] << 17;

    rngState[2] ^= rngState[0];
    rngState[3] ^= rngState[1];
    rngState[1] ^= rngState[2];
    rngState[0] ^= rngState[3];
    rngState[2] ^= t;
    rngState[3]  = rotl(rngState[3], 45);

    return result;
}

/** @brief  Nombre uniforme dans ]0, 1[ (jamais 0, donc log() est sans risque) */
static double randomUniform(void)
{
    /* 53 bits aleatoires -> double ; le +0.5 exclut 0 et 1 */
    return ((double)(rngNext() >> 11) + 0.5) * (1.0 / 9007199254740992.0);
}

/* ---- Outils geometriques ---------------------------------------------- */

typedef struct { double x, y, z; } Vec3;

/** @brief  Distance du libre parcours, loi exponentielle negative */
static double sampleDistance(double meanFreePath)
{
    return -meanFreePath * log(randomUniform());
}

/** @brief  Direction isotrope uniforme sur la sphere unite */
static Vec3 sampleIsotropicDirection(void)
{
    double cosTheta = 2.0 * randomUniform() - 1.0;      /* uniforme dans [-1,1] */
    double sinTheta = sqrt(1.0 - cosTheta * cosTheta);
    double phi      = 2.0 * M_PI * randomUniform();

    Vec3 d = { sinTheta * cos(phi), sinTheta * sin(phi), cosTheta };
    return d;
}

/** @brief  Distance entre la position p (dans la sphere) et la surface,
  *         le long de la direction unitaire d.
  *         On resout |p + t d|^2 = R^2 avec t > 0.                          */
static double distanceToSurface(Vec3 p, Vec3 d, double radius)
{
    double b    = p.x * d.x + p.y * d.y + p.z * d.z;          /* p . d       */
    double c    = p.x * p.x + p.y * p.y + p.z * p.z
                  - radius * radius;                          /* |p|^2 - R^2 */
    double disc = b * b - c;

    if (disc < 0.0) disc = 0.0;      /* protection contre l'erreur d'arrondi */
    return -b + sqrt(disc);
}

/* ---- Resultats de la simulation --------------------------------------- */

typedef struct
{
    long absorbed;                 /* Neutrons absorbes dans la goutte        */
    long transmitted;              /* Sortis cote aval   (z > 0)              */
    long reflected;                /* Sortis cote amont  (z <= 0)             */
    long noInteraction;            /* Traverses sans aucune collision         */
    long scatterings;              /* Nombre total de diffusions              */
    long histogram[NUM_BINS];      /* Distribution des longueurs de trajet    */
} Stats;

/** ---------------------------------------------------------------------- *
  * simulateNeutron()                                                      *
  *                                                                        *
  * @brief  Suit un neutron depuis son entree dans la goutte jusqu'a son   *
  *         absorption ou sa sortie, et met a jour les statistiques.       *
  * ---------------------------------------------------------------------- **/
static void simulateNeutron(Stats *stats)
{
    /* -- Entree : point uniforme sur le disque eclaire, puis projection  *
     *    sur la face amont de la sphere                                   */
    double r   = DROPLET_RADIUS * sqrt(randomUniform());
    double phi = 2.0 * M_PI * randomUniform();

    Vec3 pos = { r * cos(phi),
                 r * sin(phi),
                 -sqrt(DROPLET_RADIUS * DROPLET_RADIUS - r * r) };
    Vec3 dir = { 0.0, 0.0, 1.0 };               /* Faisceau suivant +z */

    double pathLength   = 0.0;
    int    interactions = 0;

    while (1)
    {
        double step    = sampleDistance(MEAN_FREE_PATH);
        double toEdge  = distanceToSurface(pos, dir, DROPLET_RADIUS);

        /* Le neutron atteint la surface avant d'interagir : il sort */
        if (step >= toEdge)
        {
            pathLength += toEdge;
            pos.x += toEdge * dir.x;
            pos.y += toEdge * dir.y;
            pos.z += toEdge * dir.z;

            if (pos.z > 0.0) stats->transmitted++;
            else             stats->reflected++;

            if (interactions == 0) stats->noInteraction++;
            break;
        }

        /* Sinon il avance jusqu'au point d'interaction */
        pathLength += step;
        pos.x += step * dir.x;
        pos.y += step * dir.y;
        pos.z += step * dir.z;
        interactions++;

        if (randomUniform() < P_ABS)
        {
            stats->absorbed++;
            break;
        }

        /* Diffusion : nouvelle direction isotrope */
        stats->scatterings++;
        dir = sampleIsotropicDirection();
    }

    /* Mise a jour de l'histogramme (les trajets trop longs sont ignores) */
    int bin = (int)(pathLength / (MAX_PATH_HISTO / NUM_BINS));
    if (bin < NUM_BINS)
        stats->histogram[bin]++;
}

/** ---------------------------------------------------------------------- *
  * main() : lance la simulation puis affiche les resultats                *
  * ---------------------------------------------------------------------- **/
int main(void)
{
    Stats stats = {0};

    /* Graine fixe : indispensable pour reproduire et deboguer un calcul */
    rngSeed(RNG_SEED);

    for (long i = 0; i < NUM_NEUTRONS; i++)
        simulateNeutron(&stats);

    /* -- Histogramme des longueurs de trajet -- */
    double binWidth = MAX_PATH_HISTO / NUM_BINS;

    printf("\nDistribution des longueurs de trajet (cm) :\n");
    for (int i = 0; i < NUM_BINS; i++)
        printf("%5.2f - %5.2f cm : %ld\n", i * binWidth, (i + 1) * binWidth,
               stats.histogram[i]);

    /* -- Bilan -- */
    double n = (double)NUM_NEUTRONS;

    printf("\n--- Bilan (%d neutrons, goutte de rayon %.2f cm) ---\n",
           NUM_NEUTRONS, DROPLET_RADIUS);
    printf("Transmis (aval)        : %ld (%.2f %%)\n",
           stats.transmitted, 100.0 * stats.transmitted / n);
    printf("Reflechis (amont)      : %ld (%.2f %%)\n",
           stats.reflected, 100.0 * stats.reflected / n);
    printf("Absorbes               : %ld (%.2f %%)\n",
           stats.absorbed, 100.0 * stats.absorbed / n);
    printf("Sans aucune collision  : %ld (%.2f %%)\n",
           stats.noInteraction, 100.0 * stats.noInteraction / n);
    printf("Nombre de diffusions   : %ld\n", stats.scatterings);

    return 0;
}

/** ---------------------------------------------------------------------- **/
