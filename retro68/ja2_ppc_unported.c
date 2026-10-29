/* JA2 PPC: stand-ins for the original modules that are not ported yet.
 *
 * The ported screens (main menu, credits, game options, options, message
 * boxes, fades) and InitializeJA2 call into the tactical, strategic and
 * laptop layers. Until each of those original files runs on the Mac, this
 * file provides its functions and globals with the original initial values
 * and harmless results, grouped by the original file. Every function logs
 * "JA2 PPC: <name> (<file>) is not ported yet" on its first call, so the
 * boundary shows up in JA2PPC-Debug.log. Remove a group when its file is
 * ported; the linker then reports any duplicate. tools/update_unported.py
 * does both directions after files are added to the build (generated
 * stand-ins return 0/NULL; fix the ones whose callers need another value).
 *
 * Screens without a port show a notice and return to the main menu on any
 * key or click (UnportedScreen below). */

#ifdef PRECOMPILEDHEADERS
	#include "JA2 All.h"
#endif
#include "Game Init.h"
#include "Game Clock.h"
#include "HelpScreen.h"
#include "SaveLoadGame.h"
#include "SaveLoadScreen.h"
#include "strategic.h"
#include "strategicmap.h"
#include "Strategic Movement.h"
#include "Queen Command.h"
#include "Map Screen Interface.h"
#include "Animation Data.h"
#include "Campaign.h"
#include "Dialogue Control.h"
#include "Handle UI.h"
#include "Overhead.h"
#include "Soldier Control.h"
#include "Tactical Save.h"
#include "Vehicles.h"
#include "Ambient Control.h"
#include "Isometric Utils.h"
#include "lighting.h"
#include "overhead map.h"
#include "renderworld.h"
#include "Shade Table Util.h"
#include "SmokeEffects.h"
#include "Tactical Placement GUI.h"
#include "Tile Cache.h"
#include "worlddef.h"
#include "worldman.h"
#include "WorldDat.h"
#include "Event Manager.h"
#include "message.h"
#include "finances.h"
#include "laptop.h"
#include "Intro.h"
#include "Cheats.h"
#include "RegInst.h"
#include "soundman.h"
#include "faces.h"
#include "Map Screen Interface Map Inventory.h"
#include "ShopKeeper Interface.h"
#include "Loading Screen.h"

void DebugLog( const char *format, ... );

static void NotPorted( BOOLEAN *pfLogged, const char *pName, const char *pFile )
{
	if ( !*pfLogged )
	{
		*pfLogged = TRUE;
		DebugLog( "JA2 PPC: %s (%s) is not ported yet", pName, pFile );
	}
}

#define NOT_PORTED( name, file ) \
	do { static BOOLEAN fLogged_ = FALSE; NotPorted( &fLogged_, name, file ); } while( 0 )

// ---------------------------------------------------------------------------
// Screens without a port: a notice, then back to the main menu.

static UINT32 UnportedScreen( const char *pName, UINT32 uiScreen )
{
	static UINT32 uiShownScreen = 0xffffffff;
	InputAtom	InputEvent;
	CHAR16		zText[ 128 ];

	if ( uiShownScreen != uiScreen )
	{
		uiShownScreen = uiScreen;
		DebugLog( "JA2 PPC: screen %s is not ported yet", pName );
		ColorFillVideoSurfaceArea( FRAME_BUFFER, 0, 0, 640, 480, 0 );
		SetFont( FONT14ARIAL );
		SetFontForeground( FONT_MCOLOR_WHITE );
		SetFontBackground( FONT_MCOLOR_BLACK );
		swprintf( zText, L"JA2 PPC: %S ist noch nicht portiert.", pName );
		mprintf( 40, 200, zText );
		mprintf( 40, 230, L"Taste oder Klick: zur\xfc""ck zum Hauptmen\xfc." );
		InvalidateScreen( );
	}

	while ( DequeueEvent( &InputEvent ) )
	{
		if ( InputEvent.usEvent == KEY_UP || InputEvent.usEvent == LEFT_BUTTON_UP || InputEvent.usEvent == RIGHT_BUTTON_UP )
		{
			uiShownScreen = 0xffffffff;
			return( MAINMENU_SCREEN );
		}
	}
	return( uiScreen );
}

#define UNPORTED_SCREEN( prefix, id, file ) \
	UINT32 prefix##Init( void ) { return( TRUE ); } \
	UINT32 prefix##Handle( void ) { return( UnportedScreen( file, id ) ); } \
	UINT32 prefix##Shutdown( void ) { return( TRUE ); }

UNPORTED_SCREEN( MainGameScreen, GAME_SCREEN, "gamescreen.c" )
UNPORTED_SCREEN( AniEditScreen, ANIEDIT_SCREEN, "aniviewscreen.c" )
UNPORTED_SCREEN( MapScreen, MAP_SCREEN, "Strategic/mapscreen.c" )
UNPORTED_SCREEN( MapUtilScreen, MAPUTILITY_SCREEN, "Utils/MapUtility.c" )
UNPORTED_SCREEN( AutoResolveScreen, AUTORESOLVE_SCREEN, "Strategic/Auto Resolve.c" )
UNPORTED_SCREEN( SaveLoadScreen, SAVE_LOAD_SCREEN, "SaveLoadScreen.c" )
UNPORTED_SCREEN( ShopKeeperScreen, SHOPKEEPER_SCREEN, "Tactical/ShopKeeper Interface.c" )
UNPORTED_SCREEN( QuestDebugScreen, QUEST_DEBUG_SCREEN, "Strategic/QuestDebugSystem.c" )

// ---------------------------------------------------------------------------
// Loading Screen.c

void DisplayLoadScreenWithID( UINT8 ubLoadScreenID ) { NOT_PORTED( "DisplayLoadScreenWithID", "Loading Screen.c" ); }
UINT8 GetLoadScreenID( INT16 sSectorX, INT16 sSectorY, INT8 bSectorZ ) { NOT_PORTED( "GetLoadScreenID", "Loading Screen.c" ); return( 0 ); }
UINT8 gubLastLoadingScreenID = LOADINGSCREEN_NOTHING;

// ---------------------------------------------------------------------------
// SaveLoadGame.c

