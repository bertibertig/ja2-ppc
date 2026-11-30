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

// ---------------------------------------------------------------------------
// Standard Gaming Platform/RegInst.c

// The game reads nothing from the registry.
BOOLEAN InitializeRegistryKeys( STR strAppName, STR strRegistryKey ) { return( TRUE ); }
