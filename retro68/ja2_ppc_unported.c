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

UNPORTED_SCREEN( AniEditScreen, ANIEDIT_SCREEN, "aniviewscreen.c" )

// ---------------------------------------------------------------------------
// Test hook for ja2_autotest.c ("landed"): what gamescreen.c does when the

// player first enters the tactical screen after the helicopter drop. Until
// Phase 4 the laptop is never left, so DidGameJustStart() would stay TRUE for
// the whole game, and every later hire would get the first-day arrival time
// (day 1, 07:00) instead of the next day.

void JA2PPCTestLanded( void )
{
	gTacticalStatus.fDidGameJustStart = FALSE;
}

// After the autotest's "warp": the time passed as in the map screen's time
// compression, where the mercs' quotes (arrival, contract) are spoken. The
// laptop only runs the dialogue queue on the AIM and M.E.R.C. pages, so a
// quote started during the warp would freeze half drawn over the laptop.
// Entering the laptop from the map screen stops any speech (laptop.c,
// EnterLaptop); do that and drop what is still queued.

void JA2PPCTestAfterWarp( void )
{
	EmptyDialogueQueue( );
	StopAnyCurrentlyTalkingSpeech( );
	HandleDialogue( );
}

// Test hooks for the autotest commands "check", "waitcheck", "state" and
// "click_at" (Phase 4): a few numbers of the tactical state and the screen
// position of a soldier or a gridno, so scripts can click on the enemy or a
// tile and check what happened instead of relying on fixed coordinates.

#include "Soldier Find.h"
#include "World Items.h"

static SOLDIERTYPE *JA2PPCTestMerc( void )
{
	if ( gusSelectedSoldier == NOBODY )
	{
		return( NULL );
	}
	return( MercPtrs[ gusSelectedSoldier ] );
}

static BOOLEAN JA2PPCTestAlive( SOLDIERTYPE *pSoldier )
{
	return( pSoldier->bActive && pSoldier->bInSector && pSoldier->bLife > 0 );
}

void GetSoldierScreenRect( SOLDIERTYPE *pSoldier, SGPRect *pRect );

// The point a click on the soldier should hit: the upper body.
static void JA2PPCTestSoldierPoint( SOLDIERTYPE *pSoldier, int *piX, int *piY )
{
	SGPRect aRect;

	GetSoldierScreenRect( pSoldier, &aRect );
	*piX = ( aRect.iLeft + aRect.iRight ) / 2;
	*piY = aRect.iTop + ( aRect.iBottom - aRect.iTop ) * 2 / 5;
}

// The living enemy nearest to the selected merc; only seen ones if fSeen,
// only ones inside the tactical viewport if fOnScreen (a click outside it
// scrolls the map instead).
static SOLDIERTYPE *JA2PPCTestEnemy( BOOLEAN fSeen, BOOLEAN fOnScreen )
{
	SOLDIERTYPE *pMerc = JA2PPCTestMerc( ), *pBest = NULL;
	INT32 iID, iBest = 0x7fffffff;

	for ( iID = gTacticalStatus.Team[ ENEMY_TEAM ].bFirstID; iID <= gTacticalStatus.Team[ ENEMY_TEAM ].bLastID; iID++ )
	{
		SOLDIERTYPE *pSoldier = MercPtrs[ iID ];
		INT32 iDist;

		if ( !JA2PPCTestAlive( pSoldier ) || ( fSeen && pSoldier->bVisible != TRUE ) )
		{
			continue;
		}
		if ( fOnScreen )
		{
			int iX, iY;

			JA2PPCTestSoldierPoint( pSoldier, &iX, &iY );
			if ( iX < gsVIEWPORT_START_X + 4 || iX >= gsVIEWPORT_END_X - 4 ||
				iY < gsVIEWPORT_WINDOW_START_Y + 4 || iY >= gsVIEWPORT_WINDOW_END_Y - 4 )
			{
				continue;
			}
		}
		iDist = pMerc ? PythSpacesAway( pMerc->sGridNo, pSoldier->sGridNo ) : 0;
		if ( iDist < iBest )
		{
			iBest = iDist;
			pBest = pSoldier;
		}
	}
	return( pBest );
}

