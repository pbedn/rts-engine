/*
    Game orchestration entry points and fixed-step simulation driver.
*/
#include "game.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../input/input.h"
#include "../render/render.h"
#include "../core/command.h"
#include "../core/building.h"
#include "../core/player.h"
#include "../core/resource.h"
#include "../core/map_io.h"
#include "balance.h"
#include "scene_manager.h"
#include "combat_ai.h"
#include "order_system.h"
#include "build_system.h"
#include "economy_system.h"
#include "interaction_slots.h"
#include "technology_system.h"
#include "ui_scale.h"
#include "world_camera.h"
#include "../data/data_runtime.h"

#define DEFAULT_MAP_PATH "maps/default_v1.map"

static bool Game_LoadMapStrict(Map *map);
static bool Game_LoadMapFromStem(Map *map, const char *map_stem);
static bool Game_FindPlayerStart(const Map *map, int player_slot, int *out_tx, int *out_ty);
static void Game_SpawnInitialUnitsFromMap(GameState *game);
static void Game_SpawnInitialTownCenter(GameState *game);
static void Game_SpawnResourcesFromMap(GameState *game);
static void Game_SpawnUnitForOwner(GameState *game, int owner_id, int tx, int ty);
static void Game_ResetMatchState(GameState *game);

static void Game_ApplyUnitSeparation(GameState *game);
static void Game_RepathStuckUnits(GameState *game, float dt);
static bool Game_ReissueTaskApproach(GameState *game, Unit *unit);
static int Game_FindNearestOwnedBuildingIndex(const GameState *game, int owner_id, int tx, int ty);
static void Game_ResolveLocalCrowdConflicts(GameState *game);
static bool Game_GetUnitPlannedNextTile(const Unit *unit, int *out_tx, int *out_ty);
static bool Game_UnitWillLeaveCurrentTileThisTick(const GameState *game, const bool blocked[MAX_UNITS], int unit_index);
static void Game_UpdateSlotReservations(GameState *game);
static float Game_ClampFloat(float value, float min_value, float max_value);
static float Game_GetFixedDtSeconds(void);
static float Game_GetMaxFrameSeconds(void);
static int Game_GetMaxStepsPerFrame(void);
void Game_Update(GameState *game, float dt);

/*
    Game module orchestrates subsystems.

    It owns:
    - Map
    - Units
    - Global time

    It delegates:
    - Input handling
    - Rendering
*/

void Game_Init(GameState *game)
{
    if (!Game_LoadMapStrict(&game->map))
    {
        Map_Init(&game->map);
        Map_ClearAuthoredEntities(&game->map);
    }

    game->editor = (EditorState){
        .tool = EDITOR_TOOL_TERRAIN,
        .terrain_type = MAP_TERRAIN_GRASS,
        .terrain_flags = MAP_TILEFLAG_WALKABLE | MAP_TILEFLAG_BUILDABLE | MAP_TILEFLAG_RESOURCE_ALLOWED,
        .move_cost = 1,
        .player_slot = 0,
        .resource_type = RESOURCE_TYPE_WOOD,
        .resource_amount = 200,
        .script_object_type = MAP_SCRIPT_OBJECT_WAYPOINT,
        .script_object_param = 1,
        .io_status_error = false,
        .dirty = false
    };
    TextBox_Init(&game->editor.map_name_box, "default_v1");
    game->editor_file_action = EDITOR_FILE_ACTION_NONE;
    strncpy(game->editor.io_status, "Ready", sizeof(game->editor.io_status) - 1);
    game->editor.io_status[sizeof(game->editor.io_status) - 1] = '\0';
    strncpy(game->menu_selected_map_stem, "default_v1", sizeof(game->menu_selected_map_stem) - 1);
    game->menu_selected_map_stem[sizeof(game->menu_selected_map_stem) - 1] = '\0';
    game->menu_map_count = MapIO_ListMapStems("maps", game->menu_map_stems, 64);
    game->menu_map_selected_index = 0;
    for (int i = 0; i < game->menu_map_count; ++i)
    {
        if (strcmp(game->menu_map_stems[i], game->menu_selected_map_stem) == 0)
        {
            game->menu_map_selected_index = i;
            break;
        }
    }
    game->menu_map_scroll = 0;
    game->menu_focus_index = 0;
    game->menu_map_picker_open = false;
    game->next_order_group_id = 1;
    strncpy(game->menu_status, "Ready", sizeof(game->menu_status) - 1);
    game->menu_status[sizeof(game->menu_status) - 1] = '\0';
    game->menu_status_error = false;
    game->render_preview_isometric = false;
    WorldCamera_Init(&game->world_camera);
    WorldCamera_SetZoom(&game->world_camera, 1.0f);
    WorldCamera_SetVirtualOrigin(&game->world_camera, 0.0f, 0.0f);
    WorldCamera_SetViewport(
        &game->world_camera,
        (int)((float)UiScale_GetVirtualWidth() / game->world_camera.zoom),
        (int)((float)(UiScale_GetVirtualHeight() - HUD_TOP_PANEL_HEIGHT - HUD_BOTTOM_PANEL_HEIGHT) / game->world_camera.zoom)
    );
    SceneManager_Init(game);
    Game_ResetMatchState(game);
}

