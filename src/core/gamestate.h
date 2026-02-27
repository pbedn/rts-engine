#ifndef GAMESTATE_H
#define GAMESTATE_H

#include <stdbool.h>
#include "map.h"
#include "unit.h"
#include "building.h"
#include "player.h"
#include "resource.h"
#include "pathfinding.h"
#include "text_box.h"
#include "map_io.h"
#include "slot_reservations.h"
#include "sim_rng.h"
#include "../game/world_camera.h"

/*
    GameState is the single in-memory snapshot of the whole match.

    Principle:
    - systems read and write this shared state
    - input writes intent fields in `PendingInput`
    - update systems consume those intents and clear them
*/
typedef struct {
	bool has_move_order;
	int move_tx;
	int move_ty;

	bool has_selection_request;
	int selection_start_x;
	int selection_start_y;
	int selection_end_x;
	int selection_end_y;

	bool has_build_request;
	int build_tx;
	int build_ty;
	BuildingType build_type;
	bool build_queue_append;

	bool has_cancel_build_request;
	int cancel_building_id;

	bool has_gather_order;
	int gather_resource_id;
	bool has_dropoff_order;
	int dropoff_building_id;

	bool has_attack_order;
	int attack_target_unit_id;

	bool has_rally_order;
	int rally_building_id;
	int rally_tx;
	int rally_ty;

	bool has_train_request;
	int train_building_id;
	bool has_age_up_request;
	int age_up_player_id;
	bool has_research_request;
	int research_player_id;
	TechnologyType research_type;

	bool has_build_assist_request;
	int assist_building_id;
} PendingInput;

typedef struct {
	bool active;
	int start_x;
	int start_y;
	int end_x;
	int end_y;
} SelectionBox;

typedef struct {
	int gather_per_cycle[RESOURCE_TYPE_COUNT];
	int unit_carry_capacity;
} EconomyTuning;

typedef enum {
	COMMAND_FEEDBACK_NONE = 0,
	COMMAND_FEEDBACK_MOVE,
	COMMAND_FEEDBACK_GATHER,
	COMMAND_FEEDBACK_ATTACK,
	COMMAND_FEEDBACK_BUILD,
	COMMAND_FEEDBACK_RALLY
} CommandFeedbackType;

typedef struct {
	bool active;
	CommandFeedbackType type;
	int tx;
	int ty;
	int target_unit_id;
	float ttl_seconds;
} CommandFeedback;

typedef enum {
	SCENE_MENU = 0,
	SCENE_EDITOR,
	SCENE_MATCH,
	SCENE_TECH,
	SCENE_OPTIONS,
	SCENE_GAME_OVER
} SceneType;

typedef enum
{
	EDITOR_TOOL_TERRAIN = 0,
	EDITOR_TOOL_FLAGS,
	EDITOR_TOOL_MOVE_COST,
	EDITOR_TOOL_PLAYER_START,
	EDITOR_TOOL_RESOURCE_SPAWN,
	EDITOR_TOOL_SCRIPT_OBJECT,
	EDITOR_TOOL_COUNT
} EditorTool;

typedef struct
{
	EditorTool tool;
	int terrain_type;
	unsigned char terrain_flags;
	int move_cost;
	int player_slot;
	ResourceType resource_type;
	int resource_amount;
	int script_object_type;
	int script_object_param;
	TextBoxState map_name_box;
	char io_status[128];
	bool io_status_error;
	bool dirty;
} EditorState;

typedef enum
{
	EDITOR_FILE_ACTION_NONE = 0,
	EDITOR_FILE_ACTION_SAVE,
	EDITOR_FILE_ACTION_LOAD
} EditorFileAction;

typedef struct {
	Map map;
	Unit units[MAX_UNITS];
	int unit_count;
	Building buildings[MAX_BUILDINGS];
	int building_count;
	ResourceNode resources[MAX_RESOURCES];
	int resource_count;
	PlayerState players[MAX_PLAYERS];
	int player_count;
	EconomyTuning economy;
	float time;
	uint32_t sim_tick;
	float sim_accumulator_seconds;
	uint32_t sim_rng_state;

	// debug pathfinding
	Path debug_last_path;
	bool debug_draw_pathfinding;
	bool build_mode_enabled;
	BuildingType selected_build_type;
	int selected_building_id;
	bool debug_show_tuning;
	ResourceType debug_tuning_resource_type;
	bool render_preview_isometric;
	float camera_zoom;
	CommandFeedback command_feedback;

	SelectionBox selection_box;
	PendingInput input;
	EditorState editor;
	EditorFileAction editor_file_action;
	SceneType active_scene;
	int menu_selected_resolution;
	char menu_selected_map_stem[MAPIO_MAP_STEM_CAP];
	char menu_map_stems[64][MAPIO_MAP_STEM_CAP];
	int menu_map_count;
	int menu_map_selected_index;
	int menu_map_scroll;
	int menu_focus_index;
	bool menu_map_picker_open;
	char menu_status[128];
	bool menu_status_error;
	int next_order_group_id;
	SlotReservationGrid slot_reservations;
	WorldCamera world_camera;
} GameState;

// Command-policy check owned by game state.
// Determines whether a move command target is currently valid.
bool GameState_CanIssueMove(const GameState *game, int target_tx, int target_ty);
bool GameState_CanPlaceBuilding(
	const GameState *game,
	int origin_tx,
	int origin_ty,
	int width,
	int height
);
int GameState_FindResourceAt(const GameState *game, int tx, int ty);
int GameState_FindUnitAt(const GameState *game, int tx, int ty);
int GameState_FindBuildingAt(const GameState *game, int tx, int ty, int owner_filter, bool include_under_construction_only);
bool GameState_CanSpawnUnitForPlayer(const GameState *game, int player_id, int population_cost);
bool GameState_CanAfford(const GameState *game, int player_id, const ResourceStockpile *cost);
void GameState_SpendResources(GameState *game, int player_id, const ResourceStockpile *cost);
void GameState_RefundResources(GameState *game, int player_id, const ResourceStockpile *cost, float ratio);
bool GameState_HasBuildingType(const GameState *game, int player_id, BuildingType type, bool require_completed);
void GameState_RecalculatePlayers(GameState *game);
void GameState_UpdateDefeatStatus(GameState *game);
void GameState_PushCommandFeedback(
	GameState *game,
	CommandFeedbackType type,
	int tx,
	int ty,
	int target_unit_id,
	float ttl_seconds
);
void GameState_UpdateCommandFeedback(GameState *game, float dt);

#endif
