/*
    Per-tile short-lived reservation grid utilities.
*/
#include "slot_reservations.h"

static int SlotReservations_Index(int tx, int ty)
{
    return ty * MAP_WIDTH + tx;
}

void SlotReservations_Clear(SlotReservationGrid *grid)
{
    if (!grid)
    {
        return;
    }

    for (int i = 0; i < MAP_WIDTH * MAP_HEIGHT; ++i)
    {
        grid->cells[i].unit_id = -1;
        grid->cells[i].purpose = SLOT_RESERVATION_NONE;
        grid->cells[i].expires_at_tick = 0;
    }
}

void SlotReservations_BeginTick(SlotReservationGrid *grid, uint32_t tick)
{
    if (!grid)
    {
        return;
    }

    for (int i = 0; i < MAP_WIDTH * MAP_HEIGHT; ++i)
    {
        SlotReservationCell *cell = &grid->cells[i];
        if (cell->unit_id < 0)
        {
            continue;
        }
        if (cell->expires_at_tick > tick)
        {
            continue;
        }

        cell->unit_id = -1;
        cell->purpose = SLOT_RESERVATION_NONE;
        cell->expires_at_tick = 0;
    }
}

bool SlotReservations_IsClaimedByOther(
    const SlotReservationGrid *grid,
    int tx,
    int ty,
    int unit_id,
    uint32_t tick
)
{
    if (!grid || tx < 0 || tx >= MAP_WIDTH || ty < 0 || ty >= MAP_HEIGHT)
    {
        return false;
    }

    const SlotReservationCell *cell = &grid->cells[SlotReservations_Index(tx, ty)];
    if (cell->unit_id < 0)
    {
        return false;
    }
    if (cell->expires_at_tick <= tick)
    {
        return false;
    }

    return cell->unit_id != unit_id;
}

void SlotReservations_Claim(
    SlotReservationGrid *grid,
    int tx,
    int ty,
    int unit_id,
    SlotReservationPurpose purpose,
    uint32_t current_tick,
    uint32_t ttl_ticks
)
{
    if (!grid || tx < 0 || tx >= MAP_WIDTH || ty < 0 || ty >= MAP_HEIGHT || unit_id < 0)
    {
        return;
    }

    SlotReservationCell *cell = &grid->cells[SlotReservations_Index(tx, ty)];
    cell->unit_id = unit_id;
    cell->purpose = (uint8_t)purpose;
    cell->expires_at_tick = current_tick + ttl_ticks;
}

void SlotReservations_ReleaseUnit(SlotReservationGrid *grid, int unit_id)
{
    if (!grid || unit_id < 0)
    {
        return;
    }

    for (int i = 0; i < MAP_WIDTH * MAP_HEIGHT; ++i)
    {
        SlotReservationCell *cell = &grid->cells[i];
        if (cell->unit_id != unit_id)
        {
            continue;
        }
        cell->unit_id = -1;
        cell->purpose = SLOT_RESERVATION_NONE;
        cell->expires_at_tick = 0;
    }
}