bool Game_StartMatchWithMapStem(GameState *game, const char *map_stem)
{
    if (!game || !map_stem)
    {
        return false;
    }

    if (!Game_LoadMapFromStem(&game->map, map_stem))
    {
        return false;
    }

    strncpy(game->menu_selected_map_stem, map_stem, sizeof(game->menu_selected_map_stem) - 1);
    game->menu_selected_map_stem[sizeof(game->menu_selected_map_stem) - 1] = '\0';
    Game_ResetMatchState(game);
    SceneManager_OpenMatch(game);
    return true;
}

static void Game_ResetMatchState(GameState *game)
{
    if (!game)
    {
        return;
    }

    Balance_InitEconomy(game);

    game->player_count = MAX_PLAYERS;
    for (int i = 0; i < game->player_count; ++i)
    {
        Player_Init(&game->players[i], i, STARTING_POP_CAP);
    }

    game->unit_count = 0;
    Game_SpawnInitialUnitsFromMap(game);

    game->building_count = 0;
    Game_SpawnInitialTownCenter(game);

    Game_SpawnResourcesFromMap(game);

    game->time = 0.0f;
    game->sim_tick = 0;
    game->next_order_group_id = 1;

    game->players[0].stockpile = (ResourceStockpile){ .food = 200, .wood = 200, .stone = 150, .gold = 100 };
    game->players[1].stockpile = (ResourceStockpile){0};
    game->sim_accumulator_seconds = 0.0f;
    SimRng_Seed(&game->sim_rng_state, game->map.header.seed);
    game->debug_draw_pathfinding = false;
    game->debug_last_path = (Path){0};
    game->build_mode_enabled = false;
    game->selected_build_type = BUILDING_TYPE_HOUSE;
    game->selected_building_id = -1;
    game->command_feedback = (CommandFeedback){0};
    game->selection_box = (SelectionBox){0};
    game->input = (PendingInput){0};
    SlotReservations_Clear(&game->slot_reservations);
    WorldCamera_SetWorldPosition(&game->world_camera, 0.0f, 0.0f);
    GameState_RecalculatePlayers(game);
    GameState_UpdateDefeatStatus(game);
}

void Game_ProcessInput(GameState *game)
{
    float zoom = Game_ClampFloat(game->world_camera.zoom, CAMERA_ZOOM_MIN, CAMERA_ZOOM_MAX);
    WorldCamera_SetZoom(&game->world_camera, zoom);
    assert(game->world_camera.zoom >= CAMERA_ZOOM_MIN && game->world_camera.zoom <= CAMERA_ZOOM_MAX);
    WorldCamera_SetVirtualOrigin(&game->world_camera, 0.0f, 0.0f);
    WorldCamera_SetViewport(
        &game->world_camera,
        (int)((float)UiScale_GetVirtualWidth() / zoom),
        (int)((float)(UiScale_GetVirtualHeight() - HUD_TOP_PANEL_HEIGHT - HUD_BOTTOM_PANEL_HEIGHT) / zoom)
    );
    // Input modifies simulation state via commands
    Input_Process(game);
}

