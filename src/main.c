#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <math.h>

typedef struct {
    long long pointsCount;
    double circleRadius;
    unsigned int randomSeed;
    int pointsInside;
} ThreadData;

pthread_mutex_t counterMutex = PTHREAD_MUTEX_INITIALIZER;
int totalInsidePoints = 0;
int activeThreadsLimit = 4;
long long totalPointsGlobal = 1000000;
double radiusGlobal = 1.0;

void* calculateArea(void* arg) {
    ThreadData* data = (ThreadData*)arg;
    int localInside = 0;
    
    for (long long i = 0; i < data->pointsCount; i++) {
        double coordX = ((double)rand_r(&data->randomSeed) / RAND_MAX) * 2 * data->circleRadius - data->circleRadius;
        double coordY = ((double)rand_r(&data->randomSeed) / RAND_MAX) * 2 * data->circleRadius - data->circleRadius;
        
        if (coordX * coordX + coordY * coordY <= data->circleRadius * data->circleRadius) {
            localInside++;
        }
    }

    pthread_mutex_lock(&counterMutex);
    totalInsidePoints += localInside;
    pthread_mutex_unlock(&counterMutex);
    
    data->pointsInside = localInside;
    
    free(data);
}

void processArguments(int argc, char* argv[]) {
    int option;
    while ((option = getopt(argc, argv, "t:n:r:")) != -1) {
        switch (option) {
            case 't':
                activeThreadsLimit = atoi(optarg);
                break;
            case 'n':
                totalPointsGlobal = atoll(optarg);
                break;
            case 'r':
                radiusGlobal = atof(optarg);
                break;
        }
    }
}

double calculateAreaWithSingleThread(long long points, double radius) {
    int seed = 12345;
    int insideCount = 0;
    
    for (long long i = 0; i < points; i++) {
        double x = ((double)rand_r(&seed) / RAND_MAX) * 2 * radius - radius;
        double y = ((double)rand_r(&seed) / RAND_MAX) * 2 * radius - radius;
        
        if (x * x + y * y <= radius * radius) {
            insideCount++;
        }
    }
    
    double squareArea = 4 * radius * radius;
    return ((double)insideCount / points) * squareArea;
}

int main(int argc, char* argv[]) {
    processArguments(argc, argv);
    
    printf("info: \n");
    printf("Circle radius: %.2f\n", radiusGlobal);
    printf("Total points: %lld\n", totalPointsGlobal);
    printf("Thread limit: %d\n", activeThreadsLimit);
        
    int threadCount = activeThreadsLimit;
    long long basePoints = totalPointsGlobal / threadCount;
    
    pthread_t* threadArray = malloc(threadCount * sizeof(pthread_t));
        
    for (int i = 0; i < threadCount; i++) {
        ThreadData* threadInfo = malloc(sizeof(ThreadData));
        threadInfo->pointsCount = basePoints;
        threadInfo->circleRadius = radiusGlobal;
        threadInfo->randomSeed = i;
        
        pthread_create(&threadArray[i], NULL, calculateArea, threadInfo);
    }
    
    for (int i = 0; i < threadCount; i++) {
        pthread_join(threadArray[i], NULL);
    }
    
    double squareArea = 4 * radiusGlobal * radiusGlobal;
    double calculatedArea = ((double)totalInsidePoints / totalPointsGlobal) * squareArea;
    double exactArea = M_PI * radiusGlobal * radiusGlobal;
    
    printf("\nresults: \n");
    printf("area with montekarlo: %.6f\n", calculatedArea);
    printf("area with formula: %.6f\n", exactArea);
    
    double singleArea = calculateAreaWithSingleThread(totalPointsGlobal, radiusGlobal);
    
    free(threadArray);
    
    return 0;
}