BOOLEAN DoesUserHaveEnoughHardDriveSpace( ) { return( TRUE ); }
UINT32	guiJA2EncryptionSet = 0;
UINT32	guiSaveGameVersion=0;
BOOLEAN LoadFilesFromSavedGame( STR pSrcFileName, HWFILE hFile ) { NOT_PORTED( "LoadFilesFromSavedGame", "SaveLoadGame.c" ); return( 0 ); }
BOOLEAN SaveFilesToSavedGame( STR pSrcFileName, HWFILE hFile ) { NOT_PORTED( "SaveFilesToSavedGame", "SaveLoadGame.c" ); return( 0 ); }
BOOLEAN CopySavedSoldierInfoToNewSoldier( SOLDIERTYPE *pDestSourceInfo, SOLDIERTYPE *pSourceInfo ) { NOT_PORTED( "CopySavedSoldierInfoToNewSoldier", "SaveLoadGame.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// SaveLoadScreen.c

BOOLEAN DoSaveLoadMessageBoxWithRect( UINT8 ubStyle, INT16 *zString, UINT32 uiExitScreen, UINT16 usFlags, MSGBOX_CALLBACK ReturnCallback, SGPRect *pCenteringRect )
{
	NOT_PORTED( "DoSaveLoadMessageBoxWithRect", "SaveLoadScreen.c" );
	return( FALSE );
}

BOOLEAN InitSaveGameArray( ) { return( TRUE ); }

// No save games yet: the main menu greys out "Load game", as Windows does
// without saves.
BOOLEAN IsThereAnySavedGameFiles( ) { return( FALSE ); }

BOOLEAN gfLoadGameUponEntry = FALSE;

// ---------------------------------------------------------------------------
// Standard Gaming Platform/RegInst.c

// The game reads nothing from the registry.
BOOLEAN InitializeRegistryKeys( STR strAppName, STR strRegistryKey ) { return( TRUE ); }

// ---------------------------------------------------------------------------
// Strategic/Auto Resolve.c

void EliminateAllEnemies( UINT8 ubSectorX, UINT8 ubSectorY ) { NOT_PORTED( "EliminateAllEnemies", "Strategic/Auto Resolve.c" ); }
BOOLEAN IsAutoResolveActive() { NOT_PORTED( "IsAutoResolveActive", "Strategic/Auto Resolve.c" ); return( 0 ); }
BOOLEAN GetCurrentBattleSectorXYZ( INT16 *psSectorX, INT16 *psSectorY, INT16 *psSectorZ ) { NOT_PORTED( "GetCurrentBattleSectorXYZ", "Strategic/Auto Resolve.c" ); return( 0 ); }
UINT8 GetAutoResolveSectorID() { NOT_PORTED( "GetAutoResolveSectorID", "Strategic/Auto Resolve.c" ); return( 0 ); }
UINT32 VirtualSoldierDressWound( SOLDIERTYPE *pSoldier, SOLDIERTYPE *pVictim, OBJECTTYPE *pKit, INT16 sKitPts, INT16 sStatus ) { NOT_PORTED( "VirtualSoldierDressWound", "Strategic/Auto Resolve.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// Strategic/Creature Spreading.c

void CreatureAttackTown( UINT8 ubSectorID, BOOLEAN fOverrideTest ) { NOT_PORTED( "CreatureAttackTown", "Strategic/Creature Spreading.c" ); }
void CreatureNightPlanning() { NOT_PORTED( "CreatureNightPlanning", "Strategic/Creature Spreading.c" ); }
void DecayCreatures() { NOT_PORTED( "DecayCreatures", "Strategic/Creature Spreading.c" ); }
void DeleteCreatureDirectives() { NOT_PORTED( "DeleteCreatureDirectives", "Strategic/Creature Spreading.c" ); }
void ForceCreaturesToAvoidMineTemporarily( UINT8 ubMineIndex ) { NOT_PORTED( "ForceCreaturesToAvoidMineTemporarily", "Strategic/Creature Spreading.c" ); }
BOOLEAN MineClearOfMonsters( UINT8 ubMineIndex ) { NOT_PORTED( "MineClearOfMonsters", "Strategic/Creature Spreading.c" ); return( 0 ); }
void SpreadCreatures() { NOT_PORTED( "SpreadCreatures", "Strategic/Creature Spreading.c" ); }
BOOLEAN GetWarpOutOfMineCodes( INT16 *psSectorX, INT16 *psSectorY, INT8 *pbSectorZ, INT16 *psInsertionGridNo ) { NOT_PORTED( "GetWarpOutOfMineCodes", "Strategic/Creature Spreading.c" ); return( 0 ); }
UINT8 gubNumCreaturesAttackingTown = 0;
UINT8 gubSectorIDOfCreatureAttack = 0;
void InitCreatureQuest() { NOT_PORTED( "InitCreatureQuest", "Strategic/Creature Spreading.c" ); }
BOOLEAN PrepareCreaturesForBattle() { NOT_PORTED( "PrepareCreaturesForBattle", "Strategic/Creature Spreading.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// Strategic/Map Screen Helicopter.c

void HandleHeliHoverLong( void ) { NOT_PORTED( "HandleHeliHoverLong", "Strategic/Map Screen Helicopter.c" ); }
void HandleHeliHoverTooLong( void ) { NOT_PORTED( "HandleHeliHoverTooLong", "Strategic/Map Screen Helicopter.c" ); }
void HandleSkyRiderMonologueEvent( UINT32 uiEventCode, UINT32 uiSpecialCode ) { NOT_PORTED( "HandleSkyRiderMonologueEvent", "Strategic/Map Screen Helicopter.c" ); }
void InitializeHelicopter( void ) { NOT_PORTED( "InitializeHelicopter", "Strategic/Map Screen Helicopter.c" ); }
void PayOffSkyriderDebtIfAny( ) { NOT_PORTED( "PayOffSkyriderDebtIfAny", "Strategic/Map Screen Helicopter.c" ); }
UINT32 guiHelicopterSkyriderTalkState = 0;
UINT32 guiTimeOfLastSkyriderMonologue = 0;
void SetUpHelicopterForPlayer( INT16 sX, INT16 sY ) { NOT_PORTED( "SetUpHelicopterForPlayer", "Strategic/Map Screen Helicopter.c" ); }
void HandleHelicopterOnGroundGraphic( void ) { NOT_PORTED( "HandleHelicopterOnGroundGraphic", "Strategic/Map Screen Helicopter.c" ); }
void HandleHelicopterOnGroundSkyriderProfile( void ) { NOT_PORTED( "HandleHelicopterOnGroundSkyriderProfile", "Strategic/Map Screen Helicopter.c" ); }
BOOLEAN SoldierAboardAirborneHeli( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "SoldierAboardAirborneHeli", "Strategic/Map Screen Helicopter.c" ); return( 0 ); }
void UpdateRefuelSiteAvailability( void ) { NOT_PORTED( "UpdateRefuelSiteAvailability", "Strategic/Map Screen Helicopter.c" ); }
INT32 iHelicopterVehicleId = -1;

// ---------------------------------------------------------------------------
// Strategic/Map Screen Interface Border.c

void InitMapScreenFlags( void ) { NOT_PORTED( "InitMapScreenFlags", "Strategic/Map Screen Interface Border.c" ); }
INT32 giMapBorderButtons[ 6 ] = { -1, -1, -1, -1, -1, -1 };

// ---------------------------------------------------------------------------
// Strategic/Map Screen Interface Bottom.c

UINT32 guiCompressionStringBaseTime = 0;
BOOLEAN AllowedToTimeCompress( void ) { NOT_PORTED( "AllowedToTimeCompress", "Strategic/Map Screen Interface Bottom.c" ); return( 0 ); }
void MoveToEndOfMapScreenMessageList( void ) { NOT_PORTED( "MoveToEndOfMapScreenMessageList", "Strategic/Map Screen Interface Bottom.c" ); }
void RequestTriggerExitFromMapscreen( INT8 bExitToWhere ) { NOT_PORTED( "RequestTriggerExitFromMapscreen", "Strategic/Map Screen Interface Bottom.c" ); }
BOOLEAN fMapScreenBottomDirty = TRUE;
BOOLEAN gfDontStartTransitionFromLaptop = FALSE;
BOOLEAN gfStartMapScreenToLaptopTransition = FALSE;

// ---------------------------------------------------------------------------
// Strategic/Map Screen Interface Map Inventory.c

INT32 giFlashHighlightedItemBaseTime = 0;
INT32 giCompatibleItemBaseTime = 0;
BOOLEAN fShowMapInventoryPool = FALSE;
BOOLEAN IsMapScreenWorldItemVisibleInMapInventory( WORLDITEM *pWorldItem ) { NOT_PORTED( "IsMapScreenWorldItemVisibleInMapInventory", "Strategic/Map Screen Interface Map Inventory.c" ); return( 0 ); }
BOOLEAN fMapInventoryItemCompatable[ MAP_INVENTORY_POOL_SLOT_COUNT ];
WORLDITEM *pInventoryPoolList = NULL;

// ---------------------------------------------------------------------------
// Strategic/Map Screen Interface Map.c

INT32 giAnimateRouteBaseTime = 0;
INT32 giPotHeliPathBaseTime = 0;
INT32 giClickHeliIconBaseTime = 0;
void ClearAnySectorsFlashingNumberOfEnemies() { NOT_PORTED( "ClearAnySectorsFlashingNumberOfEnemies", "Strategic/Map Screen Interface Map.c" ); }
void InitMapSecrets( void ) { NOT_PORTED( "InitMapSecrets", "Strategic/Map Screen Interface Map.c" ); }
void RestoreClipRegionToFullScreenForRectangle( UINT32 uiDestPitchBYTES ) { NOT_PORTED( "RestoreClipRegionToFullScreenForRectangle", "Strategic/Map Screen Interface Map.c" ); }
INT8 bSelectedContractChar = -1;
INT32 iCurrentMapSectorZ = 0;
UINT16		sSelMapX = 9;
UINT16		sSelMapY = 1;
BOOLEAN fFoundTixa = FALSE;
INT32 GetNumberOfMilitiaInSector( INT16 sSectorX, INT16 sSectorY, INT8 bSectorZ ) { NOT_PORTED( "GetNumberOfMilitiaInSector", "Strategic/Map Screen Interface Map.c" ); return( 0 ); }
void PlotPathForCharacter( SOLDIERTYPE *pCharacter, INT16 sX, INT16 sY, BOOLEAN fTacticalTraversal ) { NOT_PORTED( "PlotPathForCharacter", "Strategic/Map Screen Interface Map.c" ); }
INT8 bSelectedAssignChar=-1;
INT8 bSelectedDestChar = -1;

// ---------------------------------------------------------------------------
// Strategic/Map Screen Interface TownMine Info.c

BOOLEAN fShowTownInfo = FALSE;

// ---------------------------------------------------------------------------
// Strategic/Map Screen Interface.c

INT32 giExitToTactBaseTime = 0;
UINT32 guiSectorLocatorBaseTime = 0;

INT32 DoMapMessageBox( UINT8 ubStyle, INT16 *zString, UINT32 uiExitScreen, UINT16 usFlags, MSGBOX_CALLBACK ReturnCallback )
{
	NOT_PORTED( "DoMapMessageBox", "Strategic/Map Screen Interface.c" );
	return( -1 );
}


INT32 DoMapMessageBoxWithRect( UINT8 ubStyle, INT16 *zString, UINT32 uiExitScreen, UINT16 usFlags, MSGBOX_CALLBACK ReturnCallback, SGPRect *pCenteringRect )
{
	NOT_PORTED( "DoMapMessageBoxWithRect", "Strategic/Map Screen Interface.c" );
	return( -1 );
}

void HandleMAPUILoseCursorFromOtherScreen( void ) { }
void AddDisplayBoxToWaitingQueue( void ) { NOT_PORTED( "AddDisplayBoxToWaitingQueue", "Strategic/Map Screen Interface.c" ); }
void AddReasonToWaitingListQueue( INT32 iReason ) { NOT_PORTED( "AddReasonToWaitingListQueue", "Strategic/Map Screen Interface.c" ); }
void AddSoldierToUpdateBox( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "AddSoldierToUpdateBox", "Strategic/Map Screen Interface.c" ); }
void AddSoldierToWaitingListQueue( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "AddSoldierToWaitingListQueue", "Strategic/Map Screen Interface.c" ); }
void HandleEquipmentLeftInDrassen( UINT32 uiSlotIndex ) { NOT_PORTED( "HandleEquipmentLeftInDrassen", "Strategic/Map Screen Interface.c" ); }
void HandleEquipmentLeftInOmerta( UINT32 uiSlotIndex ) { NOT_PORTED( "HandleEquipmentLeftInOmerta", "Strategic/Map Screen Interface.c" ); }
void HandleGroupAboutToArrive( void ) { NOT_PORTED( "HandleGroupAboutToArrive", "Strategic/Map Screen Interface.c" ); }
void HandleMinerEvent( UINT8 bMinerNumber, INT16 sSectorX, INT16 sSectorY, INT16 sQuoteNumber, BOOLEAN fForceMapscreen ) { NOT_PORTED( "HandleMinerEvent", "Strategic/Map Screen Interface.c" ); }
BOOLEAN HandleTimeCompressWithTeamJackedInAndGearedToGo( void ) { NOT_PORTED( "HandleTimeCompressWithTeamJackedInAndGearedToGo", "Strategic/Map Screen Interface.c" ); return( 0 ); }
void InitLeaveList( void ) { NOT_PORTED( "InitLeaveList", "Strategic/Map Screen Interface.c" ); }
void SetSoldierUpdateBoxReason( INT32 iReason ) { NOT_PORTED( "SetSoldierUpdateBoxReason", "Strategic/Map Screen Interface.c" ); }
void SetUpAnimationOfMineSectors( INT32 iEvent ) { NOT_PORTED( "SetUpAnimationOfMineSectors", "Strategic/Map Screen Interface.c" ); }
void SetUpdateBoxFlag( BOOLEAN fFlag ) { NOT_PORTED( "SetUpdateBoxFlag", "Strategic/Map Screen Interface.c" ); }
void ShowUpdateBox( void ) { NOT_PORTED( "ShowUpdateBox", "Strategic/Map Screen Interface.c" ); }
void ShutDownLeaveList( void ) { NOT_PORTED( "ShutDownLeaveList", "Strategic/Map Screen Interface.c" ); }
void TurnOffSectorLocator() { NOT_PORTED( "TurnOffSectorLocator", "Strategic/Map Screen Interface.c" ); }
void TurnOnSectorLocator( UINT8 ubProfileID ) { NOT_PORTED( "TurnOnSectorLocator", "Strategic/Map Screen Interface.c" ); }
BOOLEAN   fDisableDueToBattleRoster = FALSE;
BOOLEAN fLockOutMapScreenInterface = FALSE;
BOOLEAN fShowContractMenu = FALSE;
BOOLEAN gfAtLeastOneMercWasHired = FALSE;
INT16 gsSectorLocatorX;
INT16 gsSectorLocatorY;
MapScreenCharacterSt gCharactersList[ MAX_CHARACTER_COUNT+1];
BOOLEAN SetUpFastHelpListRegions( INT32 iXPosition[], INT32 iYPosition[], INT32 iWidth[], STR16 sString[], INT32 iSize ) { NOT_PORTED( "SetUpFastHelpListRegions", "Strategic/Map Screen Interface.c" ); return( 0 ); }
void StartShowingInterfaceFastHelpText( void ) { NOT_PORTED( "StartShowingInterfaceFastHelpText", "Strategic/Map Screen Interface.c" ); }
SGPRect AssignmentDimensions = { 0,0, 100, 95};
SGPPoint AssignmentPosition = { 120, 150 };
SGPRect AttributeDimensions={0,0,100,95};
SGPPoint AttributePosition={220,150};
BOOLEAN CheckIfSalaryIncreasedAndSayQuote( SOLDIERTYPE *pSoldier, BOOLEAN fTriggerContractMenu ) { NOT_PORTED( "CheckIfSalaryIncreasedAndSayQuote", "Strategic/Map Screen Interface.c" ); return( 0 ); }
SGPRect ContractDimensions={0,0,140,60};
SGPPoint ContractPosition={120,50};
void FindAndSetThisContractSoldier( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "FindAndSetThisContractSoldier", "Strategic/Map Screen Interface.c" ); }
void HandleLeavingOfEquipmentInCurrentSector( UINT32 uiMercId ) { NOT_PORTED( "HandleLeavingOfEquipmentInCurrentSector", "Strategic/Map Screen Interface.c" ); }
void HandleMercLeavingEquipmentInDrassen( UINT32 uiMercId ) { NOT_PORTED( "HandleMercLeavingEquipmentInDrassen", "Strategic/Map Screen Interface.c" ); }
void HandleMercLeavingEquipmentInOmerta( UINT32 uiMercId ) { NOT_PORTED( "HandleMercLeavingEquipmentInOmerta", "Strategic/Map Screen Interface.c" ); }
BOOLEAN IsEntryInSelectedListSet( INT8 bEntry ) { NOT_PORTED( "IsEntryInSelectedListSet", "Strategic/Map Screen Interface.c" ); return( 0 ); }
SGPPoint OrigAssignmentPosition = { 120, 150 };
SGPPoint OrigAttributePosition={220,150};
SGPPoint OrigContractPosition={120,50};
SGPPoint OrigSquadPosition ={ 160, 150 };
SGPPoint OrigTrainPosition={160,150};
SGPPoint OrigVehiclePosition={160,150};
SGPRect RepairDimensions={0,0,80,80};
SGPPoint RepairPosition={160,150};
void ResetSelectedListForMapScreen( void ) { NOT_PORTED( "ResetSelectedListForMapScreen", "Strategic/Map Screen Interface.c" ); }
SGPRect SquadDimensions ={ 0, 0, 140, 60 };
SGPPoint SquadPosition ={ 160, 150 };
SGPRect TrainDimensions={0,0,100,95};
SGPPoint TrainPosition={160,150};
void UpdateMapScreenAssignmentPositions( void ) { NOT_PORTED( "UpdateMapScreenAssignmentPositions", "Strategic/Map Screen Interface.c" ); }
SGPRect VehicleDimensions={0,0,80,60};
SGPPoint VehiclePosition={160,150};
BOOLEAN fSelectedListOfMercsForMapScreen[ MAX_CHARACTER_COUNT ];
BOOLEAN fShowAssignmentMenu = FALSE;
BOOLEAN fShowAttributeMenu = FALSE;
BOOLEAN fShowMapScreenMovementList = FALSE;
BOOLEAN fShowRemoveMenu =  FALSE;
BOOLEAN fShowSquadMenu = FALSE;
BOOLEAN fShowTrainingMenu = FALSE;
INT32 giAssignHighLine=-1;
INT32 giBoxY = 0;
INT32 giContractHighLine = -1;
UINT32    guiPOPUPBORDERS;
UINT32    guiPOPUPTEX;

// ---------------------------------------------------------------------------
// Strategic/Meanwhile.c

BOOLEAN AreInMeanwhile( ) { NOT_PORTED( "AreInMeanwhile", "Strategic/Meanwhile.c" ); return( 0 ); }
BOOLEAN BeginMeanwhile( UINT8 ubMeanwhileID ) { NOT_PORTED( "BeginMeanwhile", "Strategic/Meanwhile.c" ); return( 0 ); }
void HandleFlowersMeanwhileScene( INT8 bTimeCode ) { NOT_PORTED( "HandleFlowersMeanwhileScene", "Strategic/Meanwhile.c" ); }
UINT32 uiMeanWhileFlags = 0;
UINT8 GetMeanwhileID( ) { NOT_PORTED( "GetMeanwhileID", "Strategic/Meanwhile.c" ); return( 0 ); }
BOOLEAN								gfInMeanwhile = FALSE;
void HandleFirstBattleEndingWhileInTown( INT16 sSectorX, INT16 sSectorY, INT16 bSectorZ, BOOLEAN fFromAutoResolve ) { NOT_PORTED( "HandleFirstBattleEndingWhileInTown", "Strategic/Meanwhile.c" ); }
BOOLEAN AreReloadingFromMeanwhile( ) { NOT_PORTED( "AreReloadingFromMeanwhile", "Strategic/Meanwhile.c" ); return( 0 ); }
MEANWHILE_DEFINITION	gCurrentMeanwhileDef;

// ---------------------------------------------------------------------------
// Strategic/Player Command.c

void ReplaceSoldierProfileInPlayerGroup( UINT8 ubGroupID, UINT8 ubOldProfile, UINT8 ubNewProfile ) { NOT_PORTED( "ReplaceSoldierProfileInPlayerGroup", "Strategic/Player Command.c" ); }
BOOLEAN SetThisSectorAsEnemyControlled( INT16 sMapX, INT16 sMapY, INT8 bMapZ, BOOLEAN fContested ) { NOT_PORTED( "SetThisSectorAsEnemyControlled", "Strategic/Player Command.c" ); return( 0 ); }
BOOLEAN SetThisSectorAsPlayerControlled( INT16 sMapX, INT16 sMapY, INT8 bMapZ, BOOLEAN fContested ) { NOT_PORTED( "SetThisSectorAsPlayerControlled", "Strategic/Player Command.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// Strategic/PreBattle Interface.c

void InitPreBattleInterface( GROUP *pBattleGroup, BOOLEAN fPersistantPBI ) { NOT_PORTED( "InitPreBattleInterface", "Strategic/PreBattle Interface.c" ); }
BOOLEAN fDisableMapInterfaceDueToBattle = FALSE;
void CalculateNonPersistantPBIInfo() { NOT_PORTED( "CalculateNonPersistantPBIInfo", "Strategic/PreBattle Interface.c" ); }
void LogBattleResults( UINT8 ubVictoryCode) { NOT_PORTED( "LogBattleResults", "Strategic/PreBattle Interface.c" ); }
BOOLEAN gfAutomaticallyStartAutoResolve = FALSE;
UINT8 gubPBSectorX = 0;
UINT8 gubPBSectorY = 0;
UINT8 gubPBSectorZ = 0;
BOOLEAN gfEnteringMapScreenToEnterPreBattleInterface = FALSE;
BOOLEAN gfGotoSectorTransition = FALSE;
BOOLEAN gfTacticalTraversal = FALSE;
BOOLEAN gfUsePersistantPBI;
GROUP *gpBattleGroup = NULL;
SOLDIERTYPE *gpTacticalTraversalChosenSoldier = NULL;
GROUP *gpTacticalTraversalGroup = NULL;
BOOLEAN gfRenderPBInterface;

// ---------------------------------------------------------------------------
// Strategic/Queen Command.c

UINT8 NumEnemiesInAnySector( INT16 sSectorX, INT16 sSectorY, INT16 sSectorZ ) { return( 0 ); }
UNDERGROUND_SECTORINFO* FindUnderGroundSector( INT16 sMapX, INT16 sMapY, UINT8 bMapZ ) { NOT_PORTED( "FindUnderGroundSector", "Strategic/Queen Command.c" ); return( NULL ); }
SECTORINFO SectorInfo[256];
UNDERGROUND_SECTORINFO *gpUndergroundSectorInfoHead = NULL;
void BeginCaptureSquence( ) { NOT_PORTED( "BeginCaptureSquence", "Strategic/Queen Command.c" ); }
void EndCaptureSequence( ) { NOT_PORTED( "EndCaptureSequence", "Strategic/Queen Command.c" ); }
void EnemyCapturesPlayerSoldier( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "EnemyCapturesPlayerSoldier", "Strategic/Queen Command.c" ); }
BOOLEAN gfPendingEnemies = FALSE;
UINT8 NumEnemiesInSector( INT16 sSectorX, INT16 sSectorY ) { NOT_PORTED( "NumEnemiesInSector", "Strategic/Queen Command.c" ); return( 0 ); }
void ProcessQueenCmdImplicationsOfDeath( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "ProcessQueenCmdImplicationsOfDeath", "Strategic/Queen Command.c" ); }
void EndTacticalBattleForEnemy() { NOT_PORTED( "EndTacticalBattleForEnemy", "Strategic/Queen Command.c" ); }
UINT8 NumHostilesInSector( INT16 sSectorX, INT16 sSectorY, INT16 sSectorZ ) { NOT_PORTED( "NumHostilesInSector", "Strategic/Queen Command.c" ); return( 0 ); }
BOOLEAN PrepareEnemyForSectorBattle() { NOT_PORTED( "PrepareEnemyForSectorBattle", "Strategic/Queen Command.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// Strategic/Scheduling.c

BOOLEAN ExtractScheduleDoorLockAndUnlockInfo( SOLDIERTYPE * pSoldier, UINT32 * puiOpeningTime, UINT32 * puiClosingTime ) { NOT_PORTED( "ExtractScheduleDoorLockAndUnlockInfo", "Strategic/Scheduling.c" ); return( 0 ); }
void ProcessTacticalSchedule( UINT8 ubScheduleID ) { NOT_PORTED( "ProcessTacticalSchedule", "Strategic/Scheduling.c" ); }
void PostSchedules() { NOT_PORTED( "PostSchedules", "Strategic/Scheduling.c" ); }
void DeleteSchedule( UINT8 ubScheduleID ) { NOT_PORTED( "DeleteSchedule", "Strategic/Scheduling.c" ); }

// ---------------------------------------------------------------------------
// Strategic/Strategic AI.c

void CheckEnemyControlledSector( UINT8 ubSectorID ) { NOT_PORTED( "CheckEnemyControlledSector", "Strategic/Strategic AI.c" ); }
void EvaluateQueenSituation() { NOT_PORTED( "EvaluateQueenSituation", "Strategic/Strategic AI.c" ); }
void InitStrategicAI() { NOT_PORTED( "InitStrategicAI", "Strategic/Strategic AI.c" ); }
void InvestigateSector( UINT8 ubSectorID ) { NOT_PORTED( "InvestigateSector", "Strategic/Strategic AI.c" ); }
void KillStrategicAI() { NOT_PORTED( "KillStrategicAI", "Strategic/Strategic AI.c" ); }
void StrategicHandleMineThatRanOut( UINT8 ubSectorID ) { NOT_PORTED( "StrategicHandleMineThatRanOut", "Strategic/Strategic AI.c" ); }
void ExecuteStrategicAIAction( UINT16 usActionCode, INT16 sSectorX, INT16 sSectorY ) { NOT_PORTED( "ExecuteStrategicAIAction", "Strategic/Strategic AI.c" ); }

// ---------------------------------------------------------------------------
// Strategic/Strategic Event Handler.c

void AddSecondAirportAttendant( void ) { NOT_PORTED( "AddSecondAirportAttendant", "Strategic/Strategic Event Handler.c" ); }
void BobbyRayPurchaseEventCallback( UINT8 ubOrderID ) { NOT_PORTED( "BobbyRayPurchaseEventCallback", "Strategic/Strategic Event Handler.c" ); }
void HandleEarlyMorningEvents( void ) { NOT_PORTED( "HandleEarlyMorningEvents", "Strategic/Strategic Event Handler.c" ); }
void HandleNPCSystemEvent( UINT32 uiEvent ) { NOT_PORTED( "HandleNPCSystemEvent", "Strategic/Strategic Event Handler.c" ); }
void MakeCivGroupHostileOnNextSectorEntrance( UINT8 ubCivGroup ) { NOT_PORTED( "MakeCivGroupHostileOnNextSectorEntrance", "Strategic/Strategic Event Handler.c" ); }
void RemoveAssassin( UINT8 ubProfile ) { NOT_PORTED( "RemoveAssassin", "Strategic/Strategic Event Handler.c" ); }
UINT8		gubCambriaMedicalObjects;
void CheckForKingpinsMoneyMissing( BOOLEAN fFirstCheck ) { NOT_PORTED( "CheckForKingpinsMoneyMissing", "Strategic/Strategic Event Handler.c" ); }
void CheckForMissingHospitalSupplies( void ) { NOT_PORTED( "CheckForMissingHospitalSupplies", "Strategic/Strategic Event Handler.c" ); }

// ---------------------------------------------------------------------------
// Strategic/Strategic Merc Handler.c

void HourlyCamouflageUpdate( void ) { NOT_PORTED( "HourlyCamouflageUpdate", "Strategic/Strategic Merc Handler.c" ); }
void MercComplainAboutEquipment( UINT8 ubProfile ) { NOT_PORTED( "MercComplainAboutEquipment", "Strategic/Strategic Merc Handler.c" ); }
void MercDailyUpdate() { NOT_PORTED( "MercDailyUpdate", "Strategic/Strategic Merc Handler.c" ); }
void MercsContractIsFinished( UINT8 ubID ) { NOT_PORTED( "MercsContractIsFinished", "Strategic/Strategic Merc Handler.c" ); }
void RPCWhineAboutNoPay( UINT8 ubID ) { NOT_PORTED( "RPCWhineAboutNoPay", "Strategic/Strategic Merc Handler.c" ); }
BOOLEAN SoldierHasWorseEquipmentThanUsedTo( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "SoldierHasWorseEquipmentThanUsedTo", "Strategic/Strategic Merc Handler.c" ); return( 0 ); }
void UpdateBuddyAndHatedCounters( void ) { NOT_PORTED( "UpdateBuddyAndHatedCounters", "Strategic/Strategic Merc Handler.c" ); }
BOOLEAN fProcessingAMerc = FALSE;
SOLDIERTYPE *pProcessingSoldier = NULL;
void StrategicHandlePlayerTeamMercDeath( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "StrategicHandlePlayerTeamMercDeath", "Strategic/Strategic Merc Handler.c" ); }

// ---------------------------------------------------------------------------
// Strategic/Strategic Movement Costs.c

void InitStrategicMovementCosts( ) { }

UINT8 gubEncryptionArray3[ BASE_NUMBER_OF_ROTATION_ARRAYS * 3 ][ NEW_ROTATION_ARRAY_SIZE ] =
{
    {
    250,224,3,197,156,209,110,
    159,75,119,221,42,212,180,
    223,115,13,246,173,221,211,
    148,3,78,214,195,102,155,
    5,128,5,204,42,72,240,
    65,177,242,226,81,255,139,
    70,150,95,124,203,83,248
    },
    
    {
    234,33,49,205,144,43,212,
    44,249,86,116,150,112,80,
    244,150,120,207,182,110,50,
    179,160,41,114,31,130,253,
    243,221,106,120,118,181,252,
    103,30,238,119,10,242,187,
    99,99,210,197,153,71,176
    },
    
    {
    137,180,252,121,200,124,8,
    111,186,110,245,102,71,247,
    195,157,232,115,191,169,136,
    138,98,54,253,14,34,248,
    106,226,167,185,48,19,112,
    183,175,155,66,76,150,34,
    114,38,225,8,126,236,96
    },
    
    {
    16,220,169,218,40,146,208,
    171,96,114,57,235,189,141,
    227,252,238,194,231,160,128,
    231,91,85,175,137,143,46,
    106,176,119,234,149,173,154,
    114,52,93,90,126,142,222,
    243,157,223,56,7,82,175
    },
    
    {
    214,11,122,112,113,118,195,
    111,55,4,85,186,203,217,
    125,14,7,2,128,91,236,
    239,85,23,213,142,125,198,
    74,130,186,4,118,41,195,
    123,188,1,212,1,94,239,
    40,89,169,57,55,203,169
    },
    
    {
    107,224,17,213,57,56,188,
    177,120,49,183,211,64,230,
    226,84,84,171,122,18,226,
    165,77,205,198,31,112,139,
    65,93,107,58,110,22,144,
    19,97,87,140,177,42,4,
    192,72,174,177,138,11,166
    },
    
    {
    9,11,33,144,120,134,56,
    4,91,241,26,37,93,204,
    71,167,75,221,9,34,10,
    219,253,35,235,183,134,199,
    28,130,28,63,91,151,1,
    3,187,36,59,41,166,150,
    104,162,205,29,72,186,83
    },
    
    {
    196,130,182,208,71,167,231,
    133,59,210,10,82,151,243,
    72,199,77,48,187,1,229,
    90,194,112,224,238,252,108,
    206,154,86,168,215,178,231,
    84,179,166,10,22,174,219,
    127,163,226,226,243,31,38
    },
    
    {
    151,198,6,214,2,99,210,
    26,142,255,31,154,133,47,
    111,116,53,2,99,76,220,
    32,138,65,181,182,139,192,
    37,121,215,223,133,181,173,
    70,135,166,142,83,146,1,
    243,133,54,3,113,189,13
    },
    
    {
    218,245,135,17,201,119,232,
    222,199,170,217,219,28,16,
    3,178,162,3,204,38,47,
    12,104,170,218,33,215,196,
    149,34,158,166,210,45,34,
    243,172,26,99,60,84,204,
    28,18,35,143,222,62,46
    },
    
    {
    60,75,3,168,92,248,239,
    242,4,39,47,181,156,203,
    212,206,79,31,30,121,87,
    53,27,131,225,189,185,224,
    197,139,173,133,179,233,43,
    197,57,111,229,53,35,75,
    91,56,162,191,210,60,204
    },
    
    {
    204,16,230,187,172,49,5,
    6,62,173,174,199,231,242,
    88,238,27,145,67,3,252,
    116,22,44,104,24,248,161,
    191,68,19,63,190,51,179,
    124,223,155,19,121,99,175,
    236,86,157,100,225,151,149
    },
    
    {
    20,225,193,156,236,144,244,
    233,27,222,169,213,53,207,
    99,209,213,167,118,171,224,
    107,166,60,107,5,215,26,
    193,227,130,90,118,110,40,
    15,9,41,122,128,4,213,
    119,214,25,121,36,43,50
    },
    
    {
    145,47,181,236,88,31,32,
    115,104,90,150,49,168,172,
    179,101,188,142,221,234,236,
    228,41,88,211,109,94,201,
    158,144,56,104,73,210,109,
    23,168,157,173,64,144,150,
    18,68,3,56,48,116,165
    },
    
    {
    244,90,27,112,128,36,134,
    214,150,207,139,84,223,171,
    128,173,54,7,27,180,4,
    201,54,253,233,84,240,76,
    115,170,33,14,5,159,140,
    205,195,253,229,225,165,86,
    11,58,114,131,107,165,215
    },
    
    {
    127,30,93,91,165,158,58,
    91,236,151,103,207,65,207,
    224,16,142,150,170,76,137,
    179,3,245,230,90,117,207,
    4,1,32,217,158,175,10,
    214,182,171,214,154,51,253,
    189,234,95,204,17,14,207
    },
    
    {
    251,51,223,223,24,80,138,
    60,244,179,168,186,1,21,
    12,239,194,171,206,186,121,
    108,254,72,86,66,135,179,
    75,154,160,214,228,28,109,
    100,31,230,13,217,190,45,
    212,123,22,131,225,202,182
    },
    
    {
    185,198,186,9,155,133,18,
    53,111,146,55,105,127,17,
    220,228,159,10,193,193,233,
    209,13,3,157,84,98,206,
    113,120,76,80,52,103,3,
    69,15,214,66,155,70,31,
    44,43,203,79,226,242,132
    },
    
    {
    243,234,219,137,211,230,117,
    77,78,213,164,239,148,89,
    188,164,131,43,255,119,66,
    78,239,81,106,25,124,145,
    243,179,114,20,144,27,54,
    248,181,69,49,9,19,129,
    246,21,163,160,145,26,21
    },
    
    {
    19,244,140,188,119,3,162,
    214,207,50,237,66,223,44,
    37,110,211,126,117,193,202,
    185,39,26,89,15,255,186,
    152,204,45,61,223,196,18,
    230,196,12,213,241,104,9,
    2,33,192,82,18,67,223
    },
    
    {
    74,68,234,227,249,134,5,
    155,29,216,149,124,210,253,
    70,1,251,206,7,6,169,
    11,110,69,164,249,34,121,
    124,192,237,83,24,179,204,
    195,70,140,154,203,57,204,
    154,84,113,52,162,44,11
    },
    
    {
    149,12,210,227,237,40,13,
    145,9,125,242,172,155,114,
    134,79,24,170,101,90,40,
    201,183,100,21,213,235,222,
    1,235,97,78,63,140,139,
    41,175,36,176,69,106,21,
    222,78,151,1,31,62,206
    },
    
    {
    111,142,87,207,172,114,135,
    240,251,218,183,28,227,230,
    7,172,200,86,82,11,141,
    106,27,97,114,183,48,49,
    236,5,27,61,172,200,203,
    128,129,90,113,165,107,124,
    2,196,116,74,95,198,166
    },
    
    {
    36,157,67,183,185,88,56,
    196,189,140,108,182,108,4,
    207,158,104,168,192,176,19,
    219,132,39,248,42,196,176,
    100,106,126,180,172,179,32,
    32,102,40,67,229,250,6,
    212,3,207,255,251,39,137
    },
    
    {
    75,159,202,137,103,226,221,
    61,6,107,208,82,34,206,
    43,111,163,245,105,131,160,
    221,86,66,164,127,159,241,
    252,63,209,15,117,177,134,
    241,155,33,226,253,211,145,
    55,122,105,182,231,179,227
    },
    
    {
    157,96,103,188,105,64,44,
    218,9,130,220,208,31,209,
    165,84,23,196,202,232,165,
    52,185,56,150,110,141,11,
    65,114,137,84,121,247,180,
    97,83,114,27,129,147,201,
    227,59,40,2,192,121,117
    },
    
    {
    141,213,168,224,119,181,65,
    98,40,127,183,126,248,200,
    61,116,77,83,91,13,104,
    56,217,205,187,161,226,238,
    229,156,224,248,17,35,26,
    72,247,255,100,102,62,145,
    12,135,83,17,77,255,163
    },
    
    {
    114,95,19,65,117,142,233,
    198,248,84,19,166,59,238,
    91,165,4,102,92,171,109,
    125,153,177,72,137,125,255,
    201,156,23,103,141,9,230,
    198,139,174,164,127,20,8,
    55,25,105,110,215,204,24
    },
    
    {
    158,164,46,157,212,125,174,
    116,154,138,38,34,169,58,
    43,99,220,22,105,253,182,
    66,163,101,91,9,182,186,
    147,53,45,66,185,174,198,
    244,21,25,133,42,145,223,
    147,19,91,117,172,252,72
    },
    
    {
    49,66,21,133,143,27,168,
    148,62,162,138,247,194,151,
    175,153,19,96,160,84,252,
    176,202,168,181,193,91,4,
    91,206,171,158,213,18,227,
    101,224,241,223,225,148,168,
    252,160,86,4,213,6,111
    },
    
    {
    144,151,17,65,208,251,3,
    77,204,130,87,4,157,7,
    28,165,66,66,8,17,95,
    85,91,208,59,252,247,77,
    146,111,174,109,148,149,48,
    134,177,171,170,239,125,216,
    120,18,77,240,230,76,226
    },
    
    {
    210,134,132,192,156,253,190,
    117,63,210,141,138,131,45,
    185,81,35,254,244,69,17,
    145,239,66,118,235,177,58,
    145,10,125,173,254,99,41,
    155,144,176,54,26,63,107,
    135,92,92,2,13,83,139
    },
    
    {
    51,60,163,170,147,164,49,
    58,161,146,230,89,121,242,
    4,248,134,113,158,82,65,
    18,148,65,101,47,159,144,
    148,39,206,229,233,148,16,
    64,113,112,11,203,242,240,
    255,1,19,113,237,186,66
    },
    
    {
    89,159,78,103,56,246,78,
    204,4,21,252,53,204,162,
    14,168,189,244,222,214,188,
    53,154,156,141,90,137,154,
    195,28,5,79,102,155,54,
    192,149,251,61,20,11,162,
    196,30,206,82,172,93,1
    },
    
    {
    226,222,85,249,190,223,200,
    178,240,60,187,187,232,97,
    207,164,185,5,211,32,8,
    168,23,210,90,85,110,5,
    12,44,92,46,148,220,104,
    161,95,153,5,51,231,168,
    13,54,84,34,77,166,72
    },
    
    {
    252,15,213,37,242,26,114,
    115,99,46,77,163,196,100,
    157,235,193,113,53,117,144,
    72,105,138,167,8,22,7,
    97,184,138,186,169,200,185,
    7,73,199,135,77,234,79,
    143,149,114,153,47,242,186
    },
    
    {
    187,60,9,83,243,54,78,
    90,20,70,81,255,107,243,
    177,221,63,217,7,159,51,
    56,113,50,168,185,8,252,
    138,74,218,63,120,74,198,
    59,206,5,205,40,123,185,
    46,167,40,14,241,178,153
    },
    
    {
    75,41,175,215,50,141,196,
    250,196,198,238,44,224,253,
    14,195,247,8,102,7,200,
    205,196,115,107,61,202,22,
    142,105,139,229,44,24,255,
    154,171,123,119,239,174,72,
    160,219,106,222,45,158,228
    },
    
    {
    201,188,54,248,57,37,25,
    96,199,162,200,176,46,20,
    27,160,39,217,196,100,58,
    103,23,127,168,47,95,229,
    39,234,244,187,179,238,89,
    154,37,140,111,160,190,49,
    56,56,126,62,22,213,80
    },
    
    {
    81,12,160,241,248,231,70,
    171,127,226,220,168,223,151,
    45,22,115,217,54,204,131,
    100,66,186,63,198,114,191,
    69,158,2,56,67,137,48,
    242,216,196,25,192,64,253,
    95,93,232,65,242,229,139
    },
    
    {
    134,221,148,217,202,95,252,
    95,61,51,127,170,99,97,
    40,82,194,103,179,250,244,
    25,250,229,172,5,102,45,
    149,205,194,61,150,45,7,
    167,96,27,110,234,204,213,
    117,58,248,57,20,234,161
    },
    
    {
    38,213,157,169,107,23,175,
    84,238,15,28,30,134,243,
    88,168,69,218,79,201,159,
    159,4,16,64,125,5,223,
    214,149,64,121,210,33,68,
    249,64,123,162,195,195,200,
    107,77,238,103,118,198,207
    },
    
    {
    232,120,145,34,201,147,8,
    220,158,104,126,144,240,77,
    8,89,132,187,230,206,52,
    139,46,181,45,26,125,223,
    181,244,93,1,55,20,46,
    220,205,75,29,161,7,5,
    34,193,17,215,109,50,25
    },
    
    {
    25,89,86,245,1,51,123,
    253,111,240,58,28,252,69,
    144,241,90,250,19,53,165,
    34,9,11,197,1,207,136,
    105,56,90,29,184,34,29,
    30,96,214,85,38,248,211,
    231,131,125,190,194,106,204
    },
    
    {
    61,15,48,227,80,24,43,
    221,58,41,146,86,89,88,
    250,64,248,115,177,207,134,
    12,182,142,54,217,120,46,
    111,96,32,51,32,37,151,
    15,72,90,11,200,212,66,
    17,187,46,58,64,154,125
    },
    
    {
    176,94,60,25,239,233,78,
    19,10,51,143,104,187,179,
    159,185,176,236,250,20,228,
    122,71,189,152,144,122,121,
    149,165,253,58,50,118,92,
    202,216,34,158,78,119,147,
    232,32,175,242,105,5,20
    },
    
    {
    88,62,37,83,109,101,204,
    176,66,65,101,138,12,229,
    157,97,249,172,65,38,232,
    47,177,45,30,73,118,158,
    209,49,230,186,172,61,84,
    202,3,116,192,24,3,129,
    135,189,122,24,1,172,139
    },
    
    {
    115,137,193,238,244,237,60,
    4,136,178,113,108,224,44,
    23,96,32,227,245,129,17,
    62,100,83,120,217,93,33,
    161,164,138,122,190,26,26,
    17,48,159,188,27,71,132,
    155,5,167,136,166,149,216
    },
    
    {
    124,10,86,29,212,50,96,
    40,191,32,87,212,177,122,
    184,100,207,41,78,103,73,
    208,226,235,2,23,9,255,
    153,233,21,34,48,194,23,
    194,249,39,252,94,6,68,
    157,81,56,5,229,1,239
    },
    
    {
    109,209,104,83,161,130,167,
    172,101,12,168,226,109,80,
    124,120,101,130,117,14,239,
    162,172,222,143,156,249,47,
    182,69,250,40,239,237,75,
    18,96,198,112,106,145,201,
    171,208,196,95,49,54,187
    },
    
    {
    125,238,86,66,116,112,229,
    80,35,251,120,41,196,128,
    141,64,28,109,190,69,41,
    7,139,44,39,89,183,137,
    4,83,178,29,23,51,255,
    218,62,204,31,93,41,202,
    220,250,247,133,158,120,253
    },
    
    {
    117,124,147,199,242,198,81,
    46,74,212,97,166,187,160,
    98,132,139,36,127,115,172,
    244,19,206,38,12,210,29,
    201,63,54,94,83,86,145,
    105,132,61,162,21,95,76,
    244,88,13,24,242,35,139
    },
    
    {
    191,252,45,196,59,89,93,
    15,158,95,25,209,189,162,
    46,60,61,146,124,209,115,
    74,54,193,42,248,209,175,
    155,184,122,14,184,40,48,
    143,46,158,66,212,21,89,
    120,234,207,110,136,175,12
    },
    
    {
    239,25,187,91,249,22,224,
    99,40,115,213,19,41,56,
    53,221,222,229,82,112,215,
    23,12,215,126,112,44,146,
    209,173,116,133,9,253,233,
    75,235,96,117,211,69,72,
    120,209,63,49,107,230,5
    },
    
    {
    98,24,14,131,155,143,55,
    150,221,114,139,140,10,153,
    84,73,144,203,3,226,232,
    129,64,28,254,91,143,128,
    99,100,112,138,96,179,122,
    168,183,133,108,113,69,98,
    167,230,45,116,11,32,225
    },
    
    {
    153,169,41,171,77,85,127,
    241,6,111,247,245,26,2,
    97,66,194,143,211,123,90,
    150,228,211,108,60,176,209,
    165,35,7,167,82,207,143,
    205,104,166,75,33,202,249,
    58,54,206,10,136,19,166
    },
    
    {
    146,29,30,194,190,208,94,
    195,8,67,217,18,255,127,
    64,188,106,114,153,172,177,
    98,54,195,32,99,153,14,
    221,5,133,140,46,33,255,
    187,212,29,98,102,47,125,
    80,232,235,19,180,106,219
    },  
};

BOOLEAN SectorIsImpassable( INT16 sSector ) { NOT_PORTED( "SectorIsImpassable", "Strategic/Strategic Movement Costs.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// Strategic/Strategic Movement.c

BOOLEAN AddWaypointToPGroup( GROUP* pGroup, UINT8 ubSectorX, UINT8 ubSectorY ) { NOT_PORTED( "AddWaypointToPGroup", "Strategic/Strategic Movement.c" ); return( 0 ); }
GROUP* CreateNewEnemyGroupDepartingFromSector( UINT32 uiSector, UINT8 ubNumAdmins, UINT8 ubNumTroops, UINT8 ubNumElites ) { NOT_PORTED( "CreateNewEnemyGroupDepartingFromSector", "Strategic/Strategic Movement.c" ); return( NULL ); }
void GroupArrivedAtSector( UINT8 ubGroupID, BOOLEAN fCheckForBattle, BOOLEAN fNeverLeft ) { NOT_PORTED( "GroupArrivedAtSector", "Strategic/Strategic Movement.c" ); }
UINT8 PlayerMercsInSector( UINT8 ubSectorX, UINT8 ubSectorY, UINT8 ubSectorZ ) { NOT_PORTED( "PlayerMercsInSector", "Strategic/Strategic Movement.c" ); return( 0 ); }
void RemoveAllGroups() { NOT_PORTED( "RemoveAllGroups", "Strategic/Strategic Movement.c" ); }
BOOLEAN AddPlayerToGroup( UINT8 ubGroupID, SOLDIERTYPE *pSoldier ) { NOT_PORTED( "AddPlayerToGroup", "Strategic/Strategic Movement.c" ); return( 0 ); }
BOOLEAN AttemptToMergeSeparatedGroups( GROUP *pGroup, BOOLEAN fDecrementTraversals ) { NOT_PORTED( "AttemptToMergeSeparatedGroups", "Strategic/Strategic Movement.c" ); return( 0 ); }
UINT8 CreateNewPlayerGroupDepartingFromSector( UINT8 ubSectorX, UINT8 ubSectorY ) { NOT_PORTED( "CreateNewPlayerGroupDepartingFromSector", "Strategic/Strategic Movement.c" ); return( 0 ); }
GROUP* GetGroup( UINT8 ubGroupID ) { NOT_PORTED( "GetGroup", "Strategic/Strategic Movement.c" ); return( NULL ); }
INT32 GetSectorMvtTimeForGroup( UINT8 ubSector, UINT8 ubDirection, GROUP *pGroup ) { NOT_PORTED( "GetSectorMvtTimeForGroup", "Strategic/Strategic Movement.c" ); return( 0 ); }
BOOLEAN gfUndergroundTacticalTraversal = FALSE;
void RemoveGroup( UINT8 ubGroupID ) { NOT_PORTED( "RemoveGroup", "Strategic/Strategic Movement.c" ); }
BOOLEAN RemovePlayerFromGroup( UINT8 ubGroupID, SOLDIERTYPE *pSoldier ) { NOT_PORTED( "RemovePlayerFromGroup", "Strategic/Strategic Movement.c" ); return( 0 ); }
void ResetMovementForEnemyGroupsInLocation( UINT8 ubSectorX, UINT8 ubSectorY ) { NOT_PORTED( "ResetMovementForEnemyGroupsInLocation", "Strategic/Strategic Movement.c" ); }
void SetGroupSectorValue( INT16 sSectorX, INT16 sSectorY, INT16 sSectorZ, UINT8 ubGroupID ) { NOT_PORTED( "SetGroupSectorValue", "Strategic/Strategic Movement.c" ); }
BOOLEAN PlayerIDGroupInMotion( UINT8 ubID ) { NOT_PORTED( "PlayerIDGroupInMotion", "Strategic/Strategic Movement.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// Strategic/Strategic Pathing.c

void ClearMercPathsAndWaypointsForAllInGroup( GROUP *pGroup ) { NOT_PORTED( "ClearMercPathsAndWaypointsForAllInGroup", "Strategic/Strategic Pathing.c" ); }

// ---------------------------------------------------------------------------
// Strategic/Strategic Town Loyalty.c

void DecrementTownLoyalty( INT8 bTownId, UINT32 uiLoyaltyDecrease ) { NOT_PORTED( "DecrementTownLoyalty", "Strategic/Strategic Town Loyalty.c" ); }
void DecrementTownLoyaltyEverywhere( UINT32 uiLoyaltyDecrease ) { NOT_PORTED( "DecrementTownLoyaltyEverywhere", "Strategic/Strategic Town Loyalty.c" ); }
INT32 GetNumberOfWholeTownsUnderControl( void ) { NOT_PORTED( "GetNumberOfWholeTownsUnderControl", "Strategic/Strategic Town Loyalty.c" ); return( 0 ); }
void HandleTownLoyalty( void ) { NOT_PORTED( "HandleTownLoyalty", "Strategic/Strategic Town Loyalty.c" ); }
void HandleTownLoyaltyForNPCRecruitment( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "HandleTownLoyaltyForNPCRecruitment", "Strategic/Strategic Town Loyalty.c" ); }
void InitTownLoyalty( void ) { NOT_PORTED( "InitTownLoyalty", "Strategic/Strategic Town Loyalty.c" ); }
INT32 IsTownUnderCompleteControlByPlayer( INT8 bTownId ) { NOT_PORTED( "IsTownUnderCompleteControlByPlayer", "Strategic/Strategic Town Loyalty.c" ); return( 0 ); }
TOWN_LOYALTY gTownLoyalty[ NUM_TOWNS ];

BOOLEAN gfTownUsesLoyalty[ NUM_TOWNS ] =
{
	FALSE,		// not a town - blank sector index
	TRUE	,		// OMERTA
	TRUE,			// DRASSEN
	TRUE,			// ALMA
	TRUE,			// GRUMM
	FALSE,		// TIXA
	TRUE,			// CAMBRIA
	FALSE,		// SAN_MONA
	FALSE,		// ESTONI
	FALSE,		// ORTA
	TRUE,			// BALIME
	TRUE,			// MEDUNA
	TRUE,			// CHITZENA
};

void HandleGlobalLoyaltyEvent( UINT8 ubEventType, INT16 sSectorX, INT16 sSectorY, INT8 bSectorZ) { NOT_PORTED( "HandleGlobalLoyaltyEvent", "Strategic/Strategic Town Loyalty.c" ); }
void HandleMurderOfCivilian( SOLDIERTYPE *pSoldier, BOOLEAN fIntentional ) { NOT_PORTED( "HandleMurderOfCivilian", "Strategic/Strategic Town Loyalty.c" ); }
void IncrementTownLoyalty( INT8 bTownId, UINT32 uiLoyaltyIncrease ) { NOT_PORTED( "IncrementTownLoyalty", "Strategic/Strategic Town Loyalty.c" ); }
void IncrementTownLoyaltyEverywhere( UINT32 uiLoyaltyIncrease ) { NOT_PORTED( "IncrementTownLoyaltyEverywhere", "Strategic/Strategic Town Loyalty.c" ); }
void MaximizeLoyaltyForDeidrannaKilled(void) { NOT_PORTED( "MaximizeLoyaltyForDeidrannaKilled", "Strategic/Strategic Town Loyalty.c" ); }
void ReduceLoyaltyForRebelsBetrayed(void) { NOT_PORTED( "ReduceLoyaltyForRebelsBetrayed", "Strategic/Strategic Town Loyalty.c" ); }
void SetTheFirstBattleSector( INT16 sSectorValue ) { NOT_PORTED( "SetTheFirstBattleSector", "Strategic/Strategic Town Loyalty.c" ); }
void BuildListOfTownSectors( void ) { NOT_PORTED( "BuildListOfTownSectors", "Strategic/Strategic Town Loyalty.c" ); }
void HandleLoyaltyImplicationsOfMercRetreat( INT8 bRetreatCode, INT16 sSectorX, INT16 sSectorY, INT16 sSectorZ ) { NOT_PORTED( "HandleLoyaltyImplicationsOfMercRetreat", "Strategic/Strategic Town Loyalty.c" ); }
INT32 pTownLocationsList[ 40 ];
INT32 pTownNamesList[ 40 ];
void ReadInDistancesBetweenTowns( void ) { NOT_PORTED( "ReadInDistancesBetweenTowns", "Strategic/Strategic Town Loyalty.c" ); }

// ---------------------------------------------------------------------------
// Strategic/Town Militia.c

void HandleInterfaceMessageForContinuingTrainingMilitia( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "HandleInterfaceMessageForContinuingTrainingMilitia", "Strategic/Town Militia.c" ); }
INT8 SoldierClassToMilitiaRank(UINT8 ubSoldierClass) { NOT_PORTED( "SoldierClassToMilitiaRank", "Strategic/Town Militia.c" ); return( 0 ); }
void StrategicRemoveMilitiaFromSector(INT16 sMapX, INT16 sMapY, UINT8 ubRank, UINT8 ubHowMany) { NOT_PORTED( "StrategicRemoveMilitiaFromSector", "Strategic/Town Militia.c" ); }
void HandleMilitiaStatusInCurrentMapBeforeLoadingNewMap( void ) { NOT_PORTED( "HandleMilitiaStatusInCurrentMapBeforeLoadingNewMap", "Strategic/Town Militia.c" ); }
void AddSectorForSoldierToListOfSectorsThatCompletedMilitiaTraining( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "AddSectorForSoldierToListOfSectorsThatCompletedMilitiaTraining", "Strategic/Town Militia.c" ); }
void ClearSectorListForCompletedTrainingOfMilitia( void ) { NOT_PORTED( "ClearSectorListForCompletedTrainingOfMilitia", "Strategic/Town Militia.c" ); }
void HandleContinueOfTownTraining( void ) { NOT_PORTED( "HandleContinueOfTownTraining", "Strategic/Town Militia.c" ); }
void HandleInterfaceMessageForCostOfTrainingMilitia( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "HandleInterfaceMessageForCostOfTrainingMilitia", "Strategic/Town Militia.c" ); }
BOOLEAN IsSAMSiteFullOfMilitia( INT16 sSectorX, INT16 sSectorY ) { NOT_PORTED( "IsSAMSiteFullOfMilitia", "Strategic/Town Militia.c" ); return( 0 ); }
BOOLEAN IsTownFullMilitia( INT8 bTownId ) { NOT_PORTED( "IsTownFullMilitia", "Strategic/Town Militia.c" ); return( 0 ); }
BOOLEAN MilitiaTrainingAllowedInSector( INT16 sSectorX, INT16 sSectorY, INT8 bSectorZ ) { NOT_PORTED( "MilitiaTrainingAllowedInSector", "Strategic/Town Militia.c" ); return( 0 ); }
BOOLEAN SectorOursAndPeaceful( INT16 sMapX, INT16 sMapY, INT8 bMapZ ) { NOT_PORTED( "SectorOursAndPeaceful", "Strategic/Town Militia.c" ); return( 0 ); }
void TownMilitiaTrainingCompleted( SOLDIERTYPE *pTrainer, INT16 sMapX, INT16 sMapY ) { NOT_PORTED( "TownMilitiaTrainingCompleted", "Strategic/Town Militia.c" ); }
SOLDIERTYPE *pMilitiaTrainerSoldier = NULL;

// ---------------------------------------------------------------------------
// Strategic/mapscreen.c

BOOLEAN fInMapMode = FALSE;
BOOLEAN fMapPanelDirty = TRUE;
INT32 giCommonGlowBaseTime = 0;
INT32 giFlashAssignBaseTime = 0;
INT32 giFlashContractBaseTime = 0;
UINT32 guiFlashCursorBaseTime = 0;
INT32 giPotCharPathBaseTime = 0;
void EndMapScreen( BOOLEAN fDuringFade ) { NOT_PORTED( "EndMapScreen", "Strategic/mapscreen.c" ); }
BOOLEAN HandlePreloadOfMapGraphics( void ) { return( TRUE ); }
void HandleRemovalOfPreLoadedMapGraphics( void ) { }
void ChangeSelectedMapSector( INT16 sMapX, INT16 sMapY, INT8 bMapZ ) { NOT_PORTED( "ChangeSelectedMapSector", "Strategic/mapscreen.c" ); }
BOOLEAN ContinueDialogue(SOLDIERTYPE *pSoldier, BOOLEAN fDone ) { NOT_PORTED( "ContinueDialogue", "Strategic/mapscreen.c" ); return( 0 ); }
void DrawFace( INT16 sCharNumber ) { NOT_PORTED( "DrawFace", "Strategic/mapscreen.c" ); }
void ReBuildCharactersList( void ) { NOT_PORTED( "ReBuildCharactersList", "Strategic/mapscreen.c" ); }
void RebuildContractBoxForMerc( SOLDIERTYPE *pCharacter ) { NOT_PORTED( "RebuildContractBoxForMerc", "Strategic/mapscreen.c" ); }
BOOLEAN SetInfoChar( UINT8 ubID ) { NOT_PORTED( "SetInfoChar", "Strategic/mapscreen.c" ); return( 0 ); }
void TellPlayerWhyHeCantCompressTime( void ) { NOT_PORTED( "TellPlayerWhyHeCantCompressTime", "Strategic/mapscreen.c" ); }
INT8 bSelectedInfoChar = -1;
BOOLEAN fCharacterInfoPanelDirty = TRUE;
BOOLEAN fReDrawFace=FALSE;
BOOLEAN fTeamPanelDirty = TRUE;
BOOLEAN fMapInventoryItem=FALSE;
BOOLEAN fShowDescriptionFlag=FALSE;
BOOLEAN fShowInventoryFlag = FALSE;
MOUSE_REGION gMPanelRegion;
UINT32	guiMapInvSecondHandBlockout;
void InternalMAPBeginItemPointer( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "InternalMAPBeginItemPointer", "Strategic/mapscreen.c" ); }
void MAPEndItemPointer( ) { NOT_PORTED( "MAPEndItemPointer", "Strategic/mapscreen.c" ); }
BOOLEAN MAPInternalInitItemDescriptionBox( OBJECTTYPE *pObject, UINT8 ubStatusIndex, SOLDIERTYPE *pSoldier ) { NOT_PORTED( "MAPInternalInitItemDescriptionBox", "Strategic/mapscreen.c" ); return( 0 ); }
BOOLEAN CanChangeSleepStatusForCharSlot( INT8 bCharNumber ) { NOT_PORTED( "CanChangeSleepStatusForCharSlot", "Strategic/mapscreen.c" ); return( 0 ); }
BOOLEAN CanChangeSleepStatusForSoldier( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "CanChangeSleepStatusForSoldier", "Strategic/mapscreen.c" ); return( 0 ); }
BOOLEAN fDrawCharacterList = TRUE;