/*
    Fixed-step frame driver.

    How it works:
    - accumulate render frame delta in `sim_accumulator_seconds`
    - run zero or more fixed simulation ticks (`SIM_FIXED_DT_SECONDS`)
    - cap catch-up work per frame to avoid spiral-of-death stalls
*/
void Game_UpdateFrame(GameState *game, float frame_dt)
{
    if (!game)
    {
        return;
    }

    if (frame_dt < 0.0f)
    {
        frame_dt = 0.0f;
    }
    float max_frame_seconds = Game_GetMaxFrameSeconds();
    float fixed_dt_seconds = Game_GetFixedDtSeconds();
    int max_steps = Game_GetMaxStepsPerFrame();

    if (frame_dt > max_frame_seconds)
    {
        frame_dt = max_frame_seconds;
    }

    game->sim_accumulator_seconds += frame_dt;

    int steps = 0;
    while (game->sim_accumulator_seconds >= fixed_dt_seconds &&
           steps < max_steps)
    {
        Game_Update(game, fixed_dt_seconds);
        game->sim_accumulator_seconds -= fixed_dt_seconds;
        steps++;
    }

    // Guard against runaway accumulation under extreme stalls.
    if (steps >= max_steps &&
        game->sim_accumulator_seconds > fixed_dt_seconds * 2.0f)
    {
        game->sim_accumulator_seconds = fixed_dt_seconds * 2.0f;
    }
}

/*
    Deterministic tick runner for tests/replay tooling.

    How:
    - executes exact fixed simulation steps
    - ignores render-frame accumulator and variable dt chunking
*/
void Game_RunTicks(GameState *game, int tick_count)
{
    if (!game || tick_count <= 0)
    {
        return;
    }

    for (int i = 0; i < tick_count; ++i)
    {
        Game_Update(game, Game_GetFixedDtSeconds());
    }
}

static float Game_GetFixedDtSeconds(void)
{
    const GameRulesData *rules = DataRuntime_GetGameRules();
    return rules ? rules->fixed_dt_seconds : SIM_FIXED_DT_SECONDS;
}

static float Game_GetMaxFrameSeconds(void)
{
    const GameRulesData *rules = DataRuntime_GetGameRules();
    return rules ? rules->max_frame_seconds : SIM_MAX_FRAME_SECONDS;
}

static int Game_GetMaxStepsPerFrame(void)
{
    const GameRulesData *rules = DataRuntime_GetGameRules();
    return rules ? rules->max_steps_per_frame : SIM_MAX_STEPS_PER_FRAME;
}

void Game_Update(GameState *game, float dt)
{
    if (!SceneManager_BeginFrame(game))
    {
        return;
    }

    // Advance global time
    game->time += dt;
    game->sim_tick += 1;
    GameState_UpdateCommandFeedback(game, dt);
    Game_UpdateSlotReservations(game);

    if (game->input.has_selection_request)
    {
        OrderSystem_ApplySelection(game);
        game->input.has_selection_request = false;
    }

    if (game->input.has_build_request)
    {
        BuildSystem_HandleBuildRequest(game);
        game->input.has_build_request = false;
    }

    if (game->input.has_cancel_build_request)
    {
        BuildSystem_HandleCancelBuildRequest(game);
        game->input.has_cancel_build_request = false;
    }

    if (game->input.has_build_assist_request)
    {
        BuildSystem_HandleBuildAssistRequest(game);
        game->input.has_build_assist_request = false;
    }

    if (game->input.has_rally_order)
    {
        BuildSystem_HandleRallyOrder(game);
        game->input.has_rally_order = false;
    }

    if (game->input.has_train_request)
    {
        BuildSystem_HandleTrainRequest(game);
        game->input.has_train_request = false;
    }

    if (game->input.has_age_up_request)
    {
        TechnologySystem_HandleAgeUpRequest(game);
        game->input.has_age_up_request = false;
    }
    if (game->input.has_research_request)
    {
        TechnologySystem_HandleResearchRequest(game);
        game->input.has_research_request = false;
    }

    if (game->input.has_gather_order)
    {
        OrderSystem_HandleGatherOrder(game);
        game->input.has_gather_order = false;
    }

    if (game->input.has_dropoff_order)
    {
        OrderSystem_HandleDropoffOrder(game);
        game->input.has_dropoff_order = false;
    }

    if (game->input.has_attack_order)
    {
        OrderSystem_HandleAttackOrder(game);
        game->input.has_attack_order = false;
    }

    if (game->input.has_move_order)
    {
        OrderSystem_HandleMoveOrder(game);
        game->input.has_move_order = false;
    }

    // Resolve short-horizon crowd conflicts before units start their next step.
    Game_ResolveLocalCrowdConflicts(game);

    // Update simulation objects
    for (int i = 0; i < game->unit_count; ++i)
    {
        Unit_Update(&game->units[i], &game->map, dt);
    }

    Game_ApplyUnitSeparation(game);
    Game_RepathStuckUnits(game, dt);
    BuildSystem_UpdateConstruction(game, dt);
    BuildSystem_UpdateTrainingQueues(game, dt);
    TechnologySystem_Update(game, dt);
    EconomySystem_UpdateResourceJobs(game, dt);
    CombatAI_UpdateAI(game);
    CombatAI_UpdateCombat(game);
    GameState_RecalculatePlayers(game);
    GameState_UpdateDefeatStatus(game);
}

