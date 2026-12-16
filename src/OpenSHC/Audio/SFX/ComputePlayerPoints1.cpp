#include "../SFX.func.hpp"

#include "OpenSHC/Game/GameStateStructures.func.hpp"
#include "OpenSHC/Game/Resources/ResourceType.hpp"

#include "OpenSHC/Globals/DAT_GameState.hpp"

namespace OpenSHC {
namespace Audio {
    namespace SFX {

        using namespace OpenSHC::Game::Resources;

        // FUNCTION: STRONGHOLDCRUSADER 0x0044A830
        int ComputePlayerPoints1(int playerID)
        {
            int const goldPoints = DAT_GameState.playerDataArray[playerID].currentResources[RT_GOLD] / 10;
            int const troopPoints = DAT_GameState.playerDataArray[playerID].totalTroopValue;
            int const foodPoints
                = (MACRO_CALL_MEMBER(Game::GameStateStructures_Func::getSalePriceOfGood, (&DAT_GameState))(RT_BREAD)
                          * DAT_GameState.playerDataArray[playerID].currentResources[RT_BREAD]
                      + MACRO_CALL_MEMBER(Game::GameStateStructures_Func::getSalePriceOfGood, (&DAT_GameState))(
                            RT_CHEESE)
                          * DAT_GameState.playerDataArray[playerID].currentResources[RT_CHEESE]
                      + MACRO_CALL_MEMBER(Game::GameStateStructures_Func::getSalePriceOfGood, (&DAT_GameState))(
                            RT_MEAT)
                          * DAT_GameState.playerDataArray[playerID].currentResources[RT_MEAT]
                      + MACRO_CALL_MEMBER(Game::GameStateStructures_Func::getSalePriceOfGood, (&DAT_GameState))(
                            RT_APPLE)
                          * DAT_GameState.playerDataArray[playerID].currentResources[RT_APPLE])
                / 10;
            int const weaponPoints
                = (MACRO_CALL_MEMBER(Game::GameStateStructures_Func::getSalePriceOfGood, (&DAT_GameState))(RT_BOW)
                          * DAT_GameState.playerDataArray[playerID].currentResources[RT_BOW]
                      + MACRO_CALL_MEMBER(Game::GameStateStructures_Func::getSalePriceOfGood, (&DAT_GameState))(
                            RT_CROSSBOW)
                          * DAT_GameState.playerDataArray[playerID].currentResources[RT_CROSSBOW]
                      + MACRO_CALL_MEMBER(Game::GameStateStructures_Func::getSalePriceOfGood, (&DAT_GameState))(
                            RT_SPEAR)
                          * DAT_GameState.playerDataArray[playerID].currentResources[RT_SPEAR]
                      + MACRO_CALL_MEMBER(Game::GameStateStructures_Func::getSalePriceOfGood, (&DAT_GameState))(
                            RT_PIKE)
                          * DAT_GameState.playerDataArray[playerID].currentResources[RT_PIKE]
                      + MACRO_CALL_MEMBER(Game::GameStateStructures_Func::getSalePriceOfGood, (&DAT_GameState))(
                            RT_MACE)
                          * DAT_GameState.playerDataArray[playerID].currentResources[RT_MACE]
                      + MACRO_CALL_MEMBER(Game::GameStateStructures_Func::getSalePriceOfGood, (&DAT_GameState))(
                            RT_SWORD)
                          * DAT_GameState.playerDataArray[playerID].currentResources[RT_SWORD]
                      + MACRO_CALL_MEMBER(Game::GameStateStructures_Func::getSalePriceOfGood, (&DAT_GameState))(
                            RT_LEATHERARMOR)
                          * DAT_GameState.playerDataArray[playerID].currentResources[RT_LEATHERARMOR]
                      + MACRO_CALL_MEMBER(Game::GameStateStructures_Func::getSalePriceOfGood, (&DAT_GameState))(
                            RT_IRONARMOR)
                          * DAT_GameState.playerDataArray[playerID].currentResources[RT_IRONARMOR])
                / 10;
            int const materialPoints
                = (MACRO_CALL_MEMBER(Game::GameStateStructures_Func::getSalePriceOfGood, (&DAT_GameState))(RT_WOOD)
                          * DAT_GameState.playerDataArray[playerID].currentResources[RT_WOOD]
                      + MACRO_CALL_MEMBER(Game::GameStateStructures_Func::getSalePriceOfGood, (&DAT_GameState))(
                            RT_HOPS)
                          * DAT_GameState.playerDataArray[playerID].currentResources[RT_HOPS]
                      + MACRO_CALL_MEMBER(Game::GameStateStructures_Func::getSalePriceOfGood, (&DAT_GameState))(
                            RT_STONE)
                          * DAT_GameState.playerDataArray[playerID].currentResources[RT_STONE]
                      + MACRO_CALL_MEMBER(Game::GameStateStructures_Func::getSalePriceOfGood, (&DAT_GameState))(
                            RT_IRON)
                          * DAT_GameState.playerDataArray[playerID].currentResources[RT_IRON]
                      + MACRO_CALL_MEMBER(Game::GameStateStructures_Func::getSalePriceOfGood, (&DAT_GameState))(
                            RT_PARTIALPITCH)
                          * DAT_GameState.playerDataArray[playerID].currentResources[RT_PARTIALPITCH]
                      + MACRO_CALL_MEMBER(Game::GameStateStructures_Func::getSalePriceOfGood, (&DAT_GameState))(
                            RT_ALE)
                          * DAT_GameState.playerDataArray[playerID].currentResources[RT_ALE]
                      + MACRO_CALL_MEMBER(Game::GameStateStructures_Func::getSalePriceOfGood, (&DAT_GameState))(
                            RT_FLOUR)
                          * DAT_GameState.playerDataArray[playerID].currentResources[RT_FLOUR])
                / 10;
            return DAT_GameState.playerDataArray[playerID].currentPopulation * 10 + materialPoints
                + weaponPoints + foodPoints + troopPoints + goldPoints;
        }

    }
}
}
