#include <stdio.h>
#include <assert.h>

#include "test_suites.h"
#include "../src/data/data_runtime.h"

int main(void)
{
    char data_error[256] = {0};
    assert(DataRuntime_LoadFromDirectory("data", data_error, (int)sizeof(data_error)));

    printf("Running core test suite...\n");

    Test_Pathfinding_Run();
    Test_WorldCamera_Run();
    Test_MapAndCoords_Run();
    Test_MapLayers_Run();
    Test_MapIO_Run();
    Test_DataCsvLoader_Run();
    Test_DataTomlLoader_Run();
    Test_DataValidation_Run();
    Test_DataRuntime_Run();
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