void Game_Render(GameState *game)
{
    // Rendering is delegated to render module
    Render_Draw(game);

    if (game->active_scene == SCENE_MATCH)
    {
        Render_DrawPathDebug(game);
    }
}

void Game_ToggleScene(GameState *game)
{
    SceneManager_Toggle(game);
}

void Game_OpenMenu(GameState *game)
{
    SceneManager_OpenMenu(game);
}

void Game_OpenEditor(GameState *game)
{
    SceneManager_OpenEditor(game);
}

void Game_StartMatch(GameState *game)
{
    SceneManager_OpenMatch(game);
}

static bool Game_LoadMapStrict(Map *map)
{
    return MapIO_LoadV1(map, DEFAULT_MAP_PATH);
}

static bool Game_LoadMapFromStem(Map *map, const char *map_stem)
{
    if (!map || !map_stem)
    {
        return false;
    }

    char map_path[128];
    snprintf(map_path, sizeof(map_path), "maps/%s.map", map_stem);
    return MapIO_LoadV1(map, map_path);
}

static bool Game_FindPlayerStart(const Map *map, int player_slot, int *out_tx, int *out_ty)
{
    if (!map || !out_tx || !out_ty)
    {
        return false;
    }

    for (int i = 0; i < map->player_start_count; ++i)
    {
        const MapPlayerStart *start = &map->player_starts[i];
        if (start->player_slot == player_slot)
        {
            *out_tx = start->tx;
            *out_ty = start->ty;
            return true;
        }
    }

    return false;
}

static void Game_SpawnUnitForOwner(GameState *game, int owner_id, int tx, int ty)
{
    if (game->unit_count >= MAX_UNITS)
    {
        return;
    }
    if (!Map_IsInside(&game->map, tx, ty) || !Map_IsWalkable(&game->map, tx, ty))
    {
        return;
    }
    if (!GameState_CanSpawnUnitForPlayer(game, owner_id, 1))
    {
        return;
    }

    Unit *unit = &game->units[game->unit_count];
    Unit_Init(unit, &game->map, tx, ty);
    unit->id = game->unit_count;
    unit->owner_id = owner_id;
    unit->ai_state = (owner_id == 0) ? UNIT_AI_NONE : UNIT_AI_IDLE;
    unit->carry_capacity = game->economy.unit_carry_capacity + game->players[owner_id].carry_capacity_bonus_tech;
    game->players[owner_id].population_used += unit->population_cost;
    game->unit_count++;
}

static void Game_SpawnInitialUnitsFromMap(GameState *game)
{
    static const int p0_offsets[][2] = {
        {4, 4},
        {6, 4},
        {4, 6},
        {6, 6}
    };
    static const int p1_offsets[][2] = {
        {0, 0},
        {0, 2},
        {2, 1}
    };

    int start0_tx = 0;
    int start0_ty = 0;
    int start1_tx = 0;
    int start1_ty = 0;
    if (!Game_FindPlayerStart(&game->map, 0, &start0_tx, &start0_ty))
    {
        return;
    }
    if (!Game_FindPlayerStart(&game->map, 1, &start1_tx, &start1_ty))
    {
        return;
    }

    for (int i = 0; i < (int)(sizeof(p0_offsets) / sizeof(p0_offsets[0])); ++i)
    {
        Game_SpawnUnitForOwner(game, 0, start0_tx + p0_offsets[i][0], start0_ty + p0_offsets[i][1]);
    }
    for (int i = 0; i < (int)(sizeof(p1_offsets) / sizeof(p1_offsets[0])); ++i)
    {
        Game_SpawnUnitForOwner(game, 1, start1_tx + p1_offsets[i][0], start1_ty + p1_offsets[i][1]);
    }
}

