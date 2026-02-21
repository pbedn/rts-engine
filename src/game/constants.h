// Maximum number of tiles a unit can have in its movement queue
// Fixed-size to avoid dynamic allocation at this stage
#define MAX_PATH_LENGTH 128
#define MAX_UNITS 16
#define MAX_BUILDINGS 32
#define MAX_RESOURCES 32
#define MAX_PLAYERS 2

// Map properties
#define MAP_WIDTH 30
#define MAP_HEIGHT 20
#define TILE_SIZE 32

// Phase 5
#define BUILDING_FOOTPRINT_W 2
#define BUILDING_FOOTPRINT_H 2
#define BUILDING_POP_CAP_BONUS 5
#define STARTING_POP_CAP 10

// Phase 6
#define UNIT_CARRY_CAPACITY 30
#define RESOURCE_GATHER_CYCLE_SECONDS 0.7f
#define RESOURCE_GATHER_PER_CYCLE_FOOD 12
#define RESOURCE_GATHER_PER_CYCLE_WOOD 10
#define RESOURCE_GATHER_PER_CYCLE_STONE 8
#define RESOURCE_GATHER_PER_CYCLE_GOLD 7

// Phase 7
#define UNIT_MAX_HEALTH 100
#define UNIT_ATTACK_DAMAGE 10
#define UNIT_ATTACK_RANGE_TILES 1
#define UNIT_ATTACK_COOLDOWN_SECONDS 0.7f

// Phase 8
#define AI_AGGRO_RANGE_TILES 8

// Phase A2.5
#define UNIT_COLLISION_RADIUS_PIXELS 10.0f
#define UNIT_SEPARATION_STRENGTH 0.35f
