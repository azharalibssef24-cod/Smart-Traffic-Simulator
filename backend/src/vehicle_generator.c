#include <stdlib.h>
#include "statistics.h"
#include "vehicle_generator.h"

void generateVehicles(TrafficQueue queues[4], int total, unsigned seed) {
    srand(seed);
    for (int i = 0; i < total; ++i) {
        Direction direction = (Direction)(rand() % 4);
        while (queues[direction].count == MAX_VEHICLES)
            direction = (Direction)((direction + 1) % 4);
        VehicleType type = (VehicleType)(rand() % 5);
        Vehicle vehicle = {1001 + i, type, direction, type == AMBULANCE ? 2 : 1, 0};
        enqueue(&queues[direction], vehicle);
        recordGeneratedVehicle();
    }
}
