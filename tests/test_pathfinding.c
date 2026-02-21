#include <assert.h>
#include <stdbool.h>

#include "test_common.h"
#include "../src/core/pathfinding.h"

static void test_pathfinding_straight_path(void)
{
    Map map;
    Path path = (Path){0};
    make_empty_map(&map);

    bool found = Pathfinding_FindPath(&map, 0, 0, 3, 0, &path);
    assert(found);
    assert(path.length == 4);
    assert(path.tiles[0][0] == 0 && path.tiles[0][1] == 0);
    assert(path.tiles[3][0] == 3 && path.tiles[3][1] == 0);
}

static void test_pathfinding_blocked_goal(void)
{
    Map map;
    Path path = (Path){0};
    make_empty_map(&map);

    map.tiles[0][3].walkable = 0;
    bool found = Pathfinding_FindPath(&map, 0, 0, 3, 0, &path);
    assert(!found);
}

static void test_pathfinding_same_tile(void)
{
    Map map;
    Path path = (Path){0};
    make_empty_map(&map);

    bool found = Pathfinding_FindPath(&map, 5, 5, 5, 5, &path);
    assert(found);
    assert(path.length == 1);
    assert(path.tiles[0][0] == 5 && path.tiles[0][1] == 5);
}

static void test_pathfinding_out_of_bounds_inputs(void)
{
    Map map;
    Path path = (Path){0};
    make_empty_map(&map);

    assert(!Pathfinding_FindPath(&map, -1, 0, 0, 0, &path));
    assert(!Pathfinding_FindPath(&map, 0, 0, MAP_WIDTH, 0, &path));
    assert(!Pathfinding_FindPath(&map, 0, MAP_HEIGHT, 0, 0, &path));
}

static void test_pathfinding_occupied_goal_is_rejected(void)
{
    Map map;
    Path path = (Path){0};
    make_empty_map(&map);

    Map_SetOccupied(&map, 2, 2, true);
    assert(!Pathfinding_FindPath(&map, 0, 0, 2, 2, &path));
}

static void test_pathfinding_prefers_lower_move_cost_route(void)
{
    Map map;
    Path path = (Path){0};
    make_empty_map(&map);

    // Direct center corridor is short but expensive.
    for (int x = 1; x <= 3; ++x)
    {
        Map_SetMoveCost(&map, x, 1, 20);
    }

    bool found = Pathfinding_FindPath(&map, 0, 1, 4, 1, &path);
    assert(found);
    assert(path.length > 0);

    // Weighted A* should avoid the high-cost center line.
    for (int i = 0; i < path.length; ++i)
    {
        int tx = path.tiles[i][0];
        int ty = path.tiles[i][1];
        bool expensive_center = (ty == 1 && tx >= 1 && tx <= 3);
        assert(!expensive_center);
    }
}

void Test_Pathfinding_Run(void)
{
    test_pathfinding_straight_path();
    test_pathfinding_blocked_goal();
    test_pathfinding_same_tile();
    test_pathfinding_out_of_bounds_inputs();
    test_pathfinding_occupied_goal_is_rejected();
    test_pathfinding_prefers_lower_move_cost_route();
}