static void Game_SpawnInitialTownCenter(GameState *game)
{
    int start_tx = 0;
    int start_ty = 0;
    if (!Game_FindPlayerStart(&game->map, 0, &start_tx, &start_ty))
    {
        return;
    }

    Building_Init(
        &game->buildings[game->building_count],
        game->building_count,
        0,
        start_tx,
        start_ty,
        BUILDING_FOOTPRINT_W,
        BUILDING_FOOTPRINT_H,
        BUILDING_POP_CAP_BONUS,
        BUILDING_TYPE_TOWN_CENTER,
        false,
        0.0f,
        -1
    );
    for (int y = start_ty; y < start_ty + BUILDING_FOOTPRINT_H; ++y)
    {
        for (int x = start_tx; x < start_tx + BUILDING_FOOTPRINT_W; ++x)
        {
            Map_SetOccupied(&game->map, x, y, true);
        }
    }
    game->building_count++;
}

static void Game_SpawnResourcesFromMap(GameState *game)
{
    game->resource_count = 0;

    int spawn_count = game->map.resource_spawn_count;
    if (spawn_count > MAX_RESOURCES)
    {
        spawn_count = MAX_RESOURCES;
    }

    for (int i = 0; i < spawn_count; ++i)
    {
        const MapResourceSpawn *spawn = &game->map.resource_spawns[i];
        ResourceType type = RESOURCE_TYPE_NONE;
        if (spawn->type > RESOURCE_TYPE_NONE && spawn->type < RESOURCE_TYPE_COUNT)
        {
            type = (ResourceType)spawn->type;
        }

        Resource_Init(
            &game->resources[game->resource_count],
            game->resource_count,
            spawn->tx,
            spawn->ty,
            spawn->amount,
            type
        );
        if (game->resources[game->resource_count].active)
        {
            Map_SetOccupied(&game->map, spawn->tx, spawn->ty, true);
        }
        game->resource_count++;
    }
}

static void Game_ApplyUnitSeparation(GameState *game)
{
    const float min_center_distance = UNIT_COLLISION_RADIUS_PIXELS * 2.0f;
    const float min_center_distance_sq = min_center_distance * min_center_distance;
    const float max_wx = MAP_WIDTH * TILE_SIZE - TILE_SIZE;
    const float max_wy = MAP_HEIGHT * TILE_SIZE - TILE_SIZE;

    for (int i = 0; i < game->unit_count; ++i)
    {
        Unit *a = &game->units[i];
        if (!a->active)
            continue;

        float a_cx = a->wx + TILE_SIZE * 0.5f;
        float a_cy = a->wy + TILE_SIZE * 0.5f;

        for (int j = i + 1; j < game->unit_count; ++j)
        {
            Unit *b = &game->units[j];
            if (!b->active)
                continue;

            float b_cx = b->wx + TILE_SIZE * 0.5f;
            float b_cy = b->wy + TILE_SIZE * 0.5f;

            float dx = b_cx - a_cx;
            float dy = b_cy - a_cy;
            float dist_sq = dx * dx + dy * dy;

            if (dist_sq >= min_center_distance_sq)
            {
                continue;
            }

            // Deterministic fallback axis for near-overlapping centers.
            if (dist_sq < 0.0001f)
            {
                float dir = (a->id < b->id) ? -1.0f : 1.0f;
                dx = dir;
                dy = 0.0f;
                dist_sq = 1.0f;
            }

            float dist = sqrtf(dist_sq);
            float nx = dx / dist;
            float ny = dy / dist;
            float overlap = min_center_distance - dist;
            float push = overlap * 0.5f * UNIT_SEPARATION_STRENGTH;

            a->wx -= nx * push;
            a->wy -= ny * push;
            b->wx += nx * push;
            b->wy += ny * push;

            a->wx = Game_ClampFloat(a->wx, 0.0f, max_wx);
            a->wy = Game_ClampFloat(a->wy, 0.0f, max_wy);
            b->wx = Game_ClampFloat(b->wx, 0.0f, max_wx);
            b->wy = Game_ClampFloat(b->wy, 0.0f, max_wy);

            a_cx = a->wx + TILE_SIZE * 0.5f;
            a_cy = a->wy + TILE_SIZE * 0.5f;
        }
    }
}

