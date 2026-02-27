/*
    Scene transitions and scene-local state reset helpers.
*/
#include "scene_manager.h"

static void SceneManager_ClearPendingInput(PendingInput *input)
{
    if (!input)
    {
        return;
    }

    *input = (PendingInput){0};
}

void SceneManager_Init(GameState *game)
{
    if (!game)
    {
        return;
    }

    game->active_scene = SCENE_MENU;
    game->menu_selected_resolution = 1;
    game->menu_map_picker_open = false;
}

bool SceneManager_BeginFrame(GameState *game)
{
    if (!game)
    {
        return false;
    }

    if (game->active_scene == SCENE_MATCH)
    {
        return true;
    }

    SceneManager_ClearPendingInput(&game->input);
    game->selection_box.active = false;
    return false;
}

void SceneManager_Toggle(GameState *game)
{
    if (!game)
    {
        return;
    }

    if (game->active_scene == SCENE_MENU)
    {
        return;
    }

    game->active_scene = (game->active_scene == SCENE_MATCH) ? SCENE_TECH : SCENE_MATCH;
    game->selection_box.active = false;
    SceneManager_ClearPendingInput(&game->input);
}

void SceneManager_OpenMenu(GameState *game)
{
    if (!game)
    {
        return;
    }

    game->active_scene = SCENE_MENU;
    game->menu_map_picker_open = false;
    game->selection_box.active = false;
    SceneManager_ClearPendingInput(&game->input);
}

void SceneManager_OpenEditor(GameState *game)
{
    if (!game)
    {
        return;
    }

    game->active_scene = SCENE_EDITOR;
    game->menu_map_picker_open = false;
    game->selection_box.active = false;
    SceneManager_ClearPendingInput(&game->input);
}

void SceneManager_OpenMatch(GameState *game)
{
    if (!game)
    {
        return;
    }

    game->active_scene = SCENE_MATCH;
    game->menu_map_picker_open = false;
    game->selection_box.active = false;
    SceneManager_ClearPendingInput(&game->input);
}
