#include "vehicle.h"

const char *vehicle_type_name(VehicleType type) {
    static const char *names[] = {"car", "bus", "truck", "ambulance", "motorcycle"};
    return names[type];
}

const char *direction_name(Direction direction) {
    static const char *names[] = {"North", "South", "East", "West"};
    return names[direction];
}