static void Game_RepathStuckUnits(GameState *game, float dt)
{
    static const int fallback_offsets[4][2] = {
        {1, 0},
        {0, 1},
        {-1, 0},
        {0, -1}
    };

    for (int i = 0; i < game->unit_count; ++i)
    {
        Unit *unit = &game->units[i];
        if (!unit->active)
        {
            continue;
        }

        if (unit->stuck_repath_cooldown_seconds > 0.0f)
        {
            unit->stuck_repath_cooldown_seconds -= dt;
            if (unit->stuck_repath_cooldown_seconds < 0.0f)
            {
                unit->stuck_repath_cooldown_seconds = 0.0f;
            }
        }

        bool repathable_task = unit->task == UNIT_TASK_TO_RESOURCE ||
                               unit->task == UNIT_TASK_TO_DROPOFF ||
                               unit->task == UNIT_TASK_TO_ATTACK ||
                               unit->task == UNIT_TASK_TO_BUILD;
        bool has_route = unit->moving || (unit->movement.current_index < unit->movement.count);
        if (!repathable_task)
        {
            unit->last_progress_tx = unit->tx;
            unit->last_progress_ty = unit->ty;
            unit->stuck_seconds = 0.0f;
            unit->stuck_repath_attempts = 0;
            continue;
        }
        if (!has_route)
        {
            unit->last_progress_tx = unit->tx;
            unit->last_progress_ty = unit->ty;
            unit->stuck_seconds = 0.0f;
            if (unit->stuck_repath_cooldown_seconds <= 0.0f && unit->stuck_repath_attempts > 0)
            {
                unit->stuck_repath_attempts--;
            }
            continue;
        }

        if (unit->tx == unit->last_progress_tx && unit->ty == unit->last_progress_ty)
        {
            unit->stuck_seconds += dt;
        }
        else
        {
            unit->last_progress_tx = unit->tx;
            unit->last_progress_ty = unit->ty;
            unit->stuck_seconds = 0.0f;
            if (unit->stuck_repath_attempts > 0)
            {
                unit->stuck_repath_attempts--;
            }
            continue;
        }

        // Phase 4.9 hardening ladder:
        // 1) short stall: skip a stale waypoint (cheap incremental recovery)
        // 2) medium stall: recompute approach from current task target
        // 3) deep stall: clear route and force one deterministic fallback step
        if (unit->stuck_seconds >= 0.55f && unit->stuck_repath_cooldown_seconds <= 0.0f)
        {
            int prev_attempts = unit->stuck_repath_attempts;
            bool recovered = false;
            unit->moving = false;

            if (prev_attempts <= 1)
            {
                if (unit->movement.current_index + 1 < unit->movement.count)
                {
                    unit->movement.current_index++;
                    recovered = true;
                }
                else
                {
                    recovered = Game_ReissueTaskApproach(game, unit);
                }
            }
            else if (prev_attempts <= 3)
            {
                recovered = Game_ReissueTaskApproach(game, unit);
            }
            else
            {
                unit->movement.count = 0;
                unit->movement.current_index = 0;

                int offset_index = (unit->id + prev_attempts) % 4;
                int nx = unit->tx + fallback_offsets[offset_index][0];
                int ny = unit->ty + fallback_offsets[offset_index][1];
                if (Map_IsInside(&game->map, nx, ny) && Map_IsWalkableNow(&game->map, nx, ny))
                {
                    unit->target_tx = nx;
                    unit->target_ty = ny;
                    unit->moving = true;
                    recovered = true;
                }
                else
                {
                    // Keep unit stable on its current tile if no fallback step exists.
                    unit->target_tx = unit->tx;
                    unit->target_ty = unit->ty;
                }
            }

            unit->stuck_seconds = 0.0f;
            if (recovered)
            {
                unit->stuck_repath_attempts++;
            }
            else if (unit->stuck_repath_attempts < 6)
            {
                unit->stuck_repath_attempts += 2;
            }
            if (unit->stuck_repath_attempts > 6)
            {
                unit->stuck_repath_attempts = 6;
            }
            unit->stuck_repath_cooldown_seconds = 0.14f + 0.05f * unit->stuck_repath_attempts;
        }
    }
}

