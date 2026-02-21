#include <stdio.h>

#include "test_suites.h"

int main(void)
{
    printf("Running core test suite...\n");

    Test_Pathfinding_Run();
    Test_MapAndCoords_Run();
    Test_MapLayers_Run();
    Test_MapIO_Run();
    Test_DataCsvLoader_Run();
    Test_DataTomlLoader_Run();
    Test_SimRng_Run();
    Test_SimSignature_Run();
    Test_SimDeterminism_Run();
    Test_FixedStep_Run();
    Test_SlotReservations_Run();
    Test_CrowdFlow_Run();
    Test_GroupOrders_Run();
    Test_RepathPolicy_Run();
    Test_Phase49Signoff_Run();
    Test_TechnologySystem_Run();
    Test_Phase5Signoff_Run();
    Test_UnitAndCommand_Run();
    Test_GameState_Run();
    Test_GameIntegration_Run();

    printf("All core tests passed.\n");
    return 0;
}
