#include <assert.h>
#include <stddef.h>

#include "test_common.h"
#include "../src/core/command.h"
#include "../src/core/unit.h"

static void test_unit_init_defaults(void)
{
    Map map;
    Unit unit = (Unit){0};
    make_empty_map(&map);

    Unit_Init(&unit, &map, 2, 3);
    assert(unit.active);
    assert(unit.owner_id == 0);
    assert(unit.type == UNIT_TYPE_VILLAGER);
    assert(unit.tx == 2 && unit.ty == 3);
    assert(unit.health == UNIT_MAX_HEALTH);
    assert(unit.max_health == UNIT_MAX_HEALTH);
    assert(unit.attack_damage == UNIT_ATTACK_DAMAGE);
    assert(unit.carry_capacity == UNIT_CARRY_CAPACITY);
    assert(unit.carry_amount == 0);
    assert(unit.carry_resource_type == RESOURCE_TYPE_NONE);
    assert(unit.ai_state == UNIT_AI_NONE);
    assert(unit.build_queue_count == 0);
    assert(unit.last_progress_tx == 2 && unit.last_progress_ty == 3);
    assert(unit.stuck_seconds == 0.0f);
    assert(unit.stuck_repath_attempts == 0);
    assert(unit.stuck_repath_cooldown_seconds == 0.0f);
    assert(!Map_IsOccupied(&map, 2, 3));
}

static void test_unit_templates_and_apply(void)
{
    const UnitTemplate *villager = Unit_GetTemplate(UNIT_TYPE_VILLAGER);
    assert(villager != NULL);
    assert(villager->population_cost == 1);
    assert(villager->train_time_seconds > 0.0f);
    assert(villager->train_cost.food > 0);
    assert(Unit_TypeName(UNIT_TYPE_VILLAGER)[0] == 'V');

    Unit unit = (Unit){0};
    unit.health = 1;
    unit.max_health = 1;
    unit.attack_damage = 1;
    Unit_ApplyTemplate(&unit, UNIT_TYPE_VILLAGER);
    assert(unit.type == UNIT_TYPE_VILLAGER);
    assert(unit.max_health == villager->max_health);
    assert(unit.health == villager->max_health);
    assert(unit.attack_damage == villager->attack_damage);
}

static void test_command_move_unit_queue_population(void)
{
    Map map;
    Unit unit = (Unit){0};
    Path debug_path = (Path){0};
    make_empty_map(&map);
    Unit_Init(&unit, &map, 0, 0);

    Command_MoveUnit(&unit, &map, 3, 0, &debug_path, false);
    assert(unit.movement.count == 3);
    assert(unit.movement.current_index == 0);
    assert(unit.movement.tiles[0][0] == 1 && unit.movement.tiles[0][1] == 0);
    assert(unit.movement.tiles[2][0] == 3 && unit.movement.tiles[2][1] == 0);
    assert(debug_path.length == 4);
}

static void test_command_move_unit_failed_path_clears_queue(void)
{
    Map map;
    Unit unit = (Unit){0};
    Path debug_path = (Path){0};
    make_empty_map(&map);
    Unit_Init(&unit, &map, 0, 0);

    Command_MoveUnit(&unit, &map, 3, 0, &debug_path, false);
    assert(unit.movement.count > 0);

    map.tiles[0][3].walkable = 0;
    Command_MoveUnit(&unit, &map, 3, 0, &debug_path, false);
    assert(unit.movement.count == 0);
    assert(unit.movement.current_index == 0);
}

static void test_command_move_unit_handles_null_debug_buffer(void)
{
    Map map;
    Unit unit = (Unit){0};
    make_empty_map(&map);
    Unit_Init(&unit, &map, 0, 0);

    Command_MoveUnit(&unit, &map, 2, 0, NULL, false);
    assert(unit.movement.count == 2);

    map.tiles[0][2].walkable = 0;
    Command_MoveUnit(&unit, &map, 2, 0, NULL, false);
    assert(unit.movement.count == 0);
}

static void test_unit_movement_does_not_touch_map_occupancy(void)
{
    Map map;
    Unit unit = (Unit){0};
    Path debug_path = (Path){0};
    make_empty_map(&map);

    Unit_Init(&unit, &map, 1, 1);
    assert(!Map_IsOccupied(&map, 1, 1));

    Command_MoveUnit(&unit, &map, 4, 1, &debug_path, false);
    for (int i = 0; i < 300; ++i)
    {
        Unit_Update(&unit, &map, 1.0f / 60.0f);
    }

    assert(!Map_IsOccupied(&map, unit.tx, unit.ty));
}

void Test_UnitAndCommand_Run(void)
{
    test_unit_init_defaults();
    test_unit_templates_and_apply();
    test_command_move_unit_queue_population();
    test_command_move_unit_failed_path_clears_queue();
    test_command_move_unit_handles_null_debug_buffer();
    test_unit_movement_does_not_touch_map_occupancy();
}
