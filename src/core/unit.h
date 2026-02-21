#ifndef UNIT_H
#define UNIT_H

#include "map.h"
#include "resource.h"
#include "../game/constants.h"


typedef struct
{
	// Array of tile coordinates [tx, ty]
	int tiles[MAX_PATH_LENGTH][2];

	// Number of valid tiles stored in the queue
	int count;

	// Index of the next tile unit should move toward
	int current_index;
} MovementQueue;

typedef enum
{
	UNIT_TASK_IDLE = 0,
	UNIT_TASK_TO_RESOURCE,
	UNIT_TASK_GATHERING,
	UNIT_TASK_TO_DROPOFF,
	UNIT_TASK_TO_ATTACK,
	UNIT_TASK_TO_BUILD,
	UNIT_TASK_BUILDING
} UnitTask;

typedef enum
{
	UNIT_AI_NONE = 0,
	UNIT_AI_IDLE,
	UNIT_AI_CHASE,
	UNIT_AI_ATTACK,
	UNIT_AI_DEAD
} UnitAIState;

typedef struct {
	int id;
	bool active;
	int owner_id;
	int population_cost;

	// Logical position (simulation)
	int tx;
	int ty;

	// Render position (interpolated)
	float wx;
	float wy;

	// Target tile of the current interpolation step
	int target_tx;
	int target_ty;

	// Movement properties
	float speed;
	// Indicates wheter the unit is currently interpolating toward a tile
	bool moving;
	bool selected;

	// MovementQueue containing future tile steps
	MovementQueue movement;

	// Resource job state
	UnitTask task;
	int target_resource_id;
	float gather_timer;
	int carry_amount;
	int carry_capacity;
	ResourceType carry_resource_type;

	// Combat state
	int health;
	int max_health;
	int attack_damage;
	int attack_range_tiles;
	float attack_cooldown_seconds;
	float attack_cooldown_remaining;
	int target_unit_id;
	int target_building_id;
	UnitAIState ai_state;

} Unit;

void Unit_Init(Unit *unit, Map *map, int tx, int ty);
void Unit_Update(Unit *unit, Map *map, float dt);

#endif
