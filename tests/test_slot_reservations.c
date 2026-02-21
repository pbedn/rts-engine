#include <assert.h>

#include "../src/core/slot_reservations.h"

static void test_slot_reservation_claim_and_expire(void)
{
    SlotReservationGrid grid = {0};
    SlotReservations_Clear(&grid);

    SlotReservations_Claim(&grid, 3, 4, 7, SLOT_RESERVATION_GATHER, 10, 5);
    assert(SlotReservations_IsClaimedByOther(&grid, 3, 4, 1, 10));
    assert(!SlotReservations_IsClaimedByOther(&grid, 3, 4, 7, 10));

    SlotReservations_BeginTick(&grid, 14);
    assert(SlotReservations_IsClaimedByOther(&grid, 3, 4, 1, 14));

    SlotReservations_BeginTick(&grid, 15);
    assert(!SlotReservations_IsClaimedByOther(&grid, 3, 4, 1, 15));
}

static void test_slot_reservation_release_unit(void)
{
    SlotReservationGrid grid = {0};
    SlotReservations_Clear(&grid);

    SlotReservations_Claim(&grid, 1, 1, 2, SLOT_RESERVATION_BUILD, 4, 10);
    SlotReservations_Claim(&grid, 2, 1, 2, SLOT_RESERVATION_BUILD, 4, 10);
    SlotReservations_Claim(&grid, 3, 1, 3, SLOT_RESERVATION_ATTACK, 4, 10);

    SlotReservations_ReleaseUnit(&grid, 2);
    assert(!SlotReservations_IsClaimedByOther(&grid, 1, 1, 0, 4));
    assert(!SlotReservations_IsClaimedByOther(&grid, 2, 1, 0, 4));
    assert(SlotReservations_IsClaimedByOther(&grid, 3, 1, 0, 4));
}

void Test_SlotReservations_Run(void)
{
    test_slot_reservation_claim_and_expire();
    test_slot_reservation_release_unit();
}
