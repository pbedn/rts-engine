/*
    Pathfinding module (A* on a 4-neighbour grid).

    Key goals:
    - deterministic behavior
    - no dynamic allocation
    - simple, debuggable state
*/

#include "pathfinding.h"

#include <stdbool.h>
#include <stdlib.h>
#include "map.h"

typedef struct
{
    int tx;
    int ty;
    int g_cost;
    int h_cost;
    int f_cost;
    int parent_index;
    bool opened;
    bool closed;
} PathNode;

static int Path_Index(int tx, int ty)
{
    return ty * MAP_WIDTH + tx;
}

static int Path_Heuristic(int ax, int ay, int bx, int by)
{
    return abs(ax - bx) + abs(ay - by);
}

static void Path_ResetDebug(Path *out_path)
{
    out_path->length = 0;
    for (int i = 0; i < MAP_NODE_COUNT; ++i)
    {
        out_path->debug_open[i] = false;
        out_path->debug_closed[i] = false;
        out_path->debug_in_path[i] = false;
    }
}

static int Path_FindLowestOpenNode(PathNode *nodes)
{
    int best_index = -1;
    for (int i = 0; i < MAP_NODE_COUNT; ++i)
    {
        if (!nodes[i].opened || nodes[i].closed)
        {
            continue;
        }

        if (best_index == -1 || nodes[i].f_cost < nodes[best_index].f_cost)
        {
            best_index = i;
        }
    }
    return best_index;
}

static void Path_InitNodes(PathNode *nodes)
{
    for (int ty = 0; ty < MAP_HEIGHT; ++ty)
    {
        for (int tx = 0; tx < MAP_WIDTH; ++tx)
        {
            int index = Path_Index(tx, ty);
            nodes[index].tx = tx;
            nodes[index].ty = ty;
            nodes[index].g_cost = 0;
            nodes[index].h_cost = 0;
            nodes[index].f_cost = 0;
            nodes[index].parent_index = -1;
            nodes[index].opened = false;
            nodes[index].closed = false;
        }
    }
}

bool Pathfinding_FindPath(
    const Map *map,
    int start_tx,
    int start_ty,
    int goal_tx,
    int goal_ty,
    Path *out_path
)
{
    Path_ResetDebug(out_path);

    if (!Map_IsInside(map, start_tx, start_ty))
    {
        return false;
    }
    if (!Map_IsInside(map, goal_tx, goal_ty))
    {
        return false;
    }
    // Hard blockers are terrain/buildings/resources. Units are handled as soft blockers
    // by slot scoring and repath logic in higher-level systems.
    if (!Map_IsWalkableNow(map, goal_tx, goal_ty))
    {
        return false;
    }

    if (start_tx == goal_tx && start_ty == goal_ty)
    {
        out_path->tiles[0][0] = start_tx;
        out_path->tiles[0][1] = start_ty;
        out_path->length = 1;
        return true;
    }

    PathNode nodes[MAP_NODE_COUNT];
    Path_InitNodes(nodes);

    int start_index = Path_Index(start_tx, start_ty);
    nodes[start_index].g_cost = 0;
    nodes[start_index].h_cost = Path_Heuristic(start_tx, start_ty, goal_tx, goal_ty);
    nodes[start_index].f_cost = nodes[start_index].g_cost + nodes[start_index].h_cost;
    nodes[start_index].opened = true;
    out_path->debug_open[start_index] = true;

    const int offsets[4][2] = {
        {0, -1},
        {1, 0},
        {0, 1},
        {-1, 0}
    };

    while (true)
    {
        int current_index = Path_FindLowestOpenNode(nodes);
        if (current_index == -1)
        {
            return false;
        }

        PathNode *current = &nodes[current_index];
        if (current->tx == goal_tx && current->ty == goal_ty)
        {
            break;
        }

        current->opened = false;
        current->closed = true;
        out_path->debug_closed[current_index] = true;

        for (int i = 0; i < 4; ++i)
        {
            int nx = current->tx + offsets[i][0];
            int ny = current->ty + offsets[i][1];
            if (!Map_IsInside(map, nx, ny))
            {
                continue;
            }
            if (!Map_IsWalkableNow(map, nx, ny))
            {
                continue;
            }

            int neighbor_index = Path_Index(nx, ny);
            PathNode *neighbor = &nodes[neighbor_index];
            if (neighbor->closed)
            {
                continue;
            }

            int step_cost = Map_GetMoveCostStatic(map, nx, ny);
            int tentative_g = current->g_cost + step_cost;
            if (!neighbor->opened || tentative_g < neighbor->g_cost)
            {
                neighbor->g_cost = tentative_g;
                neighbor->h_cost = Path_Heuristic(nx, ny, goal_tx, goal_ty);
                neighbor->f_cost = neighbor->g_cost + neighbor->h_cost;
                neighbor->parent_index = current_index;
                neighbor->opened = true;
                out_path->debug_open[neighbor_index] = true;
            }
        }
    }

    int goal_index = Path_Index(goal_tx, goal_ty);
    int reversed_indices[MAX_PATH_LENGTH];
    int reversed_length = 0;
    int current_index = goal_index;

    while (current_index != -1)
    {
        if (reversed_length >= MAX_PATH_LENGTH)
        {
            return false;
        }
        reversed_indices[reversed_length++] = current_index;
        current_index = nodes[current_index].parent_index;
    }

    for (int i = 0; i < reversed_length; ++i)
    {
        int index = reversed_indices[reversed_length - 1 - i];
        out_path->tiles[i][0] = nodes[index].tx;
        out_path->tiles[i][1] = nodes[index].ty;
        out_path->debug_in_path[index] = true;
    }
    out_path->length = reversed_length;
    return true;
}