int JA2PPCTestQuery( const char *pKey, long *plValue )
{
	SOLDIERTYPE *pMerc = JA2PPCTestMerc( ), *pEnemy;
	INT32 iID;
	long lCount = 0;

	if ( strcmp( pKey, "turnbased" ) == 0 )
	{
		*plValue = ( gTacticalStatus.uiFlags & TURNBASED ) && ( gTacticalStatus.uiFlags & INCOMBAT );
		return( 1 );
	}
	if ( strcmp( pKey, "ui_mode" ) == 0 )
	{
		*plValue = gCurrentUIMode;
		return( 1 );
	}
	if ( strcmp( pKey, "msgbox" ) == 0 )
	{
		*plValue = guiCurrentScreen == MSG_BOX_SCREEN;
		return( 1 );
	}
	// The AI's turn is over, or it waits for an answer in a message box
	// (the enemy's surrender offer).
	if ( strcmp( pKey, "player_or_box" ) == 0 )
	{
		*plValue = gTacticalStatus.ubCurrentTeam == gbPlayerNum || guiCurrentScreen == MSG_BOX_SCREEN;
		return( 1 );
	}
	// Map ambience records (birds, wind...), active light sprites, the
	// ambient light level (lower is brighter).
	if ( strcmp( pKey, "ambients" ) == 0 )
	{
		*plValue = gsNumAmbData;
		return( 1 );
	}
	if ( strcmp( pKey, "lights" ) == 0 )
	{
		for ( iID = 0; iID < MAX_LIGHT_SPRITES; iID++ )
		{
			lCount += ( LightSprites[ iID ].uiFlags & LIGHT_SPR_ACTIVE ) != 0;
		}
		*plValue = lCount;
		return( 1 );
	}
	if ( strcmp( pKey, "light_level" ) == 0 )
	{
		*plValue = LightGetAmbient( );
		return( 1 );
	}
	if ( strcmp( pKey, "team" ) == 0 )
	{
		*plValue = gTacticalStatus.ubCurrentTeam;
		return( 1 );
	}
	if ( strcmp( pKey, "minutes" ) == 0 )
	{
		*plValue = (long)GetWorldTotalMin( );
		return( 1 );
	}
	if ( strcmp( pKey, "world_items" ) == 0 )
	{
		*plValue = (long)guiNumWorldItems;
		return( 1 );
	}
	if ( strcmp( pKey, "enemies" ) == 0 || strcmp( pKey, "enemies_seen" ) == 0 || strcmp( pKey, "enemy_life" ) == 0 )
	{
		for ( iID = gTacticalStatus.Team[ ENEMY_TEAM ].bFirstID; iID <= gTacticalStatus.Team[ ENEMY_TEAM ].bLastID; iID++ )
		{
			SOLDIERTYPE *pSoldier = MercPtrs[ iID ];

			if ( !JA2PPCTestAlive( pSoldier ) )
			{
				continue;
			}
			if ( strcmp( pKey, "enemy_life" ) == 0 )
			{
				lCount += pSoldier->bLife;
			}
			else if ( strcmp( pKey, "enemies" ) == 0 || pSoldier->bVisible == TRUE )
			{
				lCount++;
			}
		}
		*plValue = lCount;
		return( 1 );
	}
	if ( strcmp( pKey, "mercs" ) == 0 )
	{
		for ( iID = gTacticalStatus.Team[ OUR_TEAM ].bFirstID; iID <= gTacticalStatus.Team[ OUR_TEAM ].bLastID; iID++ )
		{
			lCount += JA2PPCTestAlive( MercPtrs[ iID ] );
		}
		*plValue = lCount;
		return( 1 );
	}
	// Whether "move_at enemy"/"click_at enemy" has a target.
	if ( strcmp( pKey, "enemy_on_screen" ) == 0 )
	{
		*plValue = JA2PPCTestEnemy( TRUE, TRUE ) != NULL;
		return( 1 );
	}
	if ( strcmp( pKey, "enemy_grid" ) == 0 )
	{
		pEnemy = JA2PPCTestEnemy( FALSE, FALSE );
		*plValue = pEnemy ? pEnemy->sGridNo : -1;
		return( 1 );
	}
	if ( strncmp( pKey, "merc_", 5 ) == 0 )
	{
		const char *pField = pKey + 5;

		if ( pMerc == NULL )
		{
			*plValue = -1;
			return( strcmp( pField, "id" ) == 0 || strcmp( pField, "grid" ) == 0 || strcmp( pField, "life" ) == 0 ||
				strcmp( pField, "ap" ) == 0 || strcmp( pField, "ammo" ) == 0 || strcmp( pField, "hand" ) == 0 ||
				strcmp( pField, "items" ) == 0 || strcmp( pField, "moving" ) == 0 );
		}
		if ( strcmp( pField, "id" ) == 0 )			*plValue = pMerc->ubProfile;
		else if ( strcmp( pField, "grid" ) == 0 )	*plValue = pMerc->sGridNo;
		else if ( strcmp( pField, "life" ) == 0 )	*plValue = pMerc->bLife;
		else if ( strcmp( pField, "ap" ) == 0 )		*plValue = pMerc->bActionPoints;
		else if ( strcmp( pField, "ammo" ) == 0 )	*plValue = pMerc->inv[ HANDPOS ].ubGunShotsLeft;
		else if ( strcmp( pField, "hand" ) == 0 )	*plValue = pMerc->inv[ HANDPOS ].usItem;
		else if ( strcmp( pField, "moving" ) == 0 )	*plValue = pMerc->sGridNo != pMerc->sFinalDestination;
		else if ( strcmp( pField, "items" ) == 0 )
		{
			for ( iID = 0; iID < NUM_INV_SLOTS; iID++ )
			{
				lCount += pMerc->inv[ iID ].usItem != NOTHING;
			}
			*plValue = lCount;
		}
		else return( 0 );
		return( 1 );
	}
	return( 0 );
}