// ---------------------------------------------------------------------------
// Strategic/strategic town reputation.c

void HandleSpreadOfAllTownsOpinion( void ) { NOT_PORTED( "HandleSpreadOfAllTownsOpinion", "Strategic/strategic town reputation.c" ); }
void InitializeProfilesForTownReputation( void ) { NOT_PORTED( "InitializeProfilesForTownReputation", "Strategic/strategic town reputation.c" ); }
void PostEventsForSpreadOfTownOpinion( void ) { NOT_PORTED( "PostEventsForSpreadOfTownOpinion", "Strategic/strategic town reputation.c" ); }

// ---------------------------------------------------------------------------
// Tactical/Air Raid.c

BOOLEAN BeginAirRaid( ) { NOT_PORTED( "BeginAirRaid", "Tactical/Air Raid.c" ); return( 0 ); }
void EndAirRaid( ) { NOT_PORTED( "EndAirRaid", "Tactical/Air Raid.c" ); }
BOOLEAN InAirRaid( ) { NOT_PORTED( "InAirRaid", "Tactical/Air Raid.c" ); return( 0 ); }
BOOLEAN				gfInAirRaid					= FALSE;

// ---------------------------------------------------------------------------
// Tactical/Animation Control.c

UINT16 gubAnimSurfaceCorpseID[ TOTALBODYTYPES ][ NUMANIMATIONSTATES ];

// ---------------------------------------------------------------------------
// Tactical/Auto Bandage.c

void SetAutoBandageComplete( void ) { NOT_PORTED( "SetAutoBandageComplete", "Tactical/Auto Bandage.c" ); }
void ShouldBeginAutoBandage( ) { NOT_PORTED( "ShouldBeginAutoBandage", "Tactical/Auto Bandage.c" ); }

// ---------------------------------------------------------------------------
// Tactical/Boxing.c

BOOLEAN AnotherFightPossible( void ) { NOT_PORTED( "AnotherFightPossible", "Tactical/Boxing.c" ); return( 0 ); }
BOOLEAN BoxerAvailable( void ) { NOT_PORTED( "BoxerAvailable", "Tactical/Boxing.c" ); return( 0 ); }
BOOLEAN BoxerExists( void ) { NOT_PORTED( "BoxerExists", "Tactical/Boxing.c" ); return( 0 ); }
BOOLEAN gfBoxerFought[ NUM_BOXERS ] = { FALSE, FALSE, FALSE };
BOOLEAN gfBoxersResting = FALSE;
UINT8	gubBoxersRests = 0;
UINT8	gubBoxingMatchesWon = 0;
void BoxingMovementCheck( SOLDIERTYPE * pSoldier ) { NOT_PORTED( "BoxingMovementCheck", "Tactical/Boxing.c" ); }
void BoxingPlayerDisqualified( SOLDIERTYPE * pOffender, INT8 bReason ) { NOT_PORTED( "BoxingPlayerDisqualified", "Tactical/Boxing.c" ); }
void EndBoxingMatch( SOLDIERTYPE * pLoser ) { NOT_PORTED( "EndBoxingMatch", "Tactical/Boxing.c" ); }
void SetBoxingState( INT8 bNewState ) { NOT_PORTED( "SetBoxingState", "Tactical/Boxing.c" ); }
UINT8 gubBoxerID[ NUM_BOXERS ] = { NOBODY, NOBODY, NOBODY };

// ---------------------------------------------------------------------------
// Tactical/Campaign.c

UINT8 CurrentPlayerProgressPercentage( void ) { return( 0 ); }
UINT8 HighestPlayerProgressPercentage( void ) { return( 0 ); }
void BuildStatChangeString( STR16 wString, STR16 wName, BOOLEAN fIncrease, INT16 sPtsChanged, UINT8 ubStat ) { NOT_PORTED( "BuildStatChangeString", "Tactical/Campaign.c" ); }
void HourlyProgressUpdate(void) { NOT_PORTED( "HourlyProgressUpdate", "Tactical/Campaign.c" ); }
void MERCMercWentUpALevelSendEmail( UINT8 ubMercMercIdValue ) { NOT_PORTED( "MERCMercWentUpALevelSendEmail", "Tactical/Campaign.c" ); }
void StatChange(SOLDIERTYPE *pSoldier, UINT8 ubStat, UINT16 usNumChances, UINT8 ubReason) { NOT_PORTED( "StatChange", "Tactical/Campaign.c" ); }
void HandleAnyStatChangesAfterAttack( void ) { NOT_PORTED( "HandleAnyStatChangesAfterAttack", "Tactical/Campaign.c" ); }

// ---------------------------------------------------------------------------
// Tactical/Civ Quotes.c

void HandleCivQuote( ) { NOT_PORTED( "HandleCivQuote", "Tactical/Civ Quotes.c" ); }
BOOLEAN gfSurrendered = FALSE;
void InitCivQuoteSystem( ) { NOT_PORTED( "InitCivQuoteSystem", "Tactical/Civ Quotes.c" ); }
INT8 GetCivType( SOLDIERTYPE *pCiv ) { NOT_PORTED( "GetCivType", "Tactical/Civ Quotes.c" ); return( 0 ); }
void StartCivQuote( SOLDIERTYPE *pCiv ) { NOT_PORTED( "StartCivQuote", "Tactical/Civ Quotes.c" ); }

// ---------------------------------------------------------------------------
// Tactical/Drugs And Alcohol.c

INT8 GetDrunkLevel( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "GetDrunkLevel", "Tactical/Drugs And Alcohol.c" ); return( 0 ); }
INT8 GetDrugEffect( SOLDIERTYPE *pSoldier, UINT8 ubDrugType ) { NOT_PORTED( "GetDrugEffect", "Tactical/Drugs And Alcohol.c" ); return( 0 ); }
void HandleAPEffectDueToDrugs( SOLDIERTYPE *pSoldier, UINT8 *pubPoints ) { NOT_PORTED( "HandleAPEffectDueToDrugs", "Tactical/Drugs And Alcohol.c" ); }
void HandleEndTurnDrugAdjustments( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "HandleEndTurnDrugAdjustments", "Tactical/Drugs And Alcohol.c" ); }

// ---------------------------------------------------------------------------
// Tactical/End Game.c

void HandleDoneLastEndGameQuote( ) { NOT_PORTED( "HandleDoneLastEndGameQuote", "Tactical/End Game.c" ); }
void HandleDoneLastKilledQueenQuote( ) { NOT_PORTED( "HandleDoneLastKilledQueenQuote", "Tactical/End Game.c" ); }
void BeginHandleDeidrannaDeath( SOLDIERTYPE *pKillerSoldier, INT16 sGridNo, INT8 bLevel ) { NOT_PORTED( "BeginHandleDeidrannaDeath", "Tactical/End Game.c" ); }
void BeginHandleQueenBitchDeath( SOLDIERTYPE *pKillerSoldier, INT16 sGridNo, INT8 bLevel ) { NOT_PORTED( "BeginHandleQueenBitchDeath", "Tactical/End Game.c" ); }

// ---------------------------------------------------------------------------
// Tactical/Enemy Soldier Save.c

BOOLEAN LoadEnemySoldiersFromTempFile() { NOT_PORTED( "LoadEnemySoldiersFromTempFile", "Tactical/Enemy Soldier Save.c" ); return( 0 ); }
BOOLEAN NewWayOfLoadingCiviliansFromTempFile() { NOT_PORTED( "NewWayOfLoadingCiviliansFromTempFile", "Tactical/Enemy Soldier Save.c" ); return( 0 ); }
BOOLEAN NewWayOfLoadingEnemySoldiersFromTempFile() { NOT_PORTED( "NewWayOfLoadingEnemySoldiersFromTempFile", "Tactical/Enemy Soldier Save.c" ); return( 0 ); }
BOOLEAN NewWayOfSavingEnemyAndCivliansToTempFile( INT16 sSectorX, INT16 sSectorY, INT8 bSectorZ, BOOLEAN fEnemy, BOOLEAN fValidateOnly ) { NOT_PORTED( "NewWayOfSavingEnemyAndCivliansToTempFile", "Tactical/Enemy Soldier Save.c" ); return( 0 ); }
BOOLEAN gfRestoringEnemySoldiersFromTempFile = FALSE;

// ---------------------------------------------------------------------------
// Tactical/GAP.C

UINT32 PlayJA2GapSample( CHAR8 *zSoundFile, UINT32 usRate, UINT32 ubVolume, UINT32 ubLoops, UINT32 uiPan, AudioGapList* pData )
{
	NOT_PORTED( "PlayJA2GapSample", "Tactical/GAP.C" );
	return( NO_SAMPLE );
}

void AudioGapListDone( AudioGapList *pGapList ) { NOT_PORTED( "AudioGapListDone", "Tactical/GAP.C" ); }
void PollAudioGap( UINT32 uiSampleNum, AudioGapList *pGapList ) { NOT_PORTED( "PollAudioGap", "Tactical/GAP.C" ); }

// ---------------------------------------------------------------------------
// Tactical/Handle Doors.c

UINT16 GetAnimStateForInteraction( SOLDIERTYPE *pSoldier, BOOLEAN fDoor, UINT16 usAnimState ) { NOT_PORTED( "GetAnimStateForInteraction", "Tactical/Handle Doors.c" ); return( 0 ); }
void InteractWithClosedDoor( SOLDIERTYPE *pSoldier, UINT8 ubHandleCode ) { NOT_PORTED( "InteractWithClosedDoor", "Tactical/Handle Doors.c" ); }
void HandleDoorChangeFromGridNo( SOLDIERTYPE *pSoldier, INT16 sGridNo, BOOLEAN fNoAnimations ) { NOT_PORTED( "HandleDoorChangeFromGridNo", "Tactical/Handle Doors.c" ); }

// ---------------------------------------------------------------------------
// Tactical/Handle Items.c