static bool Game_ReissueTaskApproach(GameState *game, Unit *unit)
{
    if (!game || !unit)
    {
        return false;
    }

    if (unit->task == UNIT_TASK_TO_RESOURCE || unit->task == UNIT_TASK_GATHERING)
    {
        int resource_id = unit->target_resource_id;
        if (resource_id < 0 || resource_id >= game->resource_count)
        {
            return false;
        }

        ResourceNode *resource = &game->resources[resource_id];
        if (!resource->active)
        {
            return false;
        }

        return InteractionSlots_IssueMoveAdjacentToRect(game, unit, resource->tx, resource->ty, 1, 1);
    }

    if (unit->task == UNIT_TASK_TO_DROPOFF)
    {
        int building_index = unit->target_building_id;
        if (building_index < 0 ||
            building_index >= game->building_count ||
            !game->buildings[building_index].active)
        {
            building_index = Game_FindNearestOwnedBuildingIndex(game, unit->owner_id, unit->tx, unit->ty);
            if (building_index >= 0)
            {
                unit->target_building_id = building_index;
            }
        }

        if (building_index < 0 || building_index >= game->building_count)
        {
            return false;
        }

        Building *building = &game->buildings[building_index];
        return InteractionSlots_IssueMoveAdjacentToRect(
            game,
            unit,
            building->tx,
            building->ty,
            building->width,
            building->height
        );
    }

    if (unit->task == UNIT_TASK_TO_ATTACK)
    {
        int target_id = unit->target_unit_id;
        if (target_id < 0 || target_id >= game->unit_count)
        {
            return false;
        }

        Unit *target = &game->units[target_id];
        if (!target->active || target->owner_id == unit->owner_id)
        {
            return false;
        }

        return InteractionSlots_IssueMoveAdjacentToRect(game, unit, target->tx, target->ty, 1, 1);
    }

    if (unit->task == UNIT_TASK_TO_BUILD || unit->task == UNIT_TASK_BUILDING)
    {
        int building_id = unit->target_building_id;
        if (building_id < 0 || building_id >= game->building_count)
        {
            return false;
        }

        Building *building = &game->buildings[building_id];
        if (!building->active)
        {
            return false;
        }

        return InteractionSlots_IssueMoveAdjacentToRect(
            game,
            unit,
            building->tx,
            building->ty,
            building->width,
            building->height
        );
    }

    return false;
}

static int Game_FindNearestOwnedBuildingIndex(const GameState *game, int owner_id, int tx, int ty)
{
    if (!game)
    {
        return -1;
    }

    int best_index = -1;
    int best_distance = 1000000000;
    for (int i = 0; i < game->building_count; ++i)
    {
        const Building *building = &game->buildings[i];
        if (!building->active || building->owner_id != owner_id)
        {
            continue;
        }

        int center_x = building->tx + building->width / 2;
        int center_y = building->ty + building->height / 2;
        int distance = abs(tx - center_x) + abs(ty - center_y);
        if (distance < best_distance)
        {
            best_distance = distance;
            best_index = i;
        }
    }
    return best_index;
}

static void Game_UpdateSlotReservations(GameState *game)
{
    if (!game)
    {
        return;
    }

    SlotReservations_BeginTick(&game->slot_reservations, game->sim_tick);

    for (int i = 0; i < game->unit_count; ++i)
    {
        Unit *unit = &game->units[i];

        if (!unit->active)
        {
            SlotReservations_ReleaseUnit(&game->slot_reservations, unit->id);
            unit->reserved_slot_tx = -1;
            unit->reserved_slot_ty = -1;
            unit->reserved_slot_purpose = SLOT_RESERVATION_NONE;
            continue;
        }

        bool needs_slot = unit->task == UNIT_TASK_TO_RESOURCE ||
                          unit->task == UNIT_TASK_GATHERING ||
                          unit->task == UNIT_TASK_TO_DROPOFF ||
                          unit->task == UNIT_TASK_TO_ATTACK ||
                          unit->task == UNIT_TASK_TO_BUILD ||
                          unit->task == UNIT_TASK_BUILDING;

        if (!needs_slot || unit->reserved_slot_tx < 0 || unit->reserved_slot_ty < 0)
        {
            SlotReservations_ReleaseUnit(&game->slot_reservations, unit->id);
            unit->reserved_slot_tx = -1;
            unit->reserved_slot_ty = -1;
            unit->reserved_slot_purpose = SLOT_RESERVATION_NONE;
            continue;
        }

        SlotReservations_Claim(
            &game->slot_reservations,
            unit->reserved_slot_tx,
            unit->reserved_slot_ty,
            unit->id,
            unit->reserved_slot_purpose,
            game->sim_tick,
            18
        );
    }
}