// "merc", "enemy" (nearest seen one), "grid N", "rel DX DY" (from the merc).
int JA2PPCTestScreenPos( const char *pWhat, int *piX, int *piY )
{
	SOLDIERTYPE *pSoldier = NULL;
	INT16 sX, sY;
	int iA = 0, iB = 0;

	if ( strcmp( pWhat, "merc" ) == 0 )
	{
		pSoldier = JA2PPCTestMerc( );
	}
	else if ( strcmp( pWhat, "enemy" ) == 0 )
	{
		pSoldier = JA2PPCTestEnemy( TRUE, TRUE );
	}
	else if ( sscanf( pWhat, "grid %d", &iA ) == 1 )
	{
		GetGridNoScreenPos( (INT16)iA, 0, &sX, &sY );
		*piX = sX;
		*piY = sY;
		return( 1 );
	}
	else if ( sscanf( pWhat, "rel %d %d", &iA, &iB ) == 2 && JA2PPCTestMerc( ) != NULL )
	{
		GetGridNoScreenPos( (INT16)( JA2PPCTestMerc( )->sGridNo + iB * WORLD_COLS + iA ), 0, &sX, &sY );
		*piX = sX;
		*piY = sY;
		return( 1 );
	}
	if ( pSoldier != NULL )
	{
		JA2PPCTestSoldierPoint( pSoldier, piX, piY );
		return( 1 );
	}
	return( 0 );
}

// ---------------------------------------------------------------------------
// Standard Gaming Platform/RegInst.c

// The game reads nothing from the registry.
BOOLEAN InitializeRegistryKeys( STR strAppName, STR strRegistryKey ) { return( TRUE ); }
