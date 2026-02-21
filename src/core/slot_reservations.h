#ifndef SLOT_RESERVATIONS_H
#define SLOT_RESERVATIONS_H

#include <stdbool.h>
#include <stdint.h>
#include "../game/constants.h"

/*
    Slot reservations provide short-lived ownership of interaction tiles.

    Why:
    - reduce thrashing when many units target the same border ring
    - keep slot picking deterministic under crowding
*/

typedef enum
{
    SLOT_RESERVATION_NONE = 0,
    SLOT_RESERVATION_GATHER,
    SLOT_RESERVATION_BUILD,
    SLOT_RESERVATION_ATTACK
} SlotReservationPurpose;

typedef struct
{
    int unit_id;
    uint8_t purpose;
    uint32_t expires_at_tick;
} SlotReservationCell;

typedef struct
{
    SlotReservationCell cells[MAP_WIDTH * MAP_HEIGHT];
} SlotReservationGrid;

void SlotReservations_Clear(SlotReservationGrid *grid);
void SlotReservations_BeginTick(SlotReservationGrid *grid, uint32_t tick);
bool SlotReservations_IsClaimedByOther(
    const SlotReservationGrid *grid,
    int tx,
    int ty,
    int unit_id,
    uint32_t tick
);
void SlotReservations_Claim(
    SlotReservationGrid *grid,
    int tx,
    int ty,
    int unit_id,
    SlotReservationPurpose purpose,
    uint32_t current_tick,
    uint32_t ttl_ticks
);
void SlotReservations_ReleaseUnit(SlotReservationGrid *grid, int unit_id);

#endif