static void Game_ResolveLocalCrowdConflicts(GameState *game)
{
    if (!game)
    {
        return;
    }

    bool blocked[MAX_UNITS] = {0};
    int claimant_for_tile[MAP_HEIGHT][MAP_WIDTH];
    for (int y = 0; y < MAP_HEIGHT; ++y)
    {
        for (int x = 0; x < MAP_WIDTH; ++x)
        {
            claimant_for_tile[y][x] = -1;
        }
    }

    // Pass 1: deterministic winner for "multiple units want the same tile".
    for (int i = 0; i < game->unit_count; ++i)
    {
        Unit *unit = &game->units[i];
        int next_tx = -1;
        int next_ty = -1;
        if (!unit->active || unit->moving || !Game_GetUnitPlannedNextTile(unit, &next_tx, &next_ty))
        {
            continue;
        }

        if (!Map_IsInside(&game->map, next_tx, next_ty))
        {
            continue;
        }

        int claimant = claimant_for_tile[next_ty][next_tx];
        if (claimant < 0)
        {
            claimant_for_tile[next_ty][next_tx] = i;
            continue;
        }

        Unit *other = &game->units[claimant];
        bool this_wins = false;
        if (unit->stuck_repath_attempts > other->stuck_repath_attempts)
        {
            this_wins = true;
        }
        else if (unit->stuck_repath_attempts == other->stuck_repath_attempts && unit->id < other->id)
        {
            this_wins = true;
        }

        if (this_wins)
        {
            blocked[claimant] = true;
            claimant_for_tile[next_ty][next_tx] = i;
        }
        else
        {
            blocked[i] = true;
        }
    }

    // Pass 2: avoid stepping into a tile occupied by a unit that will not leave this tick.
    for (int i = 0; i < game->unit_count; ++i)
    {
        Unit *unit = &game->units[i];
        int next_tx = -1;
        int next_ty = -1;
        if (blocked[i] || !unit->active || unit->moving || !Game_GetUnitPlannedNextTile(unit, &next_tx, &next_ty))
        {
            continue;
        }

        int occupant_index = -1;
        for (int o = 0; o < game->unit_count; ++o)
        {
            if (o == i)
            {
                continue;
            }

            Unit *occupant = &game->units[o];
            if (!occupant->active)
            {
                continue;
            }
            if (occupant->tx == next_tx && occupant->ty == next_ty)
            {
                occupant_index = o;
                break;
            }
        }

        if (occupant_index < 0)
        {
            continue;
        }

        if (!Game_UnitWillLeaveCurrentTileThisTick(game, blocked, occupant_index))
        {
            blocked[i] = true;
        }
    }

    for (int i = 0; i < game->unit_count; ++i)
    {
        Unit *unit = &game->units[i];
        if (!unit->active)
        {
            continue;
        }

        if (blocked[i])
        {
            unit->crowd_defer_ticks = 1;
        }
    }
}

static bool Game_GetUnitPlannedNextTile(const Unit *unit, int *out_tx, int *out_ty)
{
    if (!unit || !out_tx || !out_ty)
    {
        return false;
    }

    if (unit->movement.current_index >= unit->movement.count)
    {
        return false;
    }

    *out_tx = unit->movement.tiles[unit->movement.current_index][0];
    *out_ty = unit->movement.tiles[unit->movement.current_index][1];
    return true;
}

static bool Game_UnitWillLeaveCurrentTileThisTick(const GameState *game, const bool blocked[MAX_UNITS], int unit_index)
{
    if (!game || unit_index < 0 || unit_index >= game->unit_count)
    {
        return false;
    }

    const Unit *unit = &game->units[unit_index];
    if (!unit->active)
    {
        return false;
    }

    if (unit->moving)
    {
        return true;
    }

    if (blocked[unit_index])
    {
        return false;
    }

    int next_tx = -1;
    int next_ty = -1;
    if (!Game_GetUnitPlannedNextTile(unit, &next_tx, &next_ty))
    {
        return false;
    }

    return next_tx != unit->tx || next_ty != unit->ty;
}

static float Game_ClampFloat(float value, float min_value, float max_value)
{
    if (value < min_value)
        return min_value;
    if (value > max_value)
        return max_value;
    return value;
}