void ToggleItemGlow( BOOLEAN fOn ) { }
OBJECTTYPE* AddItemToPool( INT16 sGridNo, OBJECTTYPE *pObject, INT8 bVisible, UINT8 ubLevel, UINT16 usFlags, INT8 bRenderZHeightAboveLevel ) { NOT_PORTED( "AddItemToPool", "Tactical/Handle Items.c" ); return( NULL ); }
BOOLEAN GetItemPool( UINT16 usMapPos, ITEM_POOL **ppItemPool, UINT8 ubLevel ) { NOT_PORTED( "GetItemPool", "Tactical/Handle Items.c" ); return( 0 ); }
void HandleSoldierThrowItem( SOLDIERTYPE *pSoldier, INT16 sGridNo ) { NOT_PORTED( "HandleSoldierThrowItem", "Tactical/Handle Items.c" ); }
BOOLEAN ItemTypeExistsAtLocation( INT16 sGridNo, UINT16 usItem, UINT8 ubLevel, INT32 * piItemIndex ) { NOT_PORTED( "ItemTypeExistsAtLocation", "Tactical/Handle Items.c" ); return( 0 ); }
void NotifySoldiersToLookforItems( ) { NOT_PORTED( "NotifySoldiersToLookforItems", "Tactical/Handle Items.c" ); }
INT16 FindNearestAvailableGridNoForItem( INT16 sSweetGridNo, INT8 ubRadius ) { NOT_PORTED( "FindNearestAvailableGridNoForItem", "Tactical/Handle Items.c" ); return( 0 ); }
SOLDIERTYPE *		gpBoobyTrapSoldier;
INT16						gsBoobyTrapGridNo;
INT32 HandleItem( SOLDIERTYPE *pSoldier, UINT16 usGridNo, INT8 bLevel, UINT16 usHandItem, BOOLEAN fFromUI ) { NOT_PORTED( "HandleItem", "Tactical/Handle Items.c" ); return( 0 ); }
void MineSpottedDialogueCallBack( void ) { NOT_PORTED( "MineSpottedDialogueCallBack", "Tactical/Handle Items.c" ); }
BOOLEAN NearbyGroundSeemsWrong( SOLDIERTYPE * pSoldier, INT16 sGridNo, BOOLEAN fCheckAroundGridno, INT16 * psProblemGridNo ) { NOT_PORTED( "NearbyGroundSeemsWrong", "Tactical/Handle Items.c" ); return( 0 ); }
BOOLEAN RemoveItemFromPool( INT16 sGridNo, INT32 iItemIndex, UINT8 ubLevel ) { NOT_PORTED( "RemoveItemFromPool", "Tactical/Handle Items.c" ); return( 0 ); }
void SoldierPickupItem( SOLDIERTYPE *pSoldier, INT32 iItemIndex, INT16 sGridNo, INT8 bZLevel ) { NOT_PORTED( "SoldierPickupItem", "Tactical/Handle Items.c" ); }
BOOLEAN ItemPoolOKForDisplay( ITEM_POOL *pItemPool, INT8 bZLevel ) { NOT_PORTED( "ItemPoolOKForDisplay", "Tactical/Handle Items.c" ); return( 0 ); }
BOOLEAN SoldierDropItem( SOLDIERTYPE * pSoldier, OBJECTTYPE * pObj ) { NOT_PORTED( "SoldierDropItem", "Tactical/Handle Items.c" ); return( 0 ); }
void SoldierGetItemFromWorld( SOLDIERTYPE *pSoldier, INT32 iItemIndex, INT16 sGridNo, INT8 bZLevel, BOOLEAN *pfSelectionList ) { NOT_PORTED( "SoldierGetItemFromWorld", "Tactical/Handle Items.c" ); }
void SoldierGiveItem( SOLDIERTYPE *pSoldier, SOLDIERTYPE *pTargetSoldier, OBJECTTYPE *pObject, INT8 bInvPos ) { NOT_PORTED( "SoldierGiveItem", "Tactical/Handle Items.c" ); }
void HandleSoldierDropBomb( SOLDIERTYPE *pSoldier, INT16 sGridNo ) { NOT_PORTED( "HandleSoldierDropBomb", "Tactical/Handle Items.c" ); }
void HandleSoldierPickupItem( SOLDIERTYPE *pSoldier, INT32 iItemIndex, INT16 sGridNo, INT8 bZLevel ) { NOT_PORTED( "HandleSoldierPickupItem", "Tactical/Handle Items.c" ); }
void HandleSoldierUseRemote( SOLDIERTYPE *pSoldier, INT16 sGridNo ) { NOT_PORTED( "HandleSoldierUseRemote", "Tactical/Handle Items.c" ); }
void SoldierHandleDropItem( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "SoldierHandleDropItem", "Tactical/Handle Items.c" ); }
BOOLEAN VerifyGiveItem( SOLDIERTYPE *pSoldier, SOLDIERTYPE **ppTargetSoldier ) { NOT_PORTED( "VerifyGiveItem", "Tactical/Handle Items.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// Tactical/Handle UI Plan.c

void EndUIPlan( ) { NOT_PORTED( "EndUIPlan", "Tactical/Handle UI Plan.c" ); }
BOOLEAN InUIPlanMode( ) { NOT_PORTED( "InUIPlanMode", "Tactical/Handle UI Plan.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// Tactical/Handle UI.c

MOUSE_REGION gDisableRegion;
MOUSE_REGION gUserTurnRegion;
void SetUIKeyboardHook( UIKEYBOARD_HOOK KeyboardHookFnc ) { NOT_PORTED( "SetUIKeyboardHook", "Tactical/Handle UI.c" ); }
void HandleTacticalUILoseCursorFromOtherScreen( ) { }
UINT32 HandleTacticalUI( void ) { NOT_PORTED( "HandleTacticalUI", "Tactical/Handle UI.c" ); return( 0 ); }
void ChangeInterfaceLevel( INT16 sLevel ) { NOT_PORTED( "ChangeInterfaceLevel", "Tactical/Handle UI.c" ); }
void ResetMultiSelection( ) { NOT_PORTED( "ResetMultiSelection", "Tactical/Handle UI.c" ); }
void UnSetUIBusy( UINT8 ubID ) { NOT_PORTED( "UnSetUIBusy", "Tactical/Handle UI.c" ); }
BOOLEAN IsValidTalkableNPCFromMouse( UINT8 *pubSoldierID , BOOLEAN fGive, BOOLEAN fAllowMercs, BOOLEAN fCheckCollapsed ) { NOT_PORTED( "IsValidTalkableNPCFromMouse", "Tactical/Handle UI.c" ); return( 0 ); }
BOOLEAN SelectedGuyInBusyAnimation( ) { NOT_PORTED( "SelectedGuyInBusyAnimation", "Tactical/Handle UI.c" ); return( 0 ); }
void SetUIBusy( UINT8 ubID ) { NOT_PORTED( "SetUIBusy", "Tactical/Handle UI.c" ); }
BOOLEAN UIHandleOnMerc( BOOLEAN fMovementMode ) { NOT_PORTED( "UIHandleOnMerc", "Tactical/Handle UI.c" ); return( 0 ); }
void EndMenuEvent( UINT32 uiEvent ) { NOT_PORTED( "EndMenuEvent", "Tactical/Handle UI.c" ); }
BOOLEAN	gfIgnoreOnSelectedGuy = FALSE;
BOOLEAN				gfUserTurnRegionActive = FALSE;
UINT32 UIHandleEndTurn( UI_EVENT *pUIEvent ) { NOT_PORTED( "UIHandleEndTurn", "Tactical/Handle UI.c" ); return( 0 ); }
BOOLEAN IsValidTalkableNPC( UINT8 ubSoldierID, BOOLEAN fGive , BOOLEAN fAllowMercs, BOOLEAN fCheckCollapsed ) { NOT_PORTED( "IsValidTalkableNPC", "Tactical/Handle UI.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// Tactical/Interface Control.c

void ResetInterface( ) { NOT_PORTED( "ResetInterface", "Tactical/Interface Control.c" ); }
BOOLEAN		gfRerenderInterfaceFromHelpText = FALSE;
void ResetInterfaceAndUI( ) { NOT_PORTED( "ResetInterfaceAndUI", "Tactical/Interface Control.c" ); }
void EraseInterfaceMenus( BOOLEAN fIgnoreUIUnLock ) { NOT_PORTED( "EraseInterfaceMenus", "Tactical/Interface Control.c" ); }
BOOLEAN AreWeInAUIMenu( ) { NOT_PORTED( "AreWeInAUIMenu", "Tactical/Interface Control.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// Tactical/Interface Cursors.c

BOOLEAN HideUICursor( ) { NOT_PORTED( "HideUICursor", "Tactical/Interface Cursors.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// Tactical/Interface Dialogue.c

void DeleteTalkingMenu( ) { NOT_PORTED( "DeleteTalkingMenu", "Tactical/Interface Dialogue.c" ); }
void HandleNPCClosePanel( ) { NOT_PORTED( "HandleNPCClosePanel", "Tactical/Interface Dialogue.c" ); }
void HandleNPCDoAction( UINT8 ubTargetNPC, UINT16 usActionCode, UINT8 ubQuoteNum ) { NOT_PORTED( "HandleNPCDoAction", "Tactical/Interface Dialogue.c" ); }
void HandleNPCGotoGridNo( UINT8 ubTargetNPC, UINT16 usGridNo, UINT8 ubQuoteNum ) { NOT_PORTED( "HandleNPCGotoGridNo", "Tactical/Interface Dialogue.c" ); }
void HandleNPCItemGiven( UINT8 ubNPC, OBJECTTYPE *pObject, INT8 bInvPos ) { NOT_PORTED( "HandleNPCItemGiven", "Tactical/Interface Dialogue.c" ); }
void HandleNPCTriggerNPC( UINT8 ubTargetNPC, UINT8 ubTargetRecord, BOOLEAN fShowDialogueMenu, UINT8 ubTargetApproach ) { NOT_PORTED( "HandleNPCTriggerNPC", "Tactical/Interface Dialogue.c" ); }
void HandlePendingInitConv( ) { NOT_PORTED( "HandlePendingInitConv", "Tactical/Interface Dialogue.c" ); }
BOOLEAN InitiateConversation( SOLDIERTYPE *pDestSoldier, SOLDIERTYPE *pSrcSoldier, INT8 bApproach, UINT32 uiApproachData ) { NOT_PORTED( "InitiateConversation", "Tactical/Interface Dialogue.c" ); return( 0 ); }
BOOLEAN ProfileCurrentlyTalkingInDialoguePanel( UINT8 ubProfile ) { NOT_PORTED( "ProfileCurrentlyTalkingInDialoguePanel", "Tactical/Interface Dialogue.c" ); return( 0 ); }
INT8	gbHospitalPriceModifier;
BOOLEAN							gfWaitingForTriggerTimer;
INT32 giHospitalRefund;
INT32 giHospitalTempBalance;
SOLDIERTYPE					*gpDestSoldier  = NULL;
SOLDIERTYPE					*gpSrcSoldier  = NULL;
UINT8								gubSrcSoldierProfile;
INT32								iInterfaceDialogueBox = -1;
UINT32 CalcPatientMedicalCost( SOLDIERTYPE * pSoldier ) { NOT_PORTED( "CalcPatientMedicalCost", "Tactical/Interface Dialogue.c" ); return( 0 ); }
void HandleFactForNPCUnescorted( UINT8 ubNPC ) { NOT_PORTED( "HandleFactForNPCUnescorted", "Tactical/Interface Dialogue.c" ); }

// ---------------------------------------------------------------------------
// Tactical/Interface Items.c

INT8						gbInvalidPlacementSlot[ NUM_INV_SLOTS ];

// ---------------------------------------------------------------------------
// Tactical/Interface Panels.c

BOOLEAN									gfSMDisableForItems = FALSE;
SOLDIERTYPE			*gpSMCurrentMerc = NULL;
UINT16					gusSMCurrentMerc = 0;
void HandlePanelFaceAnimations( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "HandlePanelFaceAnimations", "Tactical/Interface Panels.c" ); }
void ShowRadioLocator( UINT8 ubID, UINT8 ubLocatorSpeed ) { NOT_PORTED( "ShowRadioLocator", "Tactical/Interface Panels.c" ); }
void UpdateForContOverPortrait( SOLDIERTYPE *pSoldier, BOOLEAN fOn ) { NOT_PORTED( "UpdateForContOverPortrait", "Tactical/Interface Panels.c" ); }
void CheckForDisabledForGiveItem( ) { NOT_PORTED( "CheckForDisabledForGiveItem", "Tactical/Interface Panels.c" ); }
void DisableTacticalTeamPanelButtons( BOOLEAN fDisable ) { NOT_PORTED( "DisableTacticalTeamPanelButtons", "Tactical/Interface Panels.c" ); }
void EnableSMPanelButtons( BOOLEAN fEnable , BOOLEAN fFromItemPickup ) { NOT_PORTED( "EnableSMPanelButtons", "Tactical/Interface Panels.c" ); }
BOOLEAN									gfAddingMoneyToMercFromPlayersAccount=FALSE;
MOUSE_REGION		gSM_SELMERCMoneyRegion;
UINT8		gubSelectSMPanelToMerc   = NOBODY;
void HelpTextDoneCallback( void ) { NOT_PORTED( "HelpTextDoneCallback", "Tactical/Interface Panels.c" ); }
void KeyRingSlotInvClickCallback( MOUSE_REGION * pRegion, INT32 iReason ) { NOT_PORTED( "KeyRingSlotInvClickCallback", "Tactical/Interface Panels.c" ); }
void ReEvaluateDisabledINVPanelButtons( ) { NOT_PORTED( "ReEvaluateDisabledINVPanelButtons", "Tactical/Interface Panels.c" ); }
void ReevaluateItemHatches( SOLDIERTYPE *pSoldier, BOOLEAN fAllValid ) { NOT_PORTED( "ReevaluateItemHatches", "Tactical/Interface Panels.c" ); }
BOOLEAN CreateSMPanelButtons( ) { NOT_PORTED( "CreateSMPanelButtons", "Tactical/Interface Panels.c" ); return( 0 ); }
BOOLEAN CreateTEAMPanelButtons( ) { NOT_PORTED( "CreateTEAMPanelButtons", "Tactical/Interface Panels.c" ); return( 0 ); }
UINT16 GetSMPanelCurrentMerc( ) { NOT_PORTED( "GetSMPanelCurrentMerc", "Tactical/Interface Panels.c" ); return( 0 ); }
BOOLEAN InitializeSMPanel( ) { NOT_PORTED( "InitializeSMPanel", "Tactical/Interface Panels.c" ); return( 0 ); }
BOOLEAN InitializeTEAMPanel( ) { NOT_PORTED( "InitializeTEAMPanel", "Tactical/Interface Panels.c" ); return( 0 ); }
BOOLEAN InitTEAMSlots( ) { NOT_PORTED( "InitTEAMSlots", "Tactical/Interface Panels.c" ); return( 0 ); }
void RemoveSMPanelButtons( ) { NOT_PORTED( "RemoveSMPanelButtons", "Tactical/Interface Panels.c" ); }
void RemoveTEAMPanelButtons( ) { NOT_PORTED( "RemoveTEAMPanelButtons", "Tactical/Interface Panels.c" ); }
void SetTEAMPanelCurrentMerc( UINT8 ubNewID ) { NOT_PORTED( "SetTEAMPanelCurrentMerc", "Tactical/Interface Panels.c" ); }
BOOLEAN ShutdownSMPanel( ) { NOT_PORTED( "ShutdownSMPanel", "Tactical/Interface Panels.c" ); return( 0 ); }
BOOLEAN ShutdownTEAMPanel( ) { NOT_PORTED( "ShutdownTEAMPanel", "Tactical/Interface Panels.c" ); return( 0 ); }
void RemoveAllPlayersFromSlot( ) { NOT_PORTED( "RemoveAllPlayersFromSlot", "Tactical/Interface Panels.c" ); }
void CheckForAndAddMercToTeamPanel( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "CheckForAndAddMercToTeamPanel", "Tactical/Interface Panels.c" ); }
BOOLEAN RemovePlayerFromTeamSlotGivenMercID( UINT8 ubMercID ) { NOT_PORTED( "RemovePlayerFromTeamSlotGivenMercID", "Tactical/Interface Panels.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// Tactical/Interface Utils.c

void DrawBreathUIBarEx( SOLDIERTYPE *pSoldier, INT16 sXPos, INT16 sYPos, INT16 sWidth, INT16 sHeight, BOOLEAN fErase, UINT32 uiBuffer ) { NOT_PORTED( "DrawBreathUIBarEx", "Tactical/Interface Utils.c" ); }
void DrawLifeUIBarEx( SOLDIERTYPE *pSoldier, INT16 sXPos, INT16 sYPos, INT16 sWidth, INT16 sHeight, BOOLEAN fErase, UINT32 uiBuffer ) { NOT_PORTED( "DrawLifeUIBarEx", "Tactical/Interface Utils.c" ); }
void DrawMoraleUIBarEx( SOLDIERTYPE *pSoldier, INT16 sXPos, INT16 sYPos, INT16 sWidth, INT16 sHeight, BOOLEAN fErase, UINT32 uiBuffer ) { NOT_PORTED( "DrawMoraleUIBarEx", "Tactical/Interface Utils.c" ); }
BOOLEAN LoadCarPortraitValues( void ) { NOT_PORTED( "LoadCarPortraitValues", "Tactical/Interface Utils.c" ); return( 0 ); }
void UnLoadCarPortraits( void ) { NOT_PORTED( "UnLoadCarPortraits", "Tactical/Interface Utils.c" ); }
void DrawItemUIBarEx( OBJECTTYPE *pObject, UINT8 ubStatus, INT16 sXPos, INT16 sYPos, INT16 sWidth, INT16 sHeight, INT16 sColor1, INT16 sColor2, BOOLEAN fErase, UINT32 uiBuffer ) { NOT_PORTED( "DrawItemUIBarEx", "Tactical/Interface Utils.c" ); }

// ---------------------------------------------------------------------------
// Tactical/Interface.c

UINT32					guiCOMPANELB;

// ---------------------------------------------------------------------------
// Tactical/Inventory Choosing.c

void InitArmyGunTypes(void) { NOT_PORTED( "InitArmyGunTypes", "Tactical/Inventory Choosing.c" ); }
void AssignCreatureInventory( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "AssignCreatureInventory", "Tactical/Inventory Choosing.c" ); }
void GenerateRandomEquipment( SOLDIERCREATE_STRUCT *pp, INT8 bSoldierClass, INT8 bEquipmentRating ) { NOT_PORTED( "GenerateRandomEquipment", "Tactical/Inventory Choosing.c" ); }
void ReplaceExtendedGuns( SOLDIERCREATE_STRUCT *pp, INT8 bSoldierClass ) { NOT_PORTED( "ReplaceExtendedGuns", "Tactical/Inventory Choosing.c" ); }

// ---------------------------------------------------------------------------
// Tactical/Keys.c

KEY KeyTable[NUM_KEYS] =
{
	// Item #			Flags		Sector, Date Found
	//							
	{KEY_1,				0,			0,			0},
	{KEY_2,				0,			0,			0},
	{KEY_3,				0,			0,			0},
	{KEY_4,				0,			0,			0},
	{KEY_5,				0,			0,			0},
	{KEY_6,				0,			0,			0},
	{KEY_7,				0,			0,			0},
	{KEY_8,				0,			0,			0},
	{KEY_9,				0,			0,			0},
	{KEY_10,			0,			0,			0},

	{KEY_11,			0,			0,			0},
	{KEY_12,			0,			0,			0},
	{KEY_13,			0,			0,			0},
	{KEY_14,			0,			0,			0},
	{KEY_15,			0,			0,			0},
	{KEY_16,			0,			0,			0},
	{KEY_17,			0,			0,			0},
	{KEY_18,			0,			0,			0},
	{KEY_19,			0,			0,			0},
	{KEY_20,			0,			0,			0},

	{KEY_21,			0,			0,			0},
	{KEY_22,			0,			0,			0},
	{KEY_23,			0,			0,			0},
	{KEY_24,			0,			0,			0},
	{KEY_25,			0,			0,			0},
	{KEY_26,			0,			0,			0},
	{KEY_27,			0,			0,			0},
	{KEY_28,			0,			0,			0},
	{KEY_29,			0,			0,			0},
	{KEY_30,			0,			0,			0},

	{KEY_31,			0,			0,			0},
	{KEY_32,			0,			0,			0}

};

LOCK LockTable[NUM_LOCKS] = { 0 };
void DropKeysInKeyRing( SOLDIERTYPE *pSoldier, INT16 sGridNo, INT8 bLevel, INT8 bVisible, BOOLEAN fAddToDropList, INT32 iDropListSlot, BOOLEAN fUseUnLoaded ) { NOT_PORTED( "DropKeysInKeyRing", "Tactical/Keys.c" ); }
BOOLEAN LoadDoorStatusArrayFromDoorStatusTempFile() { NOT_PORTED( "LoadDoorStatusArrayFromDoorStatusTempFile", "Tactical/Keys.c" ); return( 0 ); }
BOOLEAN LoadDoorTableFromDoorTableTempFile( ) { NOT_PORTED( "LoadDoorTableFromDoorTableTempFile", "Tactical/Keys.c" ); return( 0 ); }
BOOLEAN SaveDoorStatusArrayToDoorStatusTempFile( INT16 sSectorX, INT16 sSectorY, INT8 bSectorZ ) { NOT_PORTED( "SaveDoorStatusArrayToDoorStatusTempFile", "Tactical/Keys.c" ); return( 0 ); }
BOOLEAN SaveDoorTableToDoorTableTempFile( INT16 sSectorX, INT16 sSectorY, INT8 bSectorZ ) { NOT_PORTED( "SaveDoorTableToDoorTableTempFile", "Tactical/Keys.c" ); return( 0 ); }
BOOLEAN KeyExistsInKeyRing( SOLDIERTYPE *pSoldier, UINT8 ubKeyID, UINT8 * pubPos ) { NOT_PORTED( "KeyExistsInKeyRing", "Tactical/Keys.c" ); return( 0 ); }
BOOLEAN SoldierHasKey( SOLDIERTYPE *pSoldier, UINT8 ubKeyID ) { NOT_PORTED( "SoldierHasKey", "Tactical/Keys.c" ); return( 0 ); }
void ExamineDoorsOnEnteringSector( ) { NOT_PORTED( "ExamineDoorsOnEnteringSector", "Tactical/Keys.c" ); }
void UpdateDoorGraphicsFromStatus( BOOLEAN fUsePerceivedStatus, BOOLEAN fDirty ) { NOT_PORTED( "UpdateDoorGraphicsFromStatus", "Tactical/Keys.c" ); }
DOOR_STATUS * GetDoorStatus( INT16 sGridNo ) { NOT_PORTED( "GetDoorStatus", "Tactical/Keys.c" ); return( NULL ); }
BOOLEAN ModifyDoorStatus( INT16 sGridNo, BOOLEAN fOpen, BOOLEAN fPerceivedOpen ) { NOT_PORTED( "ModifyDoorStatus", "Tactical/Keys.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// Tactical/LOS.c

BOOLEAN CalculateSoldierZPos( SOLDIERTYPE * pSoldier, UINT8 ubPosType, FLOAT * pdZPos ) { NOT_PORTED( "CalculateSoldierZPos", "Tactical/LOS.c" ); return( 0 ); }
INT8 FireBulletGivenTarget( SOLDIERTYPE * pFirer, FLOAT dEndX, FLOAT dEndY, FLOAT dEndZ, UINT16 usHandItem, INT16 sHitBy, BOOLEAN fBuckshot, BOOLEAN fFake ) { NOT_PORTED( "FireBulletGivenTarget", "Tactical/LOS.c" ); return( 0 ); }
INT32 SoldierTo3DLocationLineOfSightTest( SOLDIERTYPE * pStartSoldier, INT16 sGridNo, INT8 bLevel, INT8 bCubeLevel, UINT8 ubTileSightLimit, INT8 bAware ) { NOT_PORTED( "SoldierTo3DLocationLineOfSightTest", "Tactical/LOS.c" ); return( 0 ); }
INT32 SoldierToBodyPartLineOfSightTest( SOLDIERTYPE * pStartSoldier, INT16 sGridNo, INT8 bLevel, UINT8 ubAimLocation, UINT8 ubTileSightLimit, INT8 bAware ) { NOT_PORTED( "SoldierToBodyPartLineOfSightTest", "Tactical/LOS.c" ); return( 0 ); }
UINT8 SoldierToSoldierBodyPartChanceToGetThrough( SOLDIERTYPE * pStartSoldier, SOLDIERTYPE * pEndSoldier, UINT8 ubAimLocation ) { NOT_PORTED( "SoldierToSoldierBodyPartChanceToGetThrough", "Tactical/LOS.c" ); return( 0 ); }
INT32 SoldierToSoldierLineOfSightTest( SOLDIERTYPE * pStartSoldier, SOLDIERTYPE * pEndSoldier, UINT8 ubTileSightLimit, INT8 bAware ) { NOT_PORTED( "SoldierToSoldierLineOfSightTest", "Tactical/LOS.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// Tactical/Map Information.c

BOOLEAN gfWorldLoaded = FALSE;
MAPCREATE_STRUCT gMapInformation;

// ---------------------------------------------------------------------------
// Tactical/Merc Entering.c

void ResetHeliSeats( ) { NOT_PORTED( "ResetHeliSeats", "Tactical/Merc Entering.c" ); }
BOOLEAN		gfFirstHeliRun;
void AddMercToHeli( UINT8 ubID ) { NOT_PORTED( "AddMercToHeli", "Tactical/Merc Entering.c" ); }

// ---------------------------------------------------------------------------
// Tactical/Militia Control.c

void PrepareMilitiaForTactical() { NOT_PORTED( "PrepareMilitiaForTactical", "Tactical/Militia Control.c" ); }
void ResetMilitia() { NOT_PORTED( "ResetMilitia", "Tactical/Militia Control.c" ); }

// ---------------------------------------------------------------------------
// Tactical/Morale.c

void DecayTacticalMoraleModifiers( void ) { NOT_PORTED( "DecayTacticalMoraleModifiers", "Tactical/Morale.c" ); }
INT8 GetMoraleModifier( SOLDIERTYPE * pSoldier ) { NOT_PORTED( "GetMoraleModifier", "Tactical/Morale.c" ); return( 0 ); }
void HourlyMoraleUpdate( void ) { NOT_PORTED( "HourlyMoraleUpdate", "Tactical/Morale.c" ); }
void HandleMoraleEvent( SOLDIERTYPE *pSoldier, INT8 bMoraleEvent, INT16 sMapX, INT16 sMapY, INT8 bMapZ ) { NOT_PORTED( "HandleMoraleEvent", "Tactical/Morale.c" ); }

// ---------------------------------------------------------------------------
// Tactical/PATHAI.C

INT32 FindBestPath(SOLDIERTYPE *s , INT16 sDestination, INT8 ubLevel, INT16 usMovementMode, INT8 bCopy, UINT8 fFlags ) { NOT_PORTED( "FindBestPath", "Tactical/PATHAI.C" ); return( 0 ); }
void GlobalItemsReachableTest( INT16 sStartGridNo1, INT16 sStartGridNo2 ) { NOT_PORTED( "GlobalItemsReachableTest", "Tactical/PATHAI.C" ); }
UINT8 DoorTravelCost( SOLDIERTYPE * pSoldier, INT32 iGridNo, UINT8 ubMovementCost, BOOLEAN fReturnPerceivedValue, INT32 * piDoorGridNo ) { NOT_PORTED( "DoorTravelCost", "Tactical/PATHAI.C" ); return( 0 ); }
BOOLEAN gfEstimatePath = FALSE;
BOOLEAN gfPlotPathToExitGrid = FALSE;
UINT8 gubNPCAPBudget = 0;
UINT8 gubNPCDistLimit = 0;
UINT32 guiPathingData[256];
UINT8 InternalDoorTravelCost( SOLDIERTYPE * pSoldier, INT32 iGridNo, UINT8 ubMovementCost, BOOLEAN fReturnPerceivedValue, INT32 * piDoorGridNo, BOOLEAN fReturnDoorCost ) { NOT_PORTED( "InternalDoorTravelCost", "Tactical/PATHAI.C" ); return( 0 ); }
INT16 PlotPath( SOLDIERTYPE *pSold, INT16 sDestGridno, INT8 bCopyRoute, INT8 bPlot, INT8 bStayOn, UINT16 usMovementMode, INT8 bStealth, INT8 bReverse , INT16 sAPBudget) { NOT_PORTED( "PlotPath", "Tactical/PATHAI.C" ); return( 0 ); }
void ShutDownPathAI( void ) { NOT_PORTED( "ShutDownPathAI", "Tactical/PATHAI.C" ); }
void ErasePath(char bEraseOldOne) { NOT_PORTED( "ErasePath", "Tactical/PATHAI.C" ); }
BOOLEAN	gfPathAroundObstacles = TRUE;

// ---------------------------------------------------------------------------
// Tactical/Points.c

UINT8 CalcTotalAPsToAttack( SOLDIERTYPE *pSoldier, INT16 sGridNo, UINT8 ubAddTurningCost, INT8 bAimTime ) { NOT_PORTED( "CalcTotalAPsToAttack", "Tactical/Points.c" ); return( 0 ); }
void DeductAmmo( SOLDIERTYPE *pSoldier, INT8 bInvPos ) { NOT_PORTED( "DeductAmmo", "Tactical/Points.c" ); }
void DeductPoints( SOLDIERTYPE *pSoldier, INT16 sAPCost, INT16 sBPCost ) { NOT_PORTED( "DeductPoints", "Tactical/Points.c" ); }
BOOLEAN EnoughAmmo( SOLDIERTYPE *pSoldier, BOOLEAN fDisplay, INT8 bInvPos ) { NOT_PORTED( "EnoughAmmo", "Tactical/Points.c" ); return( 0 ); }
BOOLEAN EnoughPoints( SOLDIERTYPE *pSoldier, INT16 sAPCost, INT16 sBPCost, BOOLEAN fDisplayMsg ) { NOT_PORTED( "EnoughPoints", "Tactical/Points.c" ); return( 0 ); }
INT8 GetAPsToReloadGunWithAmmo( OBJECTTYPE * pGun, OBJECTTYPE * pAmmo ) { NOT_PORTED( "GetAPsToReloadGunWithAmmo", "Tactical/Points.c" ); return( 0 ); }
UINT8 MinAPsToAttack(SOLDIERTYPE *pSoldier, INT16 sGridno, UINT8 ubAddTurningCost) { NOT_PORTED( "MinAPsToAttack", "Tactical/Points.c" ); return( 0 ); }
INT16 MinAPsToThrow( SOLDIERTYPE *pSoldier, INT16 sGridNo, UINT8 ubAddTurningCost ) { NOT_PORTED( "MinAPsToThrow", "Tactical/Points.c" ); return( 0 ); }
INT16 ActionPointCost( SOLDIERTYPE *pSoldier, INT16 sGridNo, INT8 bDir, UINT16 usMovementMode ) { NOT_PORTED( "ActionPointCost", "Tactical/Points.c" ); return( 0 ); }
INT16 TerrainBreathPoints(SOLDIERTYPE * pSoldier, INT16 sGridno,INT8 bDir, UINT16 usMovementMode) { NOT_PORTED( "TerrainBreathPoints", "Tactical/Points.c" ); return( 0 ); }
UINT8 BaseAPsToShootOrStab( INT8 bAPs, INT8 bAimSkill, OBJECTTYPE * pObj ) { NOT_PORTED( "BaseAPsToShootOrStab", "Tactical/Points.c" ); return( 0 ); }
UINT8 CalcAPsToBurst( INT8 bBaseActionPoints, OBJECTTYPE * pObj ) { NOT_PORTED( "CalcAPsToBurst", "Tactical/Points.c" ); return( 0 ); }
UINT16 GetAPsToGiveItem( SOLDIERTYPE *pSoldier, UINT16 usMapPos ) { NOT_PORTED( "GetAPsToGiveItem", "Tactical/Points.c" ); return( 0 ); }
UINT16 GetAPsToReloadRobot( SOLDIERTYPE *pSoldier, SOLDIERTYPE *pRobot ) { NOT_PORTED( "GetAPsToReloadRobot", "Tactical/Points.c" ); return( 0 ); }
INT8 GetAPsToClimbRoof( SOLDIERTYPE *pSoldier, BOOLEAN fClimbDown ) { NOT_PORTED( "GetAPsToClimbRoof", "Tactical/Points.c" ); return( 0 ); }
INT16 GetAPsToReadyWeapon( SOLDIERTYPE *pSoldier, UINT16 usAnimState ) { NOT_PORTED( "GetAPsToReadyWeapon", "Tactical/Points.c" ); return( 0 ); }
INT8 PtsToMoveDirection(SOLDIERTYPE *pSoldier, INT8 bDirection ) { NOT_PORTED( "PtsToMoveDirection", "Tactical/Points.c" ); return( 0 ); }
void UnusedAPsToBreath(SOLDIERTYPE *pSold) { NOT_PORTED( "UnusedAPsToBreath", "Tactical/Points.c" ); }

// ---------------------------------------------------------------------------
// Tactical/QARRAY.C

BOOLEAN QuoteExp_GenderCode[75] =
{
// this is for quote 58 (0=male, 1=female, 2=either)
/* 0	Barry  	*/      0,
/* 1	Blood  	*/      2,
/* 2	Lynx	*/      0,
/* 3	Grizzly	*/      2,
/* 4	Vicki  	*/      2,
/* 5	Trevor	*/      2,
/* 6	Grunty	*/      2,
/* 7	Ivan	*/      2,
/* 8	Steroid	*/      0,
/* 9	Igor	*/      2,
/* 10	Shadow	*/      0,
/* 11	Red	*/      1,
/* 12	Reaper	*/      0,
/* 13	Fidel	*/      2,
/* 14	Fox	*/      0,
/* 15	Sidney	*/      0,
/* 16	Gus	*/	1,	
/* 17	Buns	*/      2,
/* 18	Ice	*/      0,
/* 19	Spider	*/      1,
/* 20	Cliff	*/      0,
/* 21	Bull	*/      2,
/* 22	Hitman	*/      2,
/* 23	Buzz	*/      0,
/* 24	Raider	*/      2,
/* 25	Raven	*/      2,
/* 26	Static	*/      2,
/* 27	Len	*/      2,
/* 28	Danny	*/      0,
/* 29	Magic	*/      2,
/* 30	Stephan	*/      0,
/* 31	Scully	*/      2,
/* 32	Malice	*/      2,
/* 33	Dr. Q	*/      0,
/* 34	Nails	*/      2,
/* 35	Thor	*/      2,
/* 36	Scope	*/      2,
/* 37	Wolf	*/      2,
/* 38	MD	*/      2,
/* 39	Meltdown*/      2,
/* 40	Biff	*/      2,
/* 41	Haywire	*/      0,
/* 42	Gasket	*/      2,
/* 43	Razor	*/      0,
/* 44	Flo	*/      2,
/* 45	Gumpy	*/      0,
/* 46	Larryok	*/      1,
/* 47	Larryold*/      2,
/* 48	Cougar	*/      2,
/* 49	Numb	*/      0,
/* 50	Bubba	*/      1,
/* 51	PGmale1	*/      0,
/* 52	PGmale2	*/      2,
/* 53	PGmale3	*/      2,
/* 54	PGLady1	*/      0,
/* 55	PGLady2	*/      1,
/* 56	PGLady3	*/      2,

/* 57	Miguel	*/	0,	// these RPC's don't have quotes written yet
/* 58	Carlos	*/      0,	// so this data is temporary.
/* 59	Ira	*/      0,
/* 60	Dimitri	*/      0,
/* 61	Devin	*/      0,
/* 62	Rat	*/      0,
/* 63	Madlab	*/      0,
/* 64	Slay	*/      0,
/* 65	Nanchuk	*/      0,
/* 66	Dynamo	*/      0,
/* 67	Prisoner*/      0,
/* 68	Iggy	*/      0,
/* 69	Doctor	*/      0,
/* 70	MTI	*/      0,
/* 71	RPC71	*/      0,
/* 72	Junkson	*/      0,
/* 73	RPC73	*/      0,
/* 74	RPC74	*/      0
};

// ---------------------------------------------------------------------------
// Tactical/Rotting Corpses.c

INT32 AddRottingCorpse( ROTTING_CORPSE_DEFINITION *pCorpseDef ) { NOT_PORTED( "AddRottingCorpse", "Tactical/Rotting Corpses.c" ); return( 0 ); }
INT16 FindNearestAvailableGridNoForCorpse( ROTTING_CORPSE_DEFINITION *pDef, INT8 ubRadius ) { NOT_PORTED( "FindNearestAvailableGridNoForCorpse", "Tactical/Rotting Corpses.c" ); return( 0 ); }
INT32						giNumRottingCorpse = 0;
ROTTING_CORPSE	gRottingCorpse[ MAX_ROTTING_CORPSES ];
void HandleRottingCorpses( ) { NOT_PORTED( "HandleRottingCorpses", "Tactical/Rotting Corpses.c" ); }
void ReduceAmmoDroppedByNonPlayerSoldiers( SOLDIERTYPE *pSoldier, INT32 iInvSlot ) { NOT_PORTED( "ReduceAmmoDroppedByNonPlayerSoldiers", "Tactical/Rotting Corpses.c" ); }
void RemoveCorpses( ) { NOT_PORTED( "RemoveCorpses", "Tactical/Rotting Corpses.c" ); }
void HandleCrowFlyAway( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "HandleCrowFlyAway", "Tactical/Rotting Corpses.c" ); }
ROTTING_CORPSE * GetCorpseAtGridNo( INT16 sGridNo, INT8 bLevel ) { NOT_PORTED( "GetCorpseAtGridNo", "Tactical/Rotting Corpses.c" ); return( NULL ); }
void HandleCrowLeave( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "HandleCrowLeave", "Tactical/Rotting Corpses.c" ); }
BOOLEAN IsValidDecapitationCorpse( ROTTING_CORPSE *pCorpse ) { NOT_PORTED( "IsValidDecapitationCorpse", "Tactical/Rotting Corpses.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// Tactical/ShopKeeper Interface.c

BOOLEAN DoSkiMessageBox( UINT8 ubStyle, INT16 *zString, UINT32 uiExitScreen, UINT8 ubFlags, MSGBOX_CALLBACK ReturnCallback )
{
	NOT_PORTED( "DoSkiMessageBox", "Tactical/ShopKeeper Interface.c" );
	return( FALSE );
}

void ConfirmDontHaveEnoughForTheDealerMessageBoxCallBack( UINT8 bExitValue ) { NOT_PORTED( "ConfirmDontHaveEnoughForTheDealerMessageBoxCallBack", "Tactical/ShopKeeper Interface.c" ); }
void ConfirmToDeductMoneyFromPlayersAccountMessageBoxCallBack( UINT8 bExitValue ) { NOT_PORTED( "ConfirmToDeductMoneyFromPlayersAccountMessageBoxCallBack", "Tactical/ShopKeeper Interface.c" ); }
void InitShopKeeperSubTitledText( STR16 pString ) { NOT_PORTED( "InitShopKeeperSubTitledText", "Tactical/ShopKeeper Interface.c" ); }
BOOLEAN ShouldSoldierDisplayHatchOnItem( UINT8 ubProfileID, INT16 sSlotNum ) { NOT_PORTED( "ShouldSoldierDisplayHatchOnItem", "Tactical/ShopKeeper Interface.c" ); return( 0 ); }
INT8			gbSelectedArmsDealerID = -1;
BOOLEAN		gfSKIScreenExit	= FALSE;
INT32			giShopKeepDialogueEventinProgress = - 1;
UINT32	guiSKI_TransactionButton;
void BeginSkiItemPointer( UINT8 ubSource, INT8 bSlotNum, BOOLEAN fOfferToDealerFirst ) { NOT_PORTED( "BeginSkiItemPointer", "Tactical/ShopKeeper Interface.c" ); }
void DeleteShopKeeperItemDescBox() { NOT_PORTED( "DeleteShopKeeperItemDescBox", "Tactical/ShopKeeper Interface.c" ); }
void DrawHatchOnInventory( UINT32 uiSurface, UINT16 usPosX, UINT16 usPosY, UINT16 usWidth, UINT16 usHeight ) { NOT_PORTED( "DrawHatchOnInventory", "Tactical/ShopKeeper Interface.c" ); }
INVENTORY_IN_SLOT		gMoveingItem;
OBJECTTYPE					*gpHighLightedItemObject=NULL;
UINT8			gubSkiDirtyLevel = SKI_DIRTY_LEVEL0;
OBJECTTYPE	*pShopKeeperItemDescObject=NULL;
void RestrictSkiMouseCursor() { NOT_PORTED( "RestrictSkiMouseCursor", "Tactical/ShopKeeper Interface.c" ); }
void SetSkiCursor( UINT16 usCursor ) { NOT_PORTED( "SetSkiCursor", "Tactical/ShopKeeper Interface.c" ); }
void StartSKIDescriptionBox( void ) { NOT_PORTED( "StartSKIDescriptionBox", "Tactical/ShopKeeper Interface.c" ); }

// ---------------------------------------------------------------------------
// Tactical/SkillCheck.c

INT8 EffectiveAgility( SOLDIERTYPE * pSoldier ) { NOT_PORTED( "EffectiveAgility", "Tactical/SkillCheck.c" ); return( 0 ); }
INT8 EffectiveDexterity( SOLDIERTYPE * pSoldier ) { NOT_PORTED( "EffectiveDexterity", "Tactical/SkillCheck.c" ); return( 0 ); }
INT8 EffectiveExpLevel( SOLDIERTYPE * pSoldier ) { NOT_PORTED( "EffectiveExpLevel", "Tactical/SkillCheck.c" ); return( 0 ); }
INT8 EffectiveMarksmanship( SOLDIERTYPE * pSoldier ) { NOT_PORTED( "EffectiveMarksmanship", "Tactical/SkillCheck.c" ); return( 0 ); }
INT8 EffectiveStrength( SOLDIERTYPE * pSoldier ) { NOT_PORTED( "EffectiveStrength", "Tactical/SkillCheck.c" ); return( 0 ); }
INT8 EffectiveWisdom( SOLDIERTYPE * pSoldier ) { NOT_PORTED( "EffectiveWisdom", "Tactical/SkillCheck.c" ); return( 0 ); }
INT32 GetSkillCheckPenaltyForFatigue( SOLDIERTYPE *pSoldier, INT32 iSkill ) { NOT_PORTED( "GetSkillCheckPenaltyForFatigue", "Tactical/SkillCheck.c" ); return( 0 ); }
INT32 SkillCheck( SOLDIERTYPE * pSoldier, INT8 bReason, INT8 bChanceMod ) { NOT_PORTED( "SkillCheck", "Tactical/SkillCheck.c" ); return( 0 ); }
INT8 EffectiveExplosive( SOLDIERTYPE * pSoldier ) { NOT_PORTED( "EffectiveExplosive", "Tactical/SkillCheck.c" ); return( 0 ); }
INT8 EffectiveLeadership( SOLDIERTYPE * pSoldier ) { NOT_PORTED( "EffectiveLeadership", "Tactical/SkillCheck.c" ); return( 0 ); }
INT8 EffectiveMechanical( SOLDIERTYPE * pSoldier ) { NOT_PORTED( "EffectiveMechanical", "Tactical/SkillCheck.c" ); return( 0 ); }
INT8 EffectiveMedical( SOLDIERTYPE * pSoldier ) { NOT_PORTED( "EffectiveMedical", "Tactical/SkillCheck.c" ); return( 0 ); }
void ReducePointsForFatigue( SOLDIERTYPE *pSoldier, UINT16 *pusPoints ) { NOT_PORTED( "ReducePointsForFatigue", "Tactical/SkillCheck.c" ); }

// ---------------------------------------------------------------------------
// Tactical/Soldier Ani.c

BOOLEAN HandleCheckForDeathCommonCode( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "HandleCheckForDeathCommonCode", "Tactical/Soldier Ani.c" ); return( 0 ); }
void KickOutWheelchair( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "KickOutWheelchair", "Tactical/Soldier Ani.c" ); }
BOOLEAN AdjustToNextAnimationFrame( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "AdjustToNextAnimationFrame", "Tactical/Soldier Ani.c" ); return( 0 ); }
BOOLEAN		gfLastMercTalkedAboutKillingID = NOBODY;
void HandleKilledQuote( SOLDIERTYPE *pKilledSoldier, SOLDIERTYPE *pKillerSoldier, INT16 sGridNo, INT8 bLevel ) { NOT_PORTED( "HandleKilledQuote", "Tactical/Soldier Ani.c" ); }
BOOLEAN HandleSoldierDeath( SOLDIERTYPE *pSoldier , BOOLEAN *pfMadeCorpse ) { NOT_PORTED( "HandleSoldierDeath", "Tactical/Soldier Ani.c" ); return( 0 ); }
BOOLEAN OKFallDirection( SOLDIERTYPE *pSoldier, INT16 sGridNo, INT8 bLevel, INT8 bTestDirection, UINT16 usAnimState ) { NOT_PORTED( "OKFallDirection", "Tactical/Soldier Ani.c" ); return( 0 ); }
BOOLEAN CheckForAndHandleSoldierDyingNotFromHit( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "CheckForAndHandleSoldierDyingNotFromHit", "Tactical/Soldier Ani.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// Tactical/Soldier Find.c

SOLDIERTYPE * SimpleFindSoldier( INT16 sGridNo, INT8 bLevel ) { NOT_PORTED( "SimpleFindSoldier", "Tactical/Soldier Find.c" ); return( NULL ); }
BOOLEAN FindSoldier( INT16 sGridNo, UINT16 *pusSoldierIndex, UINT32 *pMercFlags, UINT32 uiFlags ) { NOT_PORTED( "FindSoldier", "Tactical/Soldier Find.c" ); return( 0 ); }
BOOLEAN GridNoOnScreen( INT16 sGridNo ) { NOT_PORTED( "GridNoOnScreen", "Tactical/Soldier Find.c" ); return( 0 ); }
BOOLEAN SoldierOnScreen( UINT16 usID ) { NOT_PORTED( "SoldierOnScreen", "Tactical/Soldier Find.c" ); return( 0 ); }
void GetGridNoScreenPos( INT16 sGridNo, UINT8 ubLevel, INT16 *psScreenX, INT16 *psScreenY ) { NOT_PORTED( "GetGridNoScreenPos", "Tactical/Soldier Find.c" ); }
void GetSoldierAnimDims( SOLDIERTYPE *pSoldier, INT16 *psHeight, INT16 *psWidth ) { NOT_PORTED( "GetSoldierAnimDims", "Tactical/Soldier Find.c" ); }
void GetSoldierAnimOffsets( SOLDIERTYPE *pSoldier, INT16 *sOffsetX, INT16 *sOffsetY ) { NOT_PORTED( "GetSoldierAnimOffsets", "Tactical/Soldier Find.c" ); }
void GetSoldierScreenPos( SOLDIERTYPE *pSoldier, INT16 *psScreenX, INT16 *psScreenY ) { NOT_PORTED( "GetSoldierScreenPos", "Tactical/Soldier Find.c" ); }
void GetSoldierTRUEScreenPos( SOLDIERTYPE *pSoldier, INT16 *psScreenX, INT16 *psScreenY ) { NOT_PORTED( "GetSoldierTRUEScreenPos", "Tactical/Soldier Find.c" ); }

// ---------------------------------------------------------------------------
// Tactical/Soldier Init List.c

void StripEnemyDetailedPlacementsIfSectorWasPlayerLiberated() { NOT_PORTED( "StripEnemyDetailedPlacementsIfSectorWasPlayerLiberated", "Tactical/Soldier Init List.c" ); }
void AddProfilesNotUsingProfileInsertionData() { NOT_PORTED( "AddProfilesNotUsingProfileInsertionData", "Tactical/Soldier Init List.c" ); }
void AddProfilesUsingProfileInsertionData() { NOT_PORTED( "AddProfilesUsingProfileInsertionData", "Tactical/Soldier Init List.c" ); }
void AddSoldierInitListBloodcats() { NOT_PORTED( "AddSoldierInitListBloodcats", "Tactical/Soldier Init List.c" ); }
UINT8 AddSoldierInitListTeamToWorld( INT8 bTeam, UINT8 ubMaxNum ) { NOT_PORTED( "AddSoldierInitListTeamToWorld", "Tactical/Soldier Init List.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// Tactical/Soldier Tile.c

BOOLEAN HandleNextTile( SOLDIERTYPE *pSoldier, INT8 bDirection, INT16 sGridNo, INT16 sFinalDestTile ) { NOT_PORTED( "HandleNextTile", "Tactical/Soldier Tile.c" ); return( 0 ); }
BOOLEAN HandleNextTileWaiting( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "HandleNextTileWaiting", "Tactical/Soldier Tile.c" ); return( 0 ); }
void SetDelayedTileWaiting( SOLDIERTYPE *pSoldier, INT16 sCauseGridNo, INT8 bValue ) { NOT_PORTED( "SetDelayedTileWaiting", "Tactical/Soldier Tile.c" ); }
void UnMarkMovementReserved( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "UnMarkMovementReserved", "Tactical/Soldier Tile.c" ); }

// ---------------------------------------------------------------------------
// Tactical/Squads.c

BOOLEAN AddCharacterToAnySquad( SOLDIERTYPE *pCharacter ) { NOT_PORTED( "AddCharacterToAnySquad", "Tactical/Squads.c" ); return( 0 ); }
BOOLEAN AddCharacterToSquad( SOLDIERTYPE *pCharacter, INT8 bSquadValue ) { NOT_PORTED( "AddCharacterToSquad", "Tactical/Squads.c" ); return( 0 ); }
INT32 CurrentSquad( void ) { NOT_PORTED( "CurrentSquad", "Tactical/Squads.c" ); return( 0 ); }
void InitSquads( void ) { NOT_PORTED( "InitSquads", "Tactical/Squads.c" ); }
BOOLEAN RemoveCharacterFromSquads( SOLDIERTYPE *pCharacter ) { NOT_PORTED( "RemoveCharacterFromSquads", "Tactical/Squads.c" ); return( 0 ); }
BOOLEAN ResetDeadSquadMemberList( INT32 iSquadValue ) { NOT_PORTED( "ResetDeadSquadMemberList", "Tactical/Squads.c" ); return( 0 ); }
INT32 iCurrentTacticalSquad = FIRST_SQUAD;
BOOLEAN SetCurrentSquad( INT32 iCurrentSquad, BOOLEAN fForce ) { NOT_PORTED( "SetCurrentSquad", "Tactical/Squads.c" ); return( 0 ); }
SOLDIERTYPE *Squad[ NUMBER_OF_SQUADS ][ NUMBER_OF_SOLDIERS_PER_SQUAD ];
INT8 AddCharacterToUniqueSquad( SOLDIERTYPE *pCharacter ) { NOT_PORTED( "AddCharacterToUniqueSquad", "Tactical/Squads.c" ); return( 0 ); }
INT8 NumberOfPlayerControllableMercsInSquad( INT8 bSquadValue ) { NOT_PORTED( "NumberOfPlayerControllableMercsInSquad", "Tactical/Squads.c" ); return( 0 ); }
void SetDefaultSquadOnSectorEntry( BOOLEAN fForce ) { NOT_PORTED( "SetDefaultSquadOnSectorEntry", "Tactical/Squads.c" ); }
BOOLEAN DoesVehicleExistInSquad( INT8 bSquadValue ) { NOT_PORTED( "DoesVehicleExistInSquad", "Tactical/Squads.c" ); return( 0 ); }
INT32 GetLastSquadActive( void ) { NOT_PORTED( "GetLastSquadActive", "Tactical/Squads.c" ); return( 0 ); }
BOOLEAN IsThisSquadOnTheMove( INT8 bSquadValue ) { NOT_PORTED( "IsThisSquadOnTheMove", "Tactical/Squads.c" ); return( 0 ); }
INT8 NumberOfPeopleInSquad( INT8 bSquadValue ) { NOT_PORTED( "NumberOfPeopleInSquad", "Tactical/Squads.c" ); return( 0 ); }
void RebuildCurrentSquad( void ) { NOT_PORTED( "RebuildCurrentSquad", "Tactical/Squads.c" ); }
BOOLEAN SectorSquadIsIn(INT8 bSquadValue, INT16 *sMapX, INT16 *sMapY, INT16 *sMapZ ) { NOT_PORTED( "SectorSquadIsIn", "Tactical/Squads.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// Tactical/Structure Wrap.c

BOOLEAN DoesGridnoContainHiddenStruct( INT16 sGridNo, BOOLEAN *pfVisible ) { NOT_PORTED( "DoesGridnoContainHiddenStruct", "Tactical/Structure Wrap.c" ); return( 0 ); }
BOOLEAN IsCuttableWireFenceAtGridNo( INT16 sGridNo ) { NOT_PORTED( "IsCuttableWireFenceAtGridNo", "Tactical/Structure Wrap.c" ); return( 0 ); }
BOOLEAN IsJumpableFencePresentAtGridno( INT16 sGridNo ) { NOT_PORTED( "IsJumpableFencePresentAtGridno", "Tactical/Structure Wrap.c" ); return( 0 ); }
BOOLEAN IsRefuelableStructAtGridNo( INT16 sGridNo, UINT8 *pubID ) { NOT_PORTED( "IsRefuelableStructAtGridNo", "Tactical/Structure Wrap.c" ); return( 0 ); }
BOOLEAN IsRepairableStructAtGridNo( INT16 sGridNo, UINT8 *pubID ) { NOT_PORTED( "IsRepairableStructAtGridNo", "Tactical/Structure Wrap.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// Tactical/Tactical Turns.c

void HandleRPCDescription( ) { NOT_PORTED( "HandleRPCDescription", "Tactical/Tactical Turns.c" ); }
void HandleTacticalEndTurn( ) { NOT_PORTED( "HandleTacticalEndTurn", "Tactical/Tactical Turns.c" ); }

// ---------------------------------------------------------------------------
// Tactical/TeamTurns.c

BOOLEAN gfHiddenInterrupt = FALSE;
UINT8 gubOutOfTurnPersons = 0;
void ClearIntList( void ) { NOT_PORTED( "ClearIntList", "Tactical/TeamTurns.c" ); }
void EndAllAITurns( void ) { NOT_PORTED( "EndAllAITurns", "Tactical/TeamTurns.c" ); }
void EndTurn( UINT8 ubNextTeam ) { NOT_PORTED( "EndTurn", "Tactical/TeamTurns.c" ); }
void StartPlayerTeamTurn( BOOLEAN fDoBattleSnd, BOOLEAN fEnteringCombatMode ) { NOT_PORTED( "StartPlayerTeamTurn", "Tactical/TeamTurns.c" ); }

// ---------------------------------------------------------------------------
// Tactical/Turn Based Input.c

UINT8 gubCheatLevel = 0;
BOOLEAN	gfNextFireJam = FALSE;

// ---------------------------------------------------------------------------
// Tactical/UI Cursors.c

BOOLEAN GetMouseRecalcAndShowAPFlags( UINT32 *puiCursorFlags, BOOLEAN *pfShowAPs ) { NOT_PORTED( "GetMouseRecalcAndShowAPFlags", "Tactical/UI Cursors.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// Tactical/Vehicles.c

void ClearOutVehicleList( void ) { }
void InitVehicles( ) { NOT_PORTED( "InitVehicles", "Tactical/Vehicles.c" ); }
BOOLEAN TakeSoldierOutOfVehicle( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "TakeSoldierOutOfVehicle", "Tactical/Vehicles.c" ); return( 0 ); }
VEHICLETYPE *pVehicleList = NULL;
INT32 GetNumberInVehicle( INT32 iId ) { NOT_PORTED( "GetNumberInVehicle", "Tactical/Vehicles.c" ); return( 0 ); }
INT32 AddVehicleToList( INT16 sMapX, INT16 sMapY, INT16 sGridNo, UINT8 ubType ) { NOT_PORTED( "AddVehicleToList", "Tactical/Vehicles.c" ); return( 0 ); }
void AdjustVehicleAPs( SOLDIERTYPE *pSoldier, UINT8 *pubPoints ) { NOT_PORTED( "AdjustVehicleAPs", "Tactical/Vehicles.c" ); }
BOOLEAN AnyAccessibleVehiclesInSoldiersSector( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "AnyAccessibleVehiclesInSoldiersSector", "Tactical/Vehicles.c" ); return( 0 ); }
BOOLEAN DoesVehicleNeedAnyRepairs( INT32 iVehicleId ) { NOT_PORTED( "DoesVehicleNeedAnyRepairs", "Tactical/Vehicles.c" ); return( 0 ); }
BOOLEAN EnterVehicle( SOLDIERTYPE *pVehicle, SOLDIERTYPE *pSoldier ) { NOT_PORTED( "EnterVehicle", "Tactical/Vehicles.c" ); return( 0 ); }
BOOLEAN IsEnoughSpaceInVehicle( INT32 iID ) { NOT_PORTED( "IsEnoughSpaceInVehicle", "Tactical/Vehicles.c" ); return( 0 ); }
BOOLEAN IsThisVehicleAccessibleToSoldier( SOLDIERTYPE *pSoldier, INT32 iId ) { NOT_PORTED( "IsThisVehicleAccessibleToSoldier", "Tactical/Vehicles.c" ); return( 0 ); }
SOLDIERTYPE* PickRandomPassengerFromVehicle( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "PickRandomPassengerFromVehicle", "Tactical/Vehicles.c" ); return( NULL ); }
BOOLEAN PutSoldierInVehicle( SOLDIERTYPE *pSoldier, INT8 bVehicleId ) { NOT_PORTED( "PutSoldierInVehicle", "Tactical/Vehicles.c" ); return( 0 ); }
BOOLEAN RemoveVehicleFromList( INT32 iId ) { NOT_PORTED( "RemoveVehicleFromList", "Tactical/Vehicles.c" ); return( 0 ); }
INT8 RepairVehicle( INT32 iVehicleId, INT8 bRepairPtsLeft, BOOLEAN *pfNothingToRepair ) { NOT_PORTED( "RepairVehicle", "Tactical/Vehicles.c" ); return( 0 ); }
void SetSoldierExitVehicleInsertionData( SOLDIERTYPE *pSoldier, INT32 iId ) { NOT_PORTED( "SetSoldierExitVehicleInsertionData", "Tactical/Vehicles.c" ); }
void SetVehicleValuesIntoSoldierType( SOLDIERTYPE *pVehicle ) { NOT_PORTED( "SetVehicleValuesIntoSoldierType", "Tactical/Vehicles.c" ); }
BOOLEAN SoldierMustDriveVehicle( SOLDIERTYPE *pSoldier, INT32 iVehicleId, BOOLEAN fTryingToTravel ) { NOT_PORTED( "SoldierMustDriveVehicle", "Tactical/Vehicles.c" ); return( 0 ); }
void UpdateAllVehiclePassengersGridNo( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "UpdateAllVehiclePassengersGridNo", "Tactical/Vehicles.c" ); }
BOOLEAN VehicleIdIsValid( INT32 iId ) { NOT_PORTED( "VehicleIdIsValid", "Tactical/Vehicles.c" ); return( 0 ); }
void VehicleTakeDamage( UINT8 ubID, UINT8 ubReason, INT16 sDamage, INT16 sGridNo, UINT8 ubAttackerID ) { NOT_PORTED( "VehicleTakeDamage", "Tactical/Vehicles.c" ); }
UINT8 ubNumberOfVehicles = 0;

// ---------------------------------------------------------------------------
// Tactical/World Items.c

UINT32				guiNumWorldItems = 0;
WORLDITEM *		gWorldItems = NULL;
void TrashWorldItems() { NOT_PORTED( "TrashWorldItems", "Tactical/World Items.c" ); }

// ---------------------------------------------------------------------------
// Tactical/bullets.c

BULLET * GetBulletPtr( INT32 iBullet ) { NOT_PORTED( "GetBulletPtr", "Tactical/bullets.c" ); return( NULL ); }
void RemoveBullet( INT32 iBullet ) { NOT_PORTED( "RemoveBullet", "Tactical/bullets.c" ); }
void DeleteAllBullets( ) { NOT_PORTED( "DeleteAllBullets", "Tactical/bullets.c" ); }

// ---------------------------------------------------------------------------
// Tactical/fov.c

void RevealRoofsAndItems(SOLDIERTYPE *pSoldier, UINT32 itemsToo, BOOLEAN fShowLocators, UINT8 ubLevel, BOOLEAN fForce ) { NOT_PORTED( "RevealRoofsAndItems", "Tactical/fov.c" ); }

// ---------------------------------------------------------------------------
// Tactical/opplist.c

INT16 DistanceVisible( SOLDIERTYPE *pSoldier, INT8 bFacingDir, INT8 bSubjectDir, INT16 sSubjectGridNo, INT8 bLevel ) { NOT_PORTED( "DistanceVisible", "Tactical/opplist.c" ); return( 0 ); }
void HandleSight(SOLDIERTYPE *pSoldier, UINT8 ubSightFlags) { NOT_PORTED( "HandleSight", "Tactical/opplist.c" ); }
void MakeNoise(UINT8 ubNoiseMaker, INT16 sGridNo, INT8 bLevel, UINT8 ubTerrType, UINT8 ubVolume, UINT8 ubNoiseType ) { NOT_PORTED( "MakeNoise", "Tactical/opplist.c" ); }
INT16 MaxDistanceVisible( void ) { NOT_PORTED( "MaxDistanceVisible", "Tactical/opplist.c" ); return( 0 ); }
void OurNoise( UINT8 ubNoiseMaker, INT16 sGridNo, INT8 bLevel, UINT8 ubTerrType, UINT8 ubVolume, UINT8 ubNoiseType ) { NOT_PORTED( "OurNoise", "Tactical/opplist.c" ); }
INT8 gbPublicOpplist[MAXTEAMS][TOTAL_SOLDIERS];
BOOLEAN   gfMikeShouldSayHi				 = FALSE;
BOOLEAN   gfPlayerTeamSawJoey			 = FALSE;
void AddToShouldBecomeHostileOrSayQuoteList( UINT8 ubID ) { NOT_PORTED( "AddToShouldBecomeHostileOrSayQuoteList", "Tactical/opplist.c" ); }
void AllTeamsLookForAll(UINT8 ubAllowInterrupts) { NOT_PORTED( "AllTeamsLookForAll", "Tactical/opplist.c" ); }
void BetweenTurnsVisibilityAdjustments(void) { NOT_PORTED( "BetweenTurnsVisibilityAdjustments", "Tactical/opplist.c" ); }
void CheckForAlertWhenEnemyDies( SOLDIERTYPE * pDyingSoldier ) { NOT_PORTED( "CheckForAlertWhenEnemyDies", "Tactical/opplist.c" ); }
void CheckHostileOrSayQuoteList( void ) { NOT_PORTED( "CheckHostileOrSayQuoteList", "Tactical/opplist.c" ); }
void EndMuzzleFlash( SOLDIERTYPE * pSoldier ) { NOT_PORTED( "EndMuzzleFlash", "Tactical/opplist.c" ); }
void InitSoldierOppList(SOLDIERTYPE *pSoldier) { NOT_PORTED( "InitSoldierOppList", "Tactical/opplist.c" ); }
UINT8 MovementNoise( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "MovementNoise", "Tactical/opplist.c" ); return( 0 ); }
void NonCombatDecayPublicOpplist( UINT32 uiTime ) { NOT_PORTED( "NonCombatDecayPublicOpplist", "Tactical/opplist.c" ); }
void NoticeUnseenAttacker( SOLDIERTYPE * pAttacker, SOLDIERTYPE * pDefender, INT8 bReason ) { NOT_PORTED( "NoticeUnseenAttacker", "Tactical/opplist.c" ); }
void RecalculateOppCntsDueToNoLongerNeutral( SOLDIERTYPE * pSoldier ) { NOT_PORTED( "RecalculateOppCntsDueToNoLongerNeutral", "Tactical/opplist.c" ); }
void TurnOffEveryonesMuzzleFlashes( void ) { NOT_PORTED( "TurnOffEveryonesMuzzleFlashes", "Tactical/opplist.c" ); }
void VerifyPublicOpplistDueToDeath(SOLDIERTYPE *pSoldier) { NOT_PORTED( "VerifyPublicOpplistDueToDeath", "Tactical/opplist.c" ); }
void DecayIndividualOpplist(SOLDIERTYPE *pSoldier) { NOT_PORTED( "DecayIndividualOpplist", "Tactical/opplist.c" ); }
BOOLEAN MercSeesCreature( SOLDIERTYPE * pSoldier ) { NOT_PORTED( "MercSeesCreature", "Tactical/opplist.c" ); return( 0 ); }
void VerifyAndDecayOpplist(SOLDIERTYPE *pSoldier) { NOT_PORTED( "VerifyAndDecayOpplist", "Tactical/opplist.c" ); }

// ---------------------------------------------------------------------------
// TacticalAI/AIList.c

UINT8 gubEncryptionArray1[ BASE_NUMBER_OF_ROTATION_ARRAYS * 3 ][ NEW_ROTATION_ARRAY_SIZE ] =
{
    {
    11,129,18,136,163,80,128,
    53,174,146,188,240,208,162,
    127,192,251,6,52,128,119,
    123,234,131,60,66,171,237,
    89,192,17,37,139,20,185,
    48,218,176,116,87,91,156,
    166,224,215,100,237,71,157
    },
    
    {
    99,93,179,25,113,109,38,
    135,144,248,17,108,178,84,
    210,254,54,240,209,92,35,
    121,166,153,203,239,27,134,
    231,193,97,73,188,59,87,
    146,111,103,48,161,25,196,
    84,201,179,208,220,189,113
    },
    
    {
    217,122,77,162,22,25,203,
    190,115,43,235,154,27,227,
    44,125,34,58,157,17,83,
    26,63,221,159,135,149,85,
    26,32,201,22,253,189,250,
    113,185,171,252,214,115,41,
    65,49,3,174,27,220,206
    },
    
    {
    180,29,63,146,101,192,164,
    128,7,28,111,172,125,203,
    63,77,184,220,27,184,98,
    224,64,156,178,229,167,105,
    169,147,215,103,168,25,40,
    114,156,45,253,198,179,207,
    35,235,225,20,205,34,14
    },
    
    {
    144,113,83,76,208,239,2,
    236,97,66,38,195,185,52,
    121,123,196,66,34,78,50,
    66,57,247,79,216,38,63,
    155,107,62,234,218,142,175,
    125,209,159,31,135,99,143,
    250,243,90,127,249,32,121
    },
    
    {
    76,189,22,40,143,9,197,
    91,66,142,145,3,138,202,
    4,170,214,219,20,140,212,
    214,183,197,98,142,57,235,
    16,71,13,186,77,72,147,
    14,206,204,152,226,86,66,
    219,148,100,89,148,22,243
    },
    
    {
    206,52,86,217,117,60,134,
    215,114,154,137,4,37,66,
    48,147,170,113,137,175,130,
    112,246,87,69,40,64,249,
    227,97,91,216,102,11,40,
    195,173,91,205,85,32,40,
    248,63,194,73,172,181,184
    },
    
    {
    95,234,168,147,217,213,204,
    132,140,158,22,201,182,222,
    191,104,206,165,108,154,226,
    236,135,245,247,166,112,180,
    49,43,146,43,23,40,249,
    206,228,226,135,211,33,241,
    74,214,104,47,44,132,187
    },
    
    {
    26,121,193,40,90,98,61,
    42,168,13,248,146,203,80,
    166,90,223,172,107,45,168,
    161,239,10,34,239,59,209,
    4,231,81,23,120,85,12,
    12,182,35,39,229,187,83,
    243,142,218,94,179,241,90
    },
    
    {
    142,9,212,220,121,125,115,
    191,40,144,216,56,6,76,
    46,90,51,206,241,201,77,
    202,90,67,73,116,203,199,
    115,197,174,133,56,174,132,
    91,185,8,143,5,221,216,
    232,211,225,219,86,5,16
    },
    
    {
    195,200,131,175,42,189,78,
    186,174,122,45,142,55,106,
    248,10,204,112,38,82,5,
    154,209,193,124,244,5,29,
    79,237,97,175,16,8,250,
    93,44,79,143,63,64,84,
    205,244,74,6,242,42,58
    },
    
    {
    82,107,124,208,214,175,77,
    77,123,32,162,220,87,3,
    156,62,171,114,178,161,88,
    102,51,47,152,147,54,41,
    105,91,137,53,107,125,183,
    174,142,207,195,133,127,164,
    165,161,2,37,44,65,60
    },
    
    {
    79,86,68,37,213,189,232,
    15,143,41,230,136,191,222,
    103,133,217,205,204,23,10,
    45,197,140,55,160,166,99,
    169,119,117,198,35,51,178,
    15,139,203,66,8,252,236,
    125,90,88,169,222,244,35
    },
    
    {
    206,62,201,224,92,24,183,
    166,85,215,246,29,100,157,
    224,164,126,118,116,219,18,
    120,92,60,230,206,224,4,
    51,19,146,37,19,255,11,
    123,233,236,157,232,207,13,
    66,177,158,229,169,180,180
    },
    
    {
    254,188,196,16,50,108,215,
    198,166,37,72,138,227,191,
    212,60,245,70,171,57,30,
    97,27,98,4,211,66,152,
    225,198,91,154,166,86,234,
    10,124,31,130,130,182,56,
    85,134,152,104,78,51,237
    },
    
    {
    236,233,113,237,175,131,167,
    99,63,81,142,139,103,199,
    62,171,185,154,14,203,229,
    21,89,153,52,2,198,224,
    253,212,40,155,123,88,134,
    5,188,144,130,185,34,11,
    131,71,64,82,241,56,101
    },
    
    {
    201,241,254,183,146,209,209,
    56,204,180,211,122,211,146,
    154,117,190,49,116,68,216,
    29,125,35,65,69,224,144,
    123,84,91,223,20,83,90,
    22,36,186,200,111,220,126,
    240,96,223,53,112,101,142
    },
    
    {
    243,182,138,24,233,13,236,
    111,101,139,30,233,72,14,
    184,190,152,139,8,27,43,
    209,11,1,28,32,184,180,
    23,136,221,224,23,172,92,
    54,164,174,55,183,64,226,
    55,110,252,49,136,184,237
    },
    
    {
    168,31,242,128,40,66,176,
    76,175,24,54,137,56,123,
    117,172,160,14,64,79,145,
    189,229,248,232,177,1,228,
    140,236,147,75,46,114,76,
    98,236,88,11,153,87,150,
    113,38,187,224,182,142,66
    },
    
    {
    122,108,52,202,69,109,124,
    11,236,192,188,209,141,143,
    107,2,161,242,191,43,149,
    213,80,56,214,152,203,56,
    184,181,95,171,8,24,230,
    90,155,103,126,27,205,246,
    138,151,25,142,214,114,214
    },
    
    {
    213,206,212,75,128,138,215,
    3,9,165,183,182,42,136,
    95,160,201,65,37,150,152,
    120,86,194,18,154,95,72,
    32,216,51,191,18,14,196,
    210,34,39,38,205,70,33,
    49,149,117,58,69,184,47
    },
    
    {
    103,250,19,106,176,94,193,
    170,129,145,215,119,136,99,
    150,230,68,189,140,121,205,
    122,113,250,249,128,25,160,
    111,175,78,31,194,145,244,
    241,50,63,74,129,28,126,
    145,114,195,134,27,192,129
    },
    
    {
    105,226,237,237,149,175,252,
    47,105,12,92,232,88,227,
    150,6,135,43,231,207,108,
    96,125,141,94,67,149,47,
    140,149,47,26,91,70,142,
    191,156,210,71,9,152,66,
    2,50,96,134,186,44,99
    },
    
    {
    170,175,37,193,148,175,69,
    82,195,14,57,200,212,237,
    173,12,48,17,66,33,172,
    253,26,162,149,146,154,80,
    201,219,119,146,111,85,150,
    130,251,78,244,97,242,176,
    24,248,51,221,36,223,33
    },
    
    {
    213,62,25,152,108,57,4,
    234,182,62,27,201,109,115,
    108,127,138,80,90,52,185,
    155,125,184,249,199,67,143,
    9,170,32,163,226,66,228,
    119,8,136,33,43,190,251,
    25,44,15,242,48,231,170
    },
    
    {
    69,91,100,123,125,126,3,
    16,15,53,81,162,184,255,
    71,231,166,75,180,107,111,
    70,76,164,128,12,27,134,
    15,3,189,185,48,3,58,
    65,38,37,200,190,124,195,
    106,2,12,153,166,58,138
    },
    
    {
    123,65,90,159,168,71,9,
    59,29,75,192,44,243,30,
    96,151,51,235,228,107,25,
    10,122,99,77,82,172,172,
    238,98,218,213,14,151,193,
    17,99,33,53,103,222,249,
    211,243,248,47,243,195,56
    },
    
    {
    56,101,106,235,205,98,227,
    149,9,73,232,235,35,111,
    57,2,186,181,5,123,226,
    25,5,73,234,254,89,240,
    29,109,202,196,100,234,133,
    21,35,57,225,202,22,171,
    86,96,154,71,43,190,51
    },
    
    {
    113,4,220,161,78,222,190,
    105,166,150,161,29,113,135,
    244,63,197,107,244,34,109,
    12,130,139,204,212,9,130,
    89,234,19,21,88,222,93,
    119,22,135,8,75,90,48,
    186,108,73,157,75,30,108
    },
    
    {
    17,212,231,18,216,185,255,
    206,139,136,155,69,129,54,
    249,247,173,184,136,88,86,
    87,234,205,238,209,80,233,
    120,180,224,128,177,228,157,
    229,131,214,148,251,230,103,
    174,80,190,201,4,2,208
    },
    
    {
    146,254,166,111,69,45,224,
    229,101,23,235,77,130,235,
    201,210,60,113,78,20,166,
    239,198,159,25,140,106,57,
    210,220,85,242,120,14,58,
    186,211,127,152,111,219,20,
    147,21,114,47,54,65,221
    },
    
    {
    155,85,87,94,68,199,179,
    247,16,43,80,193,182,242,
    2,222,241,243,234,109,211,
    36,48,131,165,204,150,166,
    31,224,17,175,90,178,226,
    156,73,193,106,70,25,207,
    45,110,76,9,57,33,236
    },
    
    {
    92,120,224,167,215,16,147,
    48,40,91,171,186,7,158,
    131,243,194,20,101,62,158,
    82,46,144,65,190,23,223,
    233,24,132,74,164,166,105,
    255,50,68,41,33,225,183,
    114,136,18,144,18,185,137
    },
    
    {
    17,38,234,111,64,195,105,
    13,188,100,59,18,103,53,
    94,165,126,168,103,216,69,
    76,238,220,198,89,149,145,
    208,249,2,180,199,181,161,
    111,85,255,154,106,166,101,
    176,38,55,72,130,223,209
    },
    
    {
    167,241,154,215,233,21,164,
    109,34,121,61,150,197,43,
    152,236,80,57,1,247,197,
    38,56,196,145,26,241,225,
    184,26,125,57,215,61,108,
    5,217,25,106,86,248,82,
    244,93,228,157,51,255,155
    },
    
    {
    17,171,212,222,22,253,38,
    199,218,104,6,108,146,77,
    24,18,109,109,32,217,136,
    11,245,112,196,192,233,176,
    199,40,69,165,19,35,228,
    253,123,233,162,79,218,165,
    141,47,92,202,150,152,45
    },
    
    {
    225,196,143,248,9,135,132,
    255,208,73,103,33,197,201,
    226,174,65,101,190,110,210,
    217,216,142,238,169,181,244,
    21,167,20,177,57,211,138,
    7,141,14,153,186,125,207,
    52,40,255,101,49,219,7
    },
    
    {
    221,161,17,57,52,123,239,
    174,209,155,220,246,5,150,
    183,9,120,65,88,110,87,
    121,50,70,26,37,101,116,
    179,214,27,159,28,19,139,
    66,223,181,127,121,199,102,
    162,222,47,153,130,15,38
    },
    
    {
    17,153,36,244,88,45,209,
    13,52,102,102,28,128,115,
    92,56,99,16,189,213,111,
    73,11,146,130,213,230,111,
    254,221,49,151,65,127,210,
    67,208,249,241,212,65,196,
    197,202,67,119,183,143,207
    },
    
    {
    215,34,213,248,221,72,132,
    67,21,208,217,15,31,125,
    206,1,200,69,102,231,110,
    158,231,21,29,36,182,156,
    61,82,201,119,35,142,102,
    8,89,59,54,229,1,5,
    70,123,34,41,23,101,57
    },
    
    {
    237,73,8,231,245,255,96,
    23,192,156,114,102,247,212,
    103,60,202,216,189,92,25,
    135,142,70,147,87,94,74,
    147,3,108,158,231,159,5,
    78,65,36,186,99,128,2,
    18,25,152,230,144,115,68
    },
    
    {
    67,160,17,62,161,74,151,
    54,117,56,133,66,108,253,
    205,246,229,26,15,240,160,
    164,184,238,53,49,8,79,
    128,206,34,19,134,160,42,
    46,244,13,175,78,210,242,
    70,225,118,232,164,133,95
    },
    
    {
    234,31,155,10,134,212,66,
    76,236,106,93,102,226,169,
    245,73,20,225,147,59,178,
    82,227,106,224,136,73,140,
    225,8,166,24,129,254,2,
    60,177,128,86,36,201,254,
    46,168,120,115,83,251,187
    },
    
    {
    250,68,115,1,74,167,252,
    185,210,119,96,136,228,20,
    226,83,178,12,92,93,137,
    176,99,183,16,82,157,33,
    240,58,214,190,190,59,230,
    162,107,243,19,160,47,144,
    237,98,48,50,92,59,202
    },
    
    {
    200,215,171,200,126,118,10,
    108,131,226,88,154,98,215,
    172,254,156,39,46,143,200,
    255,29,50,226,118,222,231,
    11,231,124,91,113,98,162,
    28,148,147,126,109,164,97,
    127,240,42,199,123,23,180
    },
    
    {
    12,31,155,207,220,35,247,
    228,132,83,16,83,176,193,
    3,101,248,53,107,111,184,
    58,242,191,69,225,126,151,
    54,140,231,245,181,216,122,
    88,139,10,38,53,235,254,
    183,99,170,32,231,44,224
    },
    
    {
    58,165,53,170,203,99,6,
    7,176,212,91,123,166,220,
    253,142,168,30,92,181,147,
    230,151,199,9,241,63,145,
    18,185,118,166,114,193,176,
    248,40,177,209,100,8,139,
    202,181,248,231,144,70,195
    },
    
    {
    130,125,204,233,239,251,121,
    125,221,146,233,122,172,27,
    30,135,191,89,246,172,84,
    164,101,232,68,230,205,26,
    131,152,212,69,170,4,10,
    157,124,120,171,85,158,175,
    253,165,128,27,100,7,165
    },
    
    {
    73,196,31,75,40,86,63,
    169,84,115,12,176,43,123,
    51,162,223,112,169,80,73,
    82,110,99,145,226,70,121,
    158,222,108,131,72,70,172,
    32,48,207,219,106,99,30,
    51,249,130,195,120,123,171
    },
    
    {
    200,109,185,213,166,141,95,
    219,114,120,103,244,57,23,
    111,193,41,233,225,180,176,
    121,66,10,13,97,114,5,
    125,233,83,167,164,179,138,
    170,44,99,209,215,82,191,
    160,149,104,78,138,201,227
    },
    
    {
    213,42,215,30,187,239,231,
    72,204,179,60,193,67,75,
    188,94,173,32,126,173,132,
    254,121,236,7,2,33,168,
    68,249,31,180,211,23,228,
    135,44,63,68,159,20,222,
    221,240,43,142,123,23,244
    },
    
    {
    94,48,61,112,51,92,118,
    161,242,95,128,16,237,38,
    159,179,81,76,164,62,254,
    14,169,65,160,197,179,44,
    81,30,183,138,178,196,54,
    141,197,193,234,76,97,64,
    186,179,158,235,115,169,11
    },
    
    {
    168,114,74,10,218,199,193,
    41,245,250,186,205,131,243,
    215,15,105,59,42,17,150,
    13,40,194,220,108,22,72,
    37,197,83,249,187,57,148,
    64,234,33,109,51,156,254,
    53,72,55,68,174,240,117
    },
    
    {
    55,124,124,107,105,194,22,
    114,242,8,53,46,244,181,
    96,111,133,70,140,37,165,
    131,1,12,65,220,11,103,
    233,72,92,101,91,163,116,
    125,83,15,224,107,242,66,
    178,12,37,63,4,213,48
    },
    
    {
    115,221,24,12,172,92,193,
    137,224,105,238,239,70,221,
    224,35,164,110,174,229,104,
    50,86,88,100,25,108,68,
    195,55,41,87,21,47,249,
    212,245,152,96,232,85,190,
    77,39,177,136,180,82,111
    },
    
    {
    231,138,6,145,159,235,88,
    248,198,164,9,130,209,202,
    96,14,128,170,71,217,142,
    180,183,53,110,173,41,252,
    249,214,242,217,100,66,95,
    181,71,11,111,109,35,175,
    240,32,51,69,251,41,220
    },
    
    {
    177,114,53,161,177,151,101,
    226,222,87,255,85,102,86,
    161,114,178,99,106,206,188,
    98,29,157,53,65,169,67,
    74,31,24,83,60,48,80,
    186,116,113,179,144,90,220,
    252,71,167,25,110,167,94
    },   

};

// ---------------------------------------------------------------------------
// TacticalAI/AIMain.c

INT8 gbDiff[MAX_DIFF_PARMS][5] =
 {
  //       AI DIFFICULTY SETTING
  // WIMPY  EASY  NORMAL  TOUGH  ELITE
   {  -20,  -10,     0,    10,     20  },     // DIFF_ENEMY_EQUIP_MOD
   {  -10,   -5,     0,     5,     10  },     // DIFF_ENEMY_TO_HIT_MOD
   {   -2,   -1,     0,     1,      2  },     // DIFF_ENEMY_INTERRUPT_MOD
   {   50,   65,    80,    90,     95  },     // DIFF_RADIO_RED_ALERT
   {    4,    6,     8,    10,     13  }      // DIFF_MAX_COVER_RANGE
 };

void ActionDone(SOLDIERTYPE *pSoldier) { NOT_PORTED( "ActionDone", "TacticalAI/AIMain.c" ); }
void CancelAIAction(SOLDIERTYPE *pSoldier, UINT8 ubForce) { NOT_PORTED( "CancelAIAction", "TacticalAI/AIMain.c" ); }
void CheckForChangingOrders(SOLDIERTYPE *pSoldier) { NOT_PORTED( "CheckForChangingOrders", "TacticalAI/AIMain.c" ); }
void FreeUpNPCFromAttacking(UINT8 ubID) { NOT_PORTED( "FreeUpNPCFromAttacking", "TacticalAI/AIMain.c" ); }
UINT8 gubAICounter;
void HandleSoldierAI( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "HandleSoldierAI", "TacticalAI/AIMain.c" ); }
void SetNewSituation( SOLDIERTYPE * pSoldier ) { NOT_PORTED( "SetNewSituation", "TacticalAI/AIMain.c" ); }
BOOLEAN InitAI( void ) { NOT_PORTED( "InitAI", "TacticalAI/AIMain.c" ); return( 0 ); }
void DebugAI( STR szOutput ) { NOT_PORTED( "DebugAI", "TacticalAI/AIMain.c" ); }
void EndAIGuysTurn( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "EndAIGuysTurn", "TacticalAI/AIMain.c" ); }
void FreeUpNPCFromStanceChange(SOLDIERTYPE *pSoldier ) { NOT_PORTED( "FreeUpNPCFromStanceChange", "TacticalAI/AIMain.c" ); }
void FreeUpNPCFromTurning(SOLDIERTYPE *pSoldier, INT8 bLook) { NOT_PORTED( "FreeUpNPCFromTurning", "TacticalAI/AIMain.c" ); }

// ---------------------------------------------------------------------------
// TacticalAI/AIUtils.c

INT16 ClosestPC( SOLDIERTYPE *pSoldier, INT16 * psDistance ) { NOT_PORTED( "ClosestPC", "TacticalAI/AIUtils.c" ); return( 0 ); }
UINT8 SoldierDifficultyLevel( SOLDIERTYPE * pSoldier ) { NOT_PORTED( "SoldierDifficultyLevel", "TacticalAI/AIUtils.c" ); return( 0 ); }
INT16 ClosestKnownOpponent(SOLDIERTYPE *pSoldier, INT16 * psGridNo, INT8 * pbLevel) { NOT_PORTED( "ClosestKnownOpponent", "TacticalAI/AIUtils.c" ); return( 0 ); }
BOOLEAN ValidCreatureTurn( SOLDIERTYPE * pCreature, INT8 bNewDirection ) { NOT_PORTED( "ValidCreatureTurn", "TacticalAI/AIUtils.c" ); return( 0 ); }
INT16 DistanceToClosestFriend( SOLDIERTYPE * pSoldier ) { NOT_PORTED( "DistanceToClosestFriend", "TacticalAI/AIUtils.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// TacticalAI/Knowledge.c

void CallAvailableEnemiesTo( INT16 sGridNo ) { NOT_PORTED( "CallAvailableEnemiesTo", "TacticalAI/Knowledge.c" ); }

// ---------------------------------------------------------------------------
// TacticalAI/Medical.c

BOOLEAN CanAutoBandage( BOOLEAN fDoFullCheck ) { NOT_PORTED( "CanAutoBandage", "TacticalAI/Medical.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// TacticalAI/Movement.c

void HaltMoveForSoldierOutOfPoints(SOLDIERTYPE *pSoldier) { NOT_PORTED( "HaltMoveForSoldierOutOfPoints", "TacticalAI/Movement.c" ); }

// ---------------------------------------------------------------------------
// TacticalAI/NPC.c

UINT8 CalcDesireToTalk( UINT8 ubNPC, UINT8 ubMerc, INT8 bApproach ) { NOT_PORTED( "CalcDesireToTalk", "TacticalAI/NPC.c" ); return( 0 ); }
BOOLEAN ReloadAllQuoteFiles( void ) { NOT_PORTED( "ReloadAllQuoteFiles", "TacticalAI/NPC.c" ); return( 0 ); }
void TriggerNPCRecord( UINT8 ubTriggerNPC, UINT8 ubTriggerNPCRec ) { NOT_PORTED( "TriggerNPCRecord", "TacticalAI/NPC.c" ); }
NPCQuoteInfo *	gpNPCQuoteInfoArray[NUM_PROFILES] = { NULL };
void HandleVictoryInNPCSector( INT16 sSectorX, INT16 sSectorY, INT16 sSectorZ ) { NOT_PORTED( "HandleVictoryInNPCSector", "TacticalAI/NPC.c" ); }
void ShutdownNPCQuotes( void ) { NOT_PORTED( "ShutdownNPCQuotes", "TacticalAI/NPC.c" ); }
void HandleNPCChangesForTacticalTraversal( SOLDIERTYPE * pSoldier ) { NOT_PORTED( "HandleNPCChangesForTacticalTraversal", "TacticalAI/NPC.c" ); }
BOOLEAN NPCHasUnusedRecordWithGivenApproach( UINT8 ubNPC, UINT8 ubApproach ) { NOT_PORTED( "NPCHasUnusedRecordWithGivenApproach", "TacticalAI/NPC.c" ); return( 0 ); }
void ResetOncePerConvoRecordsForAllNPCsInLoadedSector( void ) { NOT_PORTED( "ResetOncePerConvoRecordsForAllNPCsInLoadedSector", "TacticalAI/NPC.c" ); }
BOOLEAN GetInfoForAbandoningEPC( UINT8 ubNPC, UINT16 * pusQuoteNum, UINT16 * pusFactToSetTrue ) { NOT_PORTED( "GetInfoForAbandoningEPC", "TacticalAI/NPC.c" ); return( 0 ); }
BOOLEAN PCDoesFirstAidOnNPC( UINT8 ubNPC ) { NOT_PORTED( "PCDoesFirstAidOnNPC", "TacticalAI/NPC.c" ); return( 0 ); }
BOOLEAN TriggerNPCWithGivenApproach( UINT8 ubTriggerNPC, UINT8 ubApproach, BOOLEAN fShowPanel ) { NOT_PORTED( "TriggerNPCWithGivenApproach", "TacticalAI/NPC.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// TileEngine/Ambient Control.c

void HandleNewSectorAmbience( UINT8 ubAmbientID ) { }
void StopAmbients( ) { }
UINT32 SetupNewAmbientSound( UINT32 uiAmbientID ) { NOT_PORTED( "SetupNewAmbientSound", "TileEngine/Ambient Control.c" ); return( 0 ); }
AMBIENTDATA_STRUCT		gAmbData[ MAX_AMBIENT_SOUNDS ];
INT16									gsNumAmbData = 0;
void DeleteAllAmbients() { NOT_PORTED( "DeleteAllAmbients", "TileEngine/Ambient Control.c" ); }

// ---------------------------------------------------------------------------
// TileEngine/Exit Grids.c

BOOLEAN GetExitGrid( UINT16 usMapIndex, EXITGRID *pExitGrid ) { NOT_PORTED( "GetExitGrid", "TileEngine/Exit Grids.c" ); return( 0 ); }
UINT16 FindGridNoFromSweetSpotCloseToExitGrid( SOLDIERTYPE *pSoldier, INT16 sSweetGridNo, INT8 ubRadius, UINT8 *pubDirection ) { NOT_PORTED( "FindGridNoFromSweetSpotCloseToExitGrid", "TileEngine/Exit Grids.c" ); return( 0 ); }
EXITGRID		gExitGrid	= {0,1,1,0};
BOOLEAN gfOverrideInsertionWithExitGrid = FALSE;
UINT16 FindClosestExitGrid( SOLDIERTYPE *pSoldier, INT16 sSrcGridNo, INT8 ubRadius ) { NOT_PORTED( "FindClosestExitGrid", "TileEngine/Exit Grids.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// TileEngine/Explosion Control.c

void IgniteExplosion( UINT8 ubOwner, INT16 sX, INT16 sY, INT16 sZ, INT16 sGridNo, UINT16 usItem, INT8 bLevel ) { NOT_PORTED( "IgniteExplosion", "TileEngine/Explosion Control.c" ); }
BOOLEAN DishOutGasDamage( SOLDIERTYPE * pSoldier, EXPLOSIVETYPE * pExplosive, INT16 sSubsequent, BOOLEAN fRecompileMovementCosts, INT16 sWoundAmt, INT16 sBreathAmt, UINT8 ubOwner ) { NOT_PORTED( "DishOutGasDamage", "TileEngine/Explosion Control.c" ); return( 0 ); }
void HandleExplosionQueue( void ) { NOT_PORTED( "HandleExplosionQueue", "TileEngine/Explosion Control.c" ); }
BOOLEAN SetOffBombsInGridNo( UINT8 ubID, INT16 sGridNo, BOOLEAN fAllBombs, INT8 bLevel ) { NOT_PORTED( "SetOffBombsInGridNo", "TileEngine/Explosion Control.c" ); return( 0 ); }
void RemoveAllActiveTimedBombs( void ) { NOT_PORTED( "RemoveAllActiveTimedBombs", "TileEngine/Explosion Control.c" ); }

// ---------------------------------------------------------------------------
// TileEngine/Interactive Tiles.c

void BeginCurInteractiveTileCheck( UINT8 bCheckFlags ) { NOT_PORTED( "BeginCurInteractiveTileCheck", "TileEngine/Interactive Tiles.c" ); }
BOOLEAN CalcInteractiveObjectAPs( INT16 sGridNo, STRUCTURE * pStructure, INT16 *psAPCost, INT16 *psBPCost ) { NOT_PORTED( "CalcInteractiveObjectAPs", "TileEngine/Interactive Tiles.c" ); return( 0 ); }
BOOLEAN InteractWithInteractiveObject( SOLDIERTYPE *pSoldier, STRUCTURE *pStructure, UINT8 ubDirection ) { NOT_PORTED( "InteractWithInteractiveObject", "TileEngine/Interactive Tiles.c" ); return( 0 ); }
void ShutdownInteractiveTileManagement( ) { NOT_PORTED( "ShutdownInteractiveTileManagement", "TileEngine/Interactive Tiles.c" ); }
BOOLEAN StartInteractiveObject( INT16 sGridNo, UINT16 usStructureID, SOLDIERTYPE *pSoldier, UINT8 ubDirection ) { NOT_PORTED( "StartInteractiveObject", "TileEngine/Interactive Tiles.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// TileEngine/Isometric Utils.c

void ConvertGridNoToXY( INT16 sGridNo, INT16 *sXPos, INT16 *sYPos ) { *sXPos = 0; *sYPos = 0; }
BOOLEAN GetMouseMapPos( INT16 *psMapPos ) { *psMapPos = NOWHERE; return( FALSE ); }
void GetWorldXYAbsoluteScreenXY( INT32 sWorldCellX, INT32 sWorldCellY, INT16 *psWorldScreenX, INT16 *psWorldScreenY ) { *psWorldScreenX = 0; *psWorldScreenY = 0; }
INT16 CenterX( INT16 sGridNo ) { NOT_PORTED( "CenterX", "TileEngine/Isometric Utils.c" ); return( 0 ); }
INT16 CenterY( INT16 sGridNo ) { NOT_PORTED( "CenterY", "TileEngine/Isometric Utils.c" ); return( 0 ); }
void ConvertGridNoToCenterCellXY( INT16 sGridNo, INT16 *sXPos, INT16 *sYPos ) { NOT_PORTED( "ConvertGridNoToCenterCellXY", "TileEngine/Isometric Utils.c" ); }
INT16 DirectionInc(INT16 sDirection) { NOT_PORTED( "DirectionInc", "TileEngine/Isometric Utils.c" ); return( 0 ); }
INT32 GetRangeInCellCoordsFromGridNoDiff( INT16 sGridNo1, INT16 sGridNo2 ) { NOT_PORTED( "GetRangeInCellCoordsFromGridNoDiff", "TileEngine/Isometric Utils.c" ); return( 0 ); }
INT16 NewGridNo(INT16 sGridno, INT16 sDirInc) { NOT_PORTED( "NewGridNo", "TileEngine/Isometric Utils.c" ); return( 0 ); }
INT16 PythSpacesAway(INT16 sOrigin, INT16 sDest) { NOT_PORTED( "PythSpacesAway", "TileEngine/Isometric Utils.c" ); return( 0 ); }
INT16 RandomGridNo() { NOT_PORTED( "RandomGridNo", "TileEngine/Isometric Utils.c" ); return( 0 ); }
BOOLEAN GridNoOnVisibleWorldTile( INT16 sGridNo ) { NOT_PORTED( "GridNoOnVisibleWorldTile", "TileEngine/Isometric Utils.c" ); return( 0 ); }
INT16 SpacesAway(INT16 sOrigin, INT16 sDest) { NOT_PORTED( "SpacesAway", "TileEngine/Isometric Utils.c" ); return( 0 ); }
INT32 GetRangeFromGridNoDiff( INT16 sGridNo1, INT16 sGridNo2 ) { NOT_PORTED( "GetRangeFromGridNoDiff", "TileEngine/Isometric Utils.c" ); return( 0 ); }
void FloatFromCellToScreenCoordinates( FLOAT dCellX, FLOAT dCellY, FLOAT *pdScreenX, FLOAT *pdScreenY ) { NOT_PORTED( "FloatFromCellToScreenCoordinates", "TileEngine/Isometric Utils.c" ); }
void GetFromAbsoluteScreenXYWorldXY( INT32 *psWorldCellX, INT32* psWorldCellY, INT16 sWorldScreenX, INT16 sWorldScreenY ) { NOT_PORTED( "GetFromAbsoluteScreenXYWorldXY", "TileEngine/Isometric Utils.c" ); }
INT32 OutOfBounds(INT16 sGridno, INT16 sProposedGridno) { NOT_PORTED( "OutOfBounds", "TileEngine/Isometric Utils.c" ); return( 0 ); }
INT16 CardinalSpacesAway(INT16 sOrigin, INT16 sDest) { NOT_PORTED( "CardinalSpacesAway", "TileEngine/Isometric Utils.c" ); return( 0 ); }
BOOLEAN ConvertMapPosToWorldTileCenter( UINT16 usMapPos, INT16 *psXPos, INT16 *psYPos ) { NOT_PORTED( "ConvertMapPosToWorldTileCenter", "TileEngine/Isometric Utils.c" ); return( 0 ); }

INT16 DirIncrementer[8] =
 {
  -MAPWIDTH,        //N
	1-MAPWIDTH,       //NE
	1,                //E
	1+MAPWIDTH,       //SE
	MAPWIDTH,         //S
	MAPWIDTH-1,       //SW
	-1,               //W
	-MAPWIDTH-1       //NW

 };

INT16 ExtQuickestDirection(INT16 origin, INT16 dest) { NOT_PORTED( "ExtQuickestDirection", "TileEngine/Isometric Utils.c" ); return( 0 ); }
BOOLEAN FindFenceJumpDirection( SOLDIERTYPE *pSoldier, INT16 sGridNo, INT8 bStartingDir, INT8 *pbDirection ) { NOT_PORTED( "FindFenceJumpDirection", "TileEngine/Isometric Utils.c" ); return( 0 ); }
BOOLEAN FindHeigherLevel( SOLDIERTYPE *pSoldier, INT16 sGridNo, INT8 bStartingDir, INT8 *pbDirection ) { NOT_PORTED( "FindHeigherLevel", "TileEngine/Isometric Utils.c" ); return( 0 ); }
BOOLEAN FindLowerLevel( SOLDIERTYPE *pSoldier, INT16 sGridNo, INT8 bStartingDir, INT8 *pbDirection ) { NOT_PORTED( "FindLowerLevel", "TileEngine/Isometric Utils.c" ); return( 0 ); }
BOOLEAN GetMouseWorldCoordsInCenter( INT16 *psMouseX, INT16 *psMouseY ) { NOT_PORTED( "GetMouseWorldCoordsInCenter", "TileEngine/Isometric Utils.c" ); return( 0 ); }
BOOLEAN GetMouseXY( INT16 *psMouseX, INT16 *psMouseY ) { NOT_PORTED( "GetMouseXY", "TileEngine/Isometric Utils.c" ); return( 0 ); }
INT16 QuickestDirection(INT16 origin, INT16 dest) { NOT_PORTED( "QuickestDirection", "TileEngine/Isometric Utils.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// TileEngine/LightEffects.c

BOOLEAN LoadLightEffectsFromMapTempFile( INT16 sMapX, INT16 sMapY, INT8 bMapZ ) { NOT_PORTED( "LoadLightEffectsFromMapTempFile", "TileEngine/LightEffects.c" ); return( 0 ); }
BOOLEAN SaveLightEffectsToMapTempFile( INT16 sMapX, INT16 sMapY, INT8 bMapZ ) { NOT_PORTED( "SaveLightEffectsToMapTempFile", "TileEngine/LightEffects.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// TileEngine/Map Edgepoints.c

void BeginMapEdgepointSearch() { NOT_PORTED( "BeginMapEdgepointSearch", "TileEngine/Map Edgepoints.c" ); }
UINT8 CalcMapEdgepointClassInsertionCode( INT16 sGridNo ) { NOT_PORTED( "CalcMapEdgepointClassInsertionCode", "TileEngine/Map Edgepoints.c" ); return( 0 ); }
void EndMapEdgepointSearch() { NOT_PORTED( "EndMapEdgepointSearch", "TileEngine/Map Edgepoints.c" ); }
INT16 SearchForClosestPrimaryMapEdgepoint( INT16 sGridNo, UINT8 ubInsertionCode ) { NOT_PORTED( "SearchForClosestPrimaryMapEdgepoint", "TileEngine/Map Edgepoints.c" ); return( 0 ); }
INT16 SearchForClosestSecondaryMapEdgepoint( INT16 sGridNo, UINT8 ubInsertionCode ) { NOT_PORTED( "SearchForClosestSecondaryMapEdgepoint", "TileEngine/Map Edgepoints.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// TileEngine/Radar Screen.c

BOOLEAN InitRadarScreen( ) { NOT_PORTED( "InitRadarScreen", "TileEngine/Radar Screen.c" ); return( 0 ); }
void MoveRadarScreen( ) { NOT_PORTED( "MoveRadarScreen", "TileEngine/Radar Screen.c" ); }

// ---------------------------------------------------------------------------
// TileEngine/Render Fun.c

BOOLEAN InARoom( UINT16 sGridNo, UINT8 *pubRoomNo ) { NOT_PORTED( "InARoom", "TileEngine/Render Fun.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// TileEngine/SaveLoadMap.c

void AddWindowHitToMapTempFile( UINT32 uiMapIndex ) { NOT_PORTED( "AddWindowHitToMapTempFile", "TileEngine/SaveLoadMap.c" ); }
BOOLEAN LoadAllMapChangesFromMapTempFileAndApplyThem( ) { NOT_PORTED( "LoadAllMapChangesFromMapTempFileAndApplyThem", "TileEngine/SaveLoadMap.c" ); return( 0 ); }
BOOLEAN LoadRevealedStatusArrayFromRevealedTempFile() { NOT_PORTED( "LoadRevealedStatusArrayFromRevealedTempFile", "TileEngine/SaveLoadMap.c" ); return( 0 ); }
void SaveBloodSmellAndRevealedStatesFromMapToTempFile() { NOT_PORTED( "SaveBloodSmellAndRevealedStatesFromMapToTempFile", "TileEngine/SaveLoadMap.c" ); }
BOOLEAN SaveRevealedStatusArrayToRevealedTempFile( INT16 sSectorX, INT16 sSectorY, INT8 bSectorZ ) { NOT_PORTED( "SaveRevealedStatusArrayToRevealedTempFile", "TileEngine/SaveLoadMap.c" ); return( 0 ); }
BOOLEAN RemoveGraphicFromTempFile( UINT32 uiMapIndex, UINT16 usIndex, INT16 sSectorX, INT16 sSectorY, UINT8 ubSectorZ ) { NOT_PORTED( "RemoveGraphicFromTempFile", "TileEngine/SaveLoadMap.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// TileEngine/Shade Table Util.c

BOOLEAN DeleteShadeTableDir( ) { return( TRUE ); }
void DetermineRGBDistributionSettings( ) { NOT_PORTED( "DetermineRGBDistributionSettings", "TileEngine/Shade Table Util.c" ); }

// ---------------------------------------------------------------------------
// TileEngine/Smell.c

void DropBlood( SOLDIERTYPE * pSoldier, UINT8 ubStrength, INT8 bVisible ) { NOT_PORTED( "DropBlood", "TileEngine/Smell.c" ); }
void DropSmell( SOLDIERTYPE * pSoldier ) { NOT_PORTED( "DropSmell", "TileEngine/Smell.c" ); }

// ---------------------------------------------------------------------------
// TileEngine/SmokeEffects.c

void UpdateSmokeEffectGraphics( ) { }
INT32 NewSmokeEffect( INT16 sGridNo, UINT16 usItem, INT8 bLevel, UINT8 ubOwner ) { NOT_PORTED( "NewSmokeEffect", "TileEngine/SmokeEffects.c" ); return( 0 ); }
BOOLEAN LoadSmokeEffectsFromMapTempFile( INT16 sMapX, INT16 sMapY, INT8 bMapZ ) { NOT_PORTED( "LoadSmokeEffectsFromMapTempFile", "TileEngine/SmokeEffects.c" ); return( 0 ); }
BOOLEAN SaveSmokeEffectsToMapTempFile( INT16 sMapX, INT16 sMapY, INT8 bMapZ ) { NOT_PORTED( "SaveSmokeEffectsToMapTempFile", "TileEngine/SmokeEffects.c" ); return( 0 ); }
INT8 GetSmokeEffectOnTile( INT16 sGridNo, INT8 bLevel ) { NOT_PORTED( "GetSmokeEffectOnTile", "TileEngine/SmokeEffects.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// TileEngine/Tactical Placement GUI.c

BOOLEAN gfTacticalPlacementGUIActive = FALSE;
BOOLEAN gfTacticalPlacementGUIDirty = FALSE;
BOOLEAN gfValidLocationsChanged = FALSE;
BOOLEAN gfEnterTacticalPlacementGUI = FALSE;
void InitTacticalPlacementGUI() { NOT_PORTED( "InitTacticalPlacementGUI", "TileEngine/Tactical Placement GUI.c" ); }

// ---------------------------------------------------------------------------
// TileEngine/Tile Animation.c

ANITILE * CreateAnimationTile( ANITILE_PARAMS *pAniParams ) { NOT_PORTED( "CreateAnimationTile", "TileEngine/Tile Animation.c" ); return( NULL ); }
void UpdateAniTiles( ) { NOT_PORTED( "UpdateAniTiles", "TileEngine/Tile Animation.c" ); }
void DeleteAniTile( ANITILE *pAniTile ) { NOT_PORTED( "DeleteAniTile", "TileEngine/Tile Animation.c" ); }
void HideAniTile( ANITILE *pAniTile, BOOLEAN fHide ) { NOT_PORTED( "HideAniTile", "TileEngine/Tile Animation.c" ); }

// ---------------------------------------------------------------------------
// TileEngine/Tile Cache.c

void DeleteTileCache( ) { }
BOOLEAN InitTileCache( ) { return( TRUE ); }

// ---------------------------------------------------------------------------
// TileEngine/WorldDat.c

TILESET gTilesets[ NUM_TILESETS ];

// ---------------------------------------------------------------------------
// TileEngine/lighting.c

BOOLEAN InitLightingSystem( void ) { return( TRUE ); }
BOOLEAN ShutdownLightingSystem( void ) { return( TRUE ); }
BOOLEAN LightAddBaseLevel(UINT32 uiLightType, UINT8 iIntensity) { NOT_PORTED( "LightAddBaseLevel", "TileEngine/lighting.c" ); return( 0 ); }
BOOLEAN LightSetBaseLevel(UINT8 iIntensity) { NOT_PORTED( "LightSetBaseLevel", "TileEngine/lighting.c" ); return( 0 ); }
BOOLEAN LightSpritePower(INT32 iSprite, BOOLEAN fOn) { NOT_PORTED( "LightSpritePower", "TileEngine/lighting.c" ); return( 0 ); }
LIGHT_SPRITE	LightSprites[MAX_LIGHT_SPRITES];
BOOLEAN LightSubtractBaseLevel(UINT32 uiLightType, UINT8 iIntensity) { NOT_PORTED( "LightSubtractBaseLevel", "TileEngine/lighting.c" ); return( 0 ); }
UINT8						ubAmbientLightLevel=DEFAULT_SHADE_LEVEL;
BOOLEAN LightHideRays(INT16 iX, INT16 iY) { NOT_PORTED( "LightHideRays", "TileEngine/lighting.c" ); return( 0 ); }
BOOLEAN LightShowRays(INT16 iX, INT16 iY, BOOLEAN fReset) { NOT_PORTED( "LightShowRays", "TileEngine/lighting.c" ); return( 0 ); }
BOOLEAN ApplyTranslucencyToWalls(INT16 iX, INT16 iY) { NOT_PORTED( "ApplyTranslucencyToWalls", "TileEngine/lighting.c" ); return( 0 ); }
UINT16 CreateSoldierPaletteTables(SOLDIERTYPE *pSoldier, UINT32 uiType) { NOT_PORTED( "CreateSoldierPaletteTables", "TileEngine/lighting.c" ); return( 0 ); }
INT32 LightSpriteCreate(STR pName, UINT32 uiLightType) { NOT_PORTED( "LightSpriteCreate", "TileEngine/lighting.c" ); return( 0 ); }
BOOLEAN LightSpriteDestroy(INT32 iSprite) { NOT_PORTED( "LightSpriteDestroy", "TileEngine/lighting.c" ); return( 0 ); }
BOOLEAN LightSpriteFake(INT32 iSprite) { NOT_PORTED( "LightSpriteFake", "TileEngine/lighting.c" ); return( 0 ); }
BOOLEAN LightSpritePosition(INT32 iSprite, INT16 iX, INT16 iY) { NOT_PORTED( "LightSpritePosition", "TileEngine/lighting.c" ); return( 0 ); }
BOOLEAN LightSpriteRoofStatus(INT32 iSprite, BOOLEAN fOnRoof) { NOT_PORTED( "LightSpriteRoofStatus", "TileEngine/lighting.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// TileEngine/overhead map.c

BOOLEAN InOverheadMap( ) { return( FALSE ); }
BOOLEAN gfOverheadMapDirty = FALSE;

// ---------------------------------------------------------------------------
// TileEngine/physics.c

void CalculateLaunchItemParamsForThrow( SOLDIERTYPE *pSoldier, INT16 sGridNo, UINT8 ubLevel, INT16 sEndZ, OBJECTTYPE *pItem, INT8 bMissBy, UINT8 ubActionCode, UINT32 uiActionData ) { NOT_PORTED( "CalculateLaunchItemParamsForThrow", "TileEngine/physics.c" ); }
INT32 CreatePhysicalObject( OBJECTTYPE *pGameObj, real dLifeLength, real xPos, real yPos, real zPos, real xForce, real yForce, real zForce, UINT8 ubOwner, UINT8 ubActionCode, UINT32 uiActionData ) { NOT_PORTED( "CreatePhysicalObject", "TileEngine/physics.c" ); return( 0 ); }
REAL_OBJECT			ObjectSlots[ NUM_OBJECT_SLOTS ];
BOOLEAN CalculateLaunchItemChanceToGetThrough( SOLDIERTYPE *pSoldier, OBJECTTYPE *pItem, INT16 sGridNo, UINT8 ubLevel, INT16 sEndZ, INT16 *psFinalGridNo, BOOLEAN fArmed, INT8 *pbLevel, BOOLEAN fFromUI ) { NOT_PORTED( "CalculateLaunchItemChanceToGetThrough", "TileEngine/physics.c" ); return( 0 ); }
FLOAT CalculateLaunchItemAngle( SOLDIERTYPE *pSoldier, INT16 sGridNo, UINT8 ubHeight, real dForce, OBJECTTYPE *pItem, INT16 *psGridNo ) { NOT_PORTED( "CalculateLaunchItemAngle", "TileEngine/physics.c" ); return( 0 ); }
void RemoveAllPhysicsObjects( ) { NOT_PORTED( "RemoveAllPhysicsObjects", "TileEngine/physics.c" ); }

// ---------------------------------------------------------------------------
// TileEngine/renderworld.c

// The idle tactical viewport.
INT16 gsVIEWPORT_START_X = 0;

INT16 gsVIEWPORT_START_Y = 0;
INT16 gsVIEWPORT_END_Y = 360;
INT16 gsVIEWPORT_WINDOW_END_Y = 360;
INT16 gsVIEWPORT_WINDOW_START_Y = 0;
INT16 gsVIEWPORT_END_X = 640;
BOOLEAN gfIgnoreScrollDueToCenterAdjust = FALSE;
BOOLEAN gfRenderScroll = FALSE;
BOOLEAN gfScrollStart = FALSE;
INT16 gsScrollXIncrement;
INT16 gsScrollYIncrement;
INT32 guiScrollDirection;
UINT16 *gpZBuffer = NULL;
void RenderStaticWorldRect( INT16 sLeft, INT16 sTop, INT16 sRight, INT16 sBottom, BOOLEAN fDynamicsToo ) { NOT_PORTED( "RenderStaticWorldRect", "TileEngine/renderworld.c" ); }
void SetRenderFlags( UINT32 uiFlags ) { }
void RenderSetShadows(BOOLEAN fShadows) { NOT_PORTED( "RenderSetShadows", "TileEngine/renderworld.c" ); }
void SetRenderCenter( INT16 sNewX, INT16 sNewY ) { NOT_PORTED( "SetRenderCenter", "TileEngine/renderworld.c" ); }
INT16		gsRenderHeight = 0;

// ---------------------------------------------------------------------------
// TileEngine/structure.c

BOOLEAN DamageStructure( STRUCTURE * pStructure, UINT8 ubDamage, UINT8 ubReason, INT16 sGridNo, INT16 sX, INT16 sY, UINT8 ubOwner ) { NOT_PORTED( "DamageStructure", "TileEngine/structure.c" ); return( 0 ); }
STRUCTURE * FindStructureByID( INT16 sGridNo, UINT16 usStructureID ) { NOT_PORTED( "FindStructureByID", "TileEngine/structure.c" ); return( NULL ); }
INT8 GetStructureTargetHeight( INT16 sGridNo, BOOLEAN fOnRoof ) { NOT_PORTED( "GetStructureTargetHeight", "TileEngine/structure.c" ); return( 0 ); }
STRUCTURE * SwapStructureForPartner( INT16 sGridNo, STRUCTURE * pStructure ) { NOT_PORTED( "SwapStructureForPartner", "TileEngine/structure.c" ); return( NULL ); }
STRUCTURE * FindNextStructure( STRUCTURE * pStructure, UINT32 fFlags ) { NOT_PORTED( "FindNextStructure", "TileEngine/structure.c" ); return( NULL ); }
STRUCTURE * FindStructure( INT16 sGridNo, UINT32 fFlags ) { NOT_PORTED( "FindStructure", "TileEngine/structure.c" ); return( NULL ); }
BOOLEAN InternalOkayToAddStructureToWorld( INT16 sBaseGridNo, INT8 bLevel, DB_STRUCTURE_REF * pDBStructureRef, INT16 sExclusionID, BOOLEAN fIgnorePeople ) { NOT_PORTED( "InternalOkayToAddStructureToWorld", "TileEngine/structure.c" ); return( 0 ); }
BOOLEAN DeleteStructureFromWorld( STRUCTURE * pStructure ) { NOT_PORTED( "DeleteStructureFromWorld", "TileEngine/structure.c" ); return( 0 ); }
BOOLEAN OkayToAddStructureToWorld( INT16 sBaseGridNo, INT8 bLevel, DB_STRUCTURE_REF * pDBStructureRef, INT16 sExclusionID ) { NOT_PORTED( "OkayToAddStructureToWorld", "TileEngine/structure.c" ); return( 0 ); }
BOOLEAN AddZStripInfoToVObject( HVOBJECT hVObject, STRUCTURE_FILE_REF * pStructureFileRef, BOOLEAN fFromAnimation, INT16 sSTIStartIndex ) { NOT_PORTED( "AddZStripInfoToVObject", "TileEngine/structure.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// TileEngine/tiledef.c

UINT8 gubEncryptionArray2[ BASE_NUMBER_OF_ROTATION_ARRAYS * 3 ][ NEW_ROTATION_ARRAY_SIZE ] =
{
    {
    81,168,102,49,61,70,172,
    127,7,148,115,179,10,117,
    253,35,30,218,76,63,116,
    210,241,65,169,157,4,9,
    29,205,160,111,41,213,193,
    190,86,19,207,133,25,190,
    187,131,66,196,253,227,163
    },
    
    {
    236,81,128,26,96,137,92,
    120,243,71,33,141,55,2,
    185,185,187,33,230,72,146,
    143,226,21,110,155,226,150,
    111,124,165,242,4,76,201,
    34,223,227,29,202,119,86,
    172,219,8,121,183,148,142
    },
    
    {
    73,81,249,189,120,220,96,
    79,28,37,30,199,170,56,
    1,10,70,215,151,190,146,
    156,233,11,251,146,195,134,
    188,140,23,233,137,204,150,
    116,36,97,40,119,204,194,
    55,9,193,18,143,76,209
    },
    
    {
    143,200,80,50,154,231,247,
    140,225,72,226,136,2,99,
    209,182,82,146,128,49,3,
    98,101,196,95,136,85,3,
    81,37,131,9,251,79,209,
    101,128,157,238,229,205,178,
    49,161,141,101,175,48,2
    },
    
    {
    171,145,70,2,204,252,166,
    194,2,182,182,189,17,205,
    141,80,12,104,215,96,174,
    11,106,181,150,113,213,71,
    209,89,219,35,229,63,18,
    64,237,140,153,224,215,31,
    48,198,108,180,139,233,39
    },
    
    {
    31,60,240,131,203,6,32,
    206,137,249,244,36,8,39,
    38,142,11,77,76,18,200,
    76,210,138,106,198,130,22,
    37,178,76,18,233,77,149,
    77,28,47,186,126,72,234,
    254,158,97,10,162,58,93
    },
    
    {
    181,91,80,208,248,218,224,
    90,219,176,181,120,63,35,
    132,167,206,85,6,76,223,
    90,15,100,142,121,79,111,
    255,88,196,134,19,72,133,
    40,95,98,232,153,217,182,
    186,109,241,66,128,26,140
    },
    
    {
    225,112,22,157,253,52,123,
    209,31,7,165,18,48,83,
    190,53,154,87,188,199,251,
    248,185,48,164,93,44,22,
    165,77,239,88,148,21,155,
    115,203,231,20,170,83,100,
    222,204,57,83,39,241,126
    },
    
    {
    51,228,1,96,176,54,89,
    49,157,66,125,113,124,187,
    15,110,70,101,246,16,108,
    156,20,32,200,96,70,170,
    120,198,42,199,79,93,100,
    115,246,113,213,187,66,169,
    129,241,230,251,145,23,29
    },
    
    {
    101,67,67,78,108,22,58,
    97,212,30,230,190,142,195,
    243,169,75,210,61,248,180,
    47,75,218,191,5,154,172,
    19,204,224,123,244,251,1,
    94,192,187,249,33,79,120,
    115,109,88,173,40,7,61
    },
    
    {
    178,239,46,52,245,141,192,
    77,114,7,54,78,179,195,
    12,213,79,16,184,192,27,
    100,195,74,5,1,15,226,
    223,50,245,39,244,230,85,
    8,196,217,18,128,187,251,
    52,225,65,96,62,49,239
    },
    
    {
    94,190,122,81,36,204,171,
    249,104,120,214,89,133,203,
    103,19,163,117,53,59,48,
    182,240,91,101,160,234,121,
    1,78,151,26,3,28,228,
    130,138,137,188,21,167,198,
    197,34,63,165,195,11,206
    },
    
    {
    220,164,4,55,94,159,83,
    86,186,109,101,150,60,4,
    146,58,195,221,221,148,11,
    50,155,232,95,39,71,37,
    106,104,102,59,34,41,206,
    61,129,242,45,11,12,85,
    27,184,210,214,165,106,238
    },
    
    {
    44,151,227,47,39,93,122,
    237,91,225,164,198,235,53,
    226,36,124,86,57,94,185,
    251,231,101,120,178,168,162,
    218,38,34,33,126,235,196,
    151,30,175,212,103,170,17,
    208,48,75,16,231,10,66
    },
    
    {
    90,201,253,44,89,120,222,
    145,82,80,6,63,114,22,
    37,106,33,40,177,4,112,
    152,9,70,250,103,229,235,
    22,147,65,5,164,55,48,
    233,103,112,216,69,34,63,
    31,159,108,38,14,111,132
    },
    
    {
    170,177,43,7,140,86,71,
    207,205,235,155,239,88,129,
    53,6,111,139,249,208,172,
    252,34,88,175,213,251,129,
    86,54,242,107,142,144,79,
    96,161,29,171,196,16,17,
    143,205,207,201,47,88,10
    },
    
    {
    112,203,199,48,59,153,46,
    130,221,189,166,213,63,67,
    50,190,21,148,242,238,113,
    94,28,228,234,100,103,187,
    95,53,124,69,6,55,6,
    39,204,11,231,64,176,183,
    86,248,21,152,62,205,200
    },
    
    {
    133,189,180,176,46,27,167,
    213,33,253,7,209,112,92,
    8,60,122,206,229,50,184,
    207,25,142,34,149,64,234,
    16,252,247,255,22,70,90,
    126,212,16,93,248,50,89,
    194,248,244,230,224,203,62
    },
    
    {
    234,231,52,206,57,230,130,
    158,240,79,58,175,226,31,
    213,160,154,113,199,241,84,
    178,66,108,201,41,240,188,
    24,9,50,145,172,208,226,
    100,127,42,93,55,123,245,
    197,102,110,206,48,234,81
    },
    
    {
    176,193,13,70,253,101,15,
    39,156,34,168,239,92,185,
    235,239,109,151,115,6,12,
    184,92,210,40,152,12,36,
    57,183,30,136,247,232,152,
    77,59,225,190,208,165,59,
    133,118,100,111,45,20,177
    },
    
    {
    242,224,56,94,247,232,26,
    5,5,92,145,57,226,205,
    229,79,2,235,214,16,252,
    135,176,247,51,4,190,78,
    45,155,6,184,220,121,136,
    151,66,29,253,210,166,255,
    75,82,234,246,152,230,26
    },
    
    {
    71,92,199,196,224,54,108,
    71,191,224,240,145,231,54,
    198,135,241,115,219,139,162,
    178,253,95,131,237,175,212,
    251,85,23,132,211,92,89,
    14,166,88,5,254,58,254,
    204,5,41,160,72,105,230
    },
    
    {
    122,240,140,138,243,30,90,
    95,32,36,108,168,91,94,
    223,161,93,96,118,32,153,
    235,41,222,65,8,181,221,
    196,207,70,218,41,74,198,
    79,6,240,9,240,142,41,
    69,48,113,102,15,168,239
    },
    
    {
    33,100,248,1,115,220,254,
    216,113,156,238,175,27,36,
    61,20,255,131,209,181,91,
    40,126,238,227,186,46,228,
    253,64,201,169,138,5,71,
    30,20,119,212,255,127,121,
    170,240,13,84,96,212,210
    },
    
    {
    213,91,87,107,184,54,252,
    30,240,165,139,29,230,205,
    42,49,78,136,10,113,160,
    132,246,82,211,200,164,178,
    112,128,15,43,150,157,197,
    88,7,48,126,75,210,2,
    196,228,191,100,25,80,254
    },
    
    {
    161,100,85,71,23,7,176,
    250,104,108,62,88,195,110,
    27,102,177,102,127,163,105,
    65,133,21,24,117,155,208,
    39,37,206,154,225,85,176,
    161,128,129,8,6,18,114,
    12,53,53,165,90,177,26
    },
    
    {
    36,101,106,199,26,144,50,
    33,13,177,101,149,6,56,
    112,251,141,157,46,152,191,
    112,214,180,104,160,119,202,
    112,75,167,190,116,185,126,
    27,229,214,110,194,128,191,
    19,24,123,193,148,15,69
    },
    
    {
    94,179,36,34,168,18,167,
    136,168,214,94,144,245,66,
    241,83,82,74,25,138,106,
    213,7,78,133,181,254,75,
    73,230,160,60,93,65,204,
    19,24,42,169,150,246,86,
    182,211,11,68,108,69,44
    },
    
    {
    127,97,243,9,60,97,125,
    234,114,130,69,83,11,157,
    186,44,46,37,4,205,85,
    226,218,134,60,127,11,227,
    55,80,85,109,26,120,25,
    19,60,173,155,255,182,196,
    64,12,112,91,145,131,23
    },
    
    {
    166,108,127,147,227,40,125,
    27,76,18,129,108,39,24,
    100,92,205,245,147,59,47,
    190,251,54,204,28,72,76,
    151,24,71,228,181,206,140,
    172,161,216,38,201,154,203,
    141,252,226,169,135,208,183
    },
    
    {
    143,63,98,145,133,62,237,
    139,191,134,154,119,47,128,
    196,154,179,252,48,125,206,
    245,106,207,37,87,203,218,
    175,115,73,116,243,111,167,
    231,22,81,34,216,26,234,
    36,136,62,97,46,137,172
    },
    
    {
    125,118,61,116,135,101,54,
    15,215,129,210,84,238,226,
    43,56,40,197,174,30,226,
    95,117,34,65,115,192,53,
    67,222,155,83,103,157,18,
    188,158,107,3,133,177,144,
    242,76,231,253,233,120,19
    },
    
    {
    65,199,211,202,123,9,216,
    255,223,125,141,168,222,211,
    71,184,143,146,32,40,117,
    82,140,45,50,203,212,115,
    70,166,219,132,100,127,245,
    11,146,38,66,68,135,130,
    71,59,123,29,51,25,249
    },
    
    {
    190,161,56,194,42,46,58,
    104,89,177,209,173,64,141,
    117,68,136,202,201,9,67,
    112,209,78,255,233,204,77,
    72,199,213,85,252,204,10,
    221,117,125,115,252,250,46,
    101,111,125,194,139,186,255
    },
    
    {
    31,86,139,193,121,21,227,
    136,133,87,49,18,190,230,
    224,29,177,1,149,9,151,
    24,129,123,31,191,15,12,
    186,16,109,103,75,43,16,
    233,124,37,188,28,178,253,
    78,27,215,234,165,87,234
    },
    
    {
    170,4,161,157,18,78,11,
    223,148,86,130,184,244,199,
    171,43,229,209,235,160,189,
    23,30,145,9,19,238,221,
    41,113,74,156,184,137,226,
    186,241,135,67,86,193,87,
    95,11,215,251,31,39,80
    },
    
    {
    85,223,21,67,248,93,201,
    234,55,255,161,143,221,252,
    110,10,206,90,36,240,21,
    39,237,78,109,10,6,248,
    7,125,44,88,104,198,17,
    195,47,15,140,61,184,167,
    251,182,72,224,147,159,196
    },
    
    {
    123,19,239,168,30,154,104,
    60,207,7,69,172,234,176,
    23,31,137,211,242,79,208,
    145,194,222,40,205,220,218,
    202,197,167,163,162,203,119,
    188,250,215,100,172,230,115,
    79,119,241,177,204,213,247
    },
    
    {
    164,47,183,166,25,101,55,
    173,255,232,132,251,73,117,
    235,22,152,184,146,245,171,
    192,242,110,184,81,188,135,
    183,224,50,201,210,124,141,
    254,235,54,153,73,133,105,
    251,27,228,131,103,255,205
    },
    
    {
    141,53,177,160,37,136,109,
    76,46,150,5,207,226,32,
    160,180,136,191,175,88,111,
    36,245,86,149,192,56,237,
    119,37,117,196,117,115,54,
    203,93,49,208,170,113,233,
    46,143,140,211,5,170,166
    },
    
    {
    2,245,56,116,61,150,114,
    76,28,201,61,29,126,115,
    226,153,233,246,200,95,246,
    112,88,77,97,48,22,186,
    203,102,27,213,211,119,235,
    204,147,244,229,21,29,175,
    52,103,21,222,146,203,247
    },
    
    {
    203,187,75,44,10,228,157,
    113,156,9,120,202,29,117,
    184,122,64,90,44,31,194,
    191,30,155,50,190,115,208,
    130,69,132,201,246,81,100,
    108,67,226,228,85,112,150,
    243,222,107,49,158,2,199
    },
    
    {
    243,107,29,155,25,62,54,
    254,77,132,226,20,121,227,
    78,33,189,27,153,172,240,
    78,17,13,117,133,92,119,
    205,123,66,233,177,141,20,
    2,21,244,85,47,218,7,
    194,47,175,180,65,92,188
    },
    
    {
    3,223,186,179,171,112,64,
    226,172,223,83,208,235,215,
    235,20,187,212,96,218,104,
    41,66,233,141,50,89,115,
    102,35,34,147,219,175,203,
    216,121,7,60,166,18,77,
    246,202,53,41,124,33,72
    },
    
    {
    115,8,155,105,168,30,132,
    213,57,253,89,18,62,83,
    13,138,197,40,21,218,47,
    156,13,133,209,66,82,67,
    99,176,107,172,80,52,146,
    108,148,19,61,193,41,114,
    250,121,164,57,125,29,35
    },
    
    {
    252,37,152,15,100,236,254,
    226,253,7,172,123,6,10,
    139,17,7,254,146,114,216,
    45,95,154,241,252,4,47,
    134,193,201,19,97,207,39,
    144,254,165,157,60,218,144,
    173,48,97,157,173,165,139
    },
    
    {
    43,160,148,141,246,225,109,
    162,9,196,127,84,62,238,
    41,82,224,161,103,65,28,
    169,227,113,157,43,7,17,
    78,6,67,179,102,7,16,
    186,197,164,203,143,211,114,
    255,34,222,17,63,184,47
    },
    
    {
    202,17,101,190,148,37,65,
    227,178,78,200,202,174,105,
    90,13,220,198,78,74,44,
    37,172,23,111,225,219,23,
    223,119,96,149,12,206,14,
    131,243,148,179,37,120,26,
    168,77,232,223,65,125,224
    },
    
    {
    95,160,190,37,50,215,151,
    196,31,209,227,48,62,1,
    249,123,173,73,232,137,16,
    25,39,88,73,51,149,31,
    178,19,34,120,74,112,230,
    97,243,213,31,34,121,189,
    200,255,68,57,75,208,129
    },
    
    {
    135,244,60,186,169,184,217,
    128,88,234,225,59,98,108,
    180,189,228,11,222,179,81,
    129,225,122,192,210,117,133,
    142,124,112,228,166,55,29,
    3,133,178,40,47,107,31,
    237,22,170,212,75,186,142
    },
    
    {
    254,191,1,222,153,4,115,
    100,149,222,68,112,139,102,
    61,231,195,98,156,181,242,
    24,137,44,136,34,43,76,
    219,155,8,100,28,81,181,
    252,75,50,126,154,46,177,
    11,53,126,99,180,248,57
    },
    
    {
    109,132,42,96,40,141,189,
    8,138,168,147,13,172,54,
    196,69,7,241,14,128,187,
    124,187,63,140,172,27,97,
    195,63,235,191,196,254,187,
    234,123,1,174,6,88,6,
    177,247,45,156,120,226,125
    },
    
    {
    30,95,46,155,25,137,245,
    52,68,72,74,137,152,60,
    3,26,152,42,137,223,113,
    244,114,229,1,192,53,115,
    90,174,232,119,234,38,77,
    114,195,46,6,151,52,203,
    85,96,69,205,58,68,39
    },
    
    {
    30,59,201,53,236,197,180,
    160,196,103,128,88,254,209,
    225,82,124,227,135,183,59,
    172,203,39,154,168,155,144,
    235,35,68,198,41,8,87,
    105,92,255,110,51,167,55,
    248,69,103,157,208,146,105
    },
    
    {
    249,205,245,168,172,15,16,
    148,112,53,141,74,5,64,
    218,194,253,75,243,113,168,
    228,80,59,85,44,153,81,
    216,126,55,215,165,220,72,
    217,83,199,41,128,227,208,
    24,3,173,137,18,75,53
    },
    
    {
    21,130,191,209,19,213,58,
    123,18,147,139,147,81,14,
    156,255,245,64,150,115,131,
    244,12,61,185,211,155,114,
    151,96,11,203,200,138,71,
    17,26,234,71,106,73,60,
    76,106,210,50,115,45,2
    },
    
    {
    55,17,107,248,62,204,196,
    224,45,253,50,10,2,51,
    233,34,73,107,137,68,253,
    235,235,24,99,52,125,184,
    3,3,88,146,80,226,29,
    5,25,66,196,226,87,125,
    83,169,124,218,190,135,197
    },  
};

BOOLEAN GetTileType( UINT16 usIndex, UINT32 *puiType ) { NOT_PORTED( "GetTileType", "TileEngine/tiledef.c" ); return( 0 ); }
BOOLEAN GetTileIndexFromTypeSubIndex( UINT32 uiCheckType, UINT16 usSubIndex, UINT16 *pusTileIndex ) { NOT_PORTED( "GetTileIndexFromTypeSubIndex", "TileEngine/tiledef.c" ); return( 0 ); }
BOOLEAN GetTileFlags( UINT16 usIndex, UINT32 *puiFlags ) { NOT_PORTED( "GetTileFlags", "TileEngine/tiledef.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// TileEngine/worlddef.c

void DeinitializeWorld( ) { }
BOOLEAN InitializeWorld( ) { NOT_PORTED( "InitializeWorld", "TileEngine/worlddef.c" ); return( TRUE ); }
void TrashWorld( void ) { NOT_PORTED( "TrashWorld", "TileEngine/worlddef.c" ); }
BOOLEAN FloorAtGridNo( UINT32 iMapIndex ) { NOT_PORTED( "FloorAtGridNo", "TileEngine/worlddef.c" ); return( 0 ); }
void InitLoadedWorld( ) { NOT_PORTED( "InitLoadedWorld", "TileEngine/worlddef.c" ); }
void SetLoadOverrideParams( BOOLEAN fForceLoad, BOOLEAN fForceFile, CHAR8 *zLoadName ) { NOT_PORTED( "SetLoadOverrideParams", "TileEngine/worlddef.c" ); }
BOOLEAN LoadWorld( UINT8 *puiFilename ) { NOT_PORTED( "LoadWorld", "TileEngine/worlddef.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// TileEngine/worldman.c

void SetTreeTopStateForMap( ) { }
UINT8 WhoIsThere2( INT16 sGridNo, INT8 bLevel ) { NOT_PORTED( "WhoIsThere2", "TileEngine/worldman.c" ); return( 0 ); }
BOOLEAN AddOnRoofToHead( UINT32 iMapIndex, UINT16 usIndex ) { NOT_PORTED( "AddOnRoofToHead", "TileEngine/worldman.c" ); return( 0 ); }
BOOLEAN AddTopmostToHead( UINT32 iMapIndex, UINT16 usIndex ) { NOT_PORTED( "AddTopmostToHead", "TileEngine/worldman.c" ); return( 0 ); }
BOOLEAN RemoveOnRoof( UINT32 iMapIndex, UINT16 usIndex ) { NOT_PORTED( "RemoveOnRoof", "TileEngine/worldman.c" ); return( 0 ); }
BOOLEAN RemoveTopmost( UINT32 iMapIndex, UINT16 usIndex ) { NOT_PORTED( "RemoveTopmost", "TileEngine/worldman.c" ); return( 0 ); }
BOOLEAN AddMercStructureInfoFromAnimSurface( INT16 sGridNo, SOLDIERTYPE *pSoldier, UINT16 usAnimSurface, UINT16 usAnimState ) { NOT_PORTED( "AddMercStructureInfoFromAnimSurface", "TileEngine/worldman.c" ); return( 0 ); }
BOOLEAN AddMercToHead( UINT32 iMapIndex, SOLDIERTYPE *pSoldier, BOOLEAN fAddStructInfo ) { NOT_PORTED( "AddMercToHead", "TileEngine/worldman.c" ); return( 0 ); }
LEVELNODE * AddRoofToTail( UINT32 iMapIndex, UINT16 usIndex ) { NOT_PORTED( "AddRoofToTail", "TileEngine/worldman.c" ); return( NULL ); }
UINT8 GetTerrainType( INT16 sGridNo ) { NOT_PORTED( "GetTerrainType", "TileEngine/worldman.c" ); return( 0 ); }
BOOLEAN IndexExistsInRoofLayer( INT16 sGridNo, UINT16 usIndex ) { NOT_PORTED( "IndexExistsInRoofLayer", "TileEngine/worldman.c" ); return( 0 ); }
BOOLEAN OKToAddMercToWorld( SOLDIERTYPE *pSoldier, INT8 bDirection ) { NOT_PORTED( "OKToAddMercToWorld", "TileEngine/worldman.c" ); return( 0 ); }
BOOLEAN RemoveMerc( UINT32 iMapIndex, SOLDIERTYPE *pSoldier, BOOLEAN fPlaceHolder ) { NOT_PORTED( "RemoveMerc", "TileEngine/worldman.c" ); return( 0 ); }
BOOLEAN RemoveRoof( UINT32 iMapIndex, UINT16 usIndex ) { NOT_PORTED( "RemoveRoof", "TileEngine/worldman.c" ); return( 0 ); }
BOOLEAN UpdateMercStructureInfo( SOLDIERTYPE *pSoldier ) { NOT_PORTED( "UpdateMercStructureInfo", "TileEngine/worldman.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// Utils/Animated ProgressBar.c

void RenderProgressBar( UINT8 ubID, UINT32 uiPercentage ) { NOT_PORTED( "RenderProgressBar", "Utils/Animated ProgressBar.c" ); }
void CreateLoadingScreenProgressBar() { NOT_PORTED( "CreateLoadingScreenProgressBar", "Utils/Animated ProgressBar.c" ); }
void RemoveLoadingScreenProgressBar() { NOT_PORTED( "RemoveLoadingScreenProgressBar", "Utils/Animated ProgressBar.c" ); }

// ---------------------------------------------------------------------------
// Utils/Event Manager.c

BOOLEAN InitializeEventManager( ) { return( TRUE ); }
BOOLEAN ShutdownEventManager( ) { return( TRUE ); }
BOOLEAN AddEvent( UINT32 uiEvent, UINT16 usDelay, PTR pEventData, UINT32 uiDataSize, UINT8 ubQueueID ) { NOT_PORTED( "AddEvent", "Utils/Event Manager.c" ); return( 0 ); }
UINT32 EventQueueSize( UINT8 ubQueueID ) { NOT_PORTED( "EventQueueSize", "Utils/Event Manager.c" ); return( 0 ); }
BOOLEAN FreeEvent( EVENT *pEvent ) { NOT_PORTED( "FreeEvent", "Utils/Event Manager.c" ); return( 0 ); }
BOOLEAN PeekEvent( EVENT **ppEvent, UINT32 uiIndex , UINT8 ubQueueID ) { NOT_PORTED( "PeekEvent", "Utils/Event Manager.c" ); return( 0 ); }
BOOLEAN RemoveEvent( EVENT **ppEvent, UINT32 uiIndex, UINT8 ubQueueID ) { NOT_PORTED( "RemoveEvent", "Utils/Event Manager.c" ); return( 0 ); }

// ---------------------------------------------------------------------------
// Utils/MapUtility.c

UINT32 MapUtilScreenShutdown( void );

// ---------------------------------------------------------------------------
// Utils/PopUpBox.c

void AddMonoString(INT32 *hStringHandle, STR16 pString) { NOT_PORTED( "AddMonoString", "Utils/PopUpBox.c" ); }
BOOLEAN CreatePopUpBox(INT32 *phBoxHandle, SGPRect Dimensions, SGPPoint Position, UINT32 uiFlags) { NOT_PORTED( "CreatePopUpBox", "Utils/PopUpBox.c" ); return( 0 ); }
UINT32 GetBoxFont( INT32 hBoxHandle ) { NOT_PORTED( "GetBoxFont", "Utils/PopUpBox.c" ); return( 0 ); }
void GetBoxPosition( INT32 hBoxHandle, SGPPoint *Position ) { NOT_PORTED( "GetBoxPosition", "Utils/PopUpBox.c" ); }
BOOLEAN GetBoxShadeFlag( INT32 hBoxHandle, INT32 iLineNumber ) { NOT_PORTED( "GetBoxShadeFlag", "Utils/PopUpBox.c" ); return( 0 ); }
void GetBoxSize( INT32 hBoxHandle, SGPRect *Dimensions ) { NOT_PORTED( "GetBoxSize", "Utils/PopUpBox.c" ); }
UINT32 GetLineSpace( INT32 hBoxHandle ) { NOT_PORTED( "GetLineSpace", "Utils/PopUpBox.c" ); return( 0 ); }
UINT32 GetNumberOfLinesOfTextInBox( INT32 hBoxHandle ) { NOT_PORTED( "GetNumberOfLinesOfTextInBox", "Utils/PopUpBox.c" ); return( 0 ); }
UINT32 GetTopMarginSize( INT32 hBoxHandle ) { NOT_PORTED( "GetTopMarginSize", "Utils/PopUpBox.c" ); return( 0 ); }
void HideBox(INT32 hBoxHandle) { NOT_PORTED( "HideBox", "Utils/PopUpBox.c" ); }
void HighLightBoxLine( INT32 hBoxHandle, INT32 iLineNumber ) { NOT_PORTED( "HighLightBoxLine", "Utils/PopUpBox.c" ); }
BOOLEAN IsBoxShown( UINT32 uiHandle ) { NOT_PORTED( "IsBoxShown", "Utils/PopUpBox.c" ); return( 0 ); }
void MarkAllBoxesAsAltered( void ) { NOT_PORTED( "MarkAllBoxesAsAltered", "Utils/PopUpBox.c" ); }
void RemoveBox(INT32 hBoxHandle) { NOT_PORTED( "RemoveBox", "Utils/PopUpBox.c" ); }
void ResizeBoxToText(INT32 hBoxHandle) { NOT_PORTED( "ResizeBoxToText", "Utils/PopUpBox.c" ); }
void SecondaryShadeStringInBox( INT32 hBoxHandle, INT32 iLineNumber ) { NOT_PORTED( "SecondaryShadeStringInBox", "Utils/PopUpBox.c" ); }
void SetBackGroundSurface(INT32 hBoxHandle, INT32 iBackGroundSurfaceIndex) { NOT_PORTED( "SetBackGroundSurface", "Utils/PopUpBox.c" ); }
void SetBorderType(INT32 hBoxHandle, INT32 iBorderObjectIndex) { NOT_PORTED( "SetBorderType", "Utils/PopUpBox.c" ); }
void SetBoxBackground(INT32 hBoxHandle, UINT8 ubColor) { NOT_PORTED( "SetBoxBackground", "Utils/PopUpBox.c" ); }
void SetBoxBuffer(INT32 hBoxHandle, UINT32 uiBuffer) { NOT_PORTED( "SetBoxBuffer", "Utils/PopUpBox.c" ); }
void SetBoxFont(INT32 hBoxHandle, UINT32 uiFont) { NOT_PORTED( "SetBoxFont", "Utils/PopUpBox.c" ); }
void SetBoxForeground(INT32 hBoxHandle, UINT8 ubColor) { NOT_PORTED( "SetBoxForeground", "Utils/PopUpBox.c" ); }
void SetBoxHighLight(INT32 hBoxHandle, UINT8 ubColor) { NOT_PORTED( "SetBoxHighLight", "Utils/PopUpBox.c" ); }
void SetBoxLineForeground( INT32 iBox, INT32 iStringValue, UINT8 ubColor ) { NOT_PORTED( "SetBoxLineForeground", "Utils/PopUpBox.c" ); }
void SetBoxPosition( INT32 hBoxHandle,SGPPoint Position ) { NOT_PORTED( "SetBoxPosition", "Utils/PopUpBox.c" ); }
void SetBoxSecondaryShade( INT32 iBox, UINT8 ubColor ) { NOT_PORTED( "SetBoxSecondaryShade", "Utils/PopUpBox.c" ); }
void SetBoxShade(INT32 hBoxHandle, UINT8 ubColor) { NOT_PORTED( "SetBoxShade", "Utils/PopUpBox.c" ); }
void SetCurrentBox(INT32 hBoxHandle) { NOT_PORTED( "SetCurrentBox", "Utils/PopUpBox.c" ); }
void SetLineSpace(INT32 hBoxHandle, UINT32 uiLineSpace) { NOT_PORTED( "SetLineSpace", "Utils/PopUpBox.c" ); }
void SetMargins(INT32 hBoxHandle, UINT32 uiLeft, UINT32 uiTop, UINT32 uiBottom, UINT32 uiRight) { NOT_PORTED( "SetMargins", "Utils/PopUpBox.c" ); }
void ShadeStringInBox( INT32 hBoxHandle, INT32 iLineNumber ) { NOT_PORTED( "ShadeStringInBox", "Utils/PopUpBox.c" ); }
void ShowBox(INT32 hBoxHandle) { NOT_PORTED( "ShowBox", "Utils/PopUpBox.c" ); }
void UnHighLightBox(INT32 hBoxHandle) { NOT_PORTED( "UnHighLightBox", "Utils/PopUpBox.c" ); }
void UnHighLightLine(INT32 hStringHandle) { NOT_PORTED( "UnHighLightLine", "Utils/PopUpBox.c" ); }
void UnSecondaryShadeStringInBox( INT32 hBoxHandle, INT32 iLineNumber ) { NOT_PORTED( "UnSecondaryShadeStringInBox", "Utils/PopUpBox.c" ); }
void UnShadeStringInBox( INT32 hBoxHandle, INT32 iLineNumber ) { NOT_PORTED( "UnShadeStringInBox", "Utils/PopUpBox.c" ); }

// ---------------------------------------------------------------------------
// gamescreen.c

void EnterTacticalScreen( ) { NOT_PORTED( "EnterTacticalScreen", "gamescreen.c" ); }
void FadeInGameScreen( ) { NOT_PORTED( "FadeInGameScreen", "gamescreen.c" ); }
void InternalLeaveTacticalScreen( UINT32 uiNewScreen ) { NOT_PORTED( "InternalLeaveTacticalScreen", "gamescreen.c" ); }
void SetRenderHook( RENDER_HOOK pRenderOverride ) { NOT_PORTED( "SetRenderHook", "gamescreen.c" ); }
void EndModalTactical( ) { NOT_PORTED( "EndModalTactical", "gamescreen.c" ); }
void EnterModalTactical( INT8 bMode ) { NOT_PORTED( "EnterModalTactical", "gamescreen.c" ); }
void UpdateTeamPanelAssignments( ) { NOT_PORTED( "UpdateTeamPanelAssignments", "gamescreen.c" ); }
MODAL_HOOK		gModalDoneCallback;
BOOLEAN		gfTacticalDoHeliRun = FALSE;
void FadeOutGameScreen( ) { NOT_PORTED( "FadeOutGameScreen", "gamescreen.c" ); }
void LeaveTacticalScreen( UINT32 uiNewScreen ) { NOT_PORTED( "LeaveTacticalScreen", "gamescreen.c" ); }
