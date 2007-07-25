/*

 *      Copyright (c) 1984, 1985 AT&T
 *      All Rights Reserved

 *      THIS IS UNPUBLISHED PROPRIETARY SOURCE 
 *      CODE OF AT&T.
 *      The copyright notice above does not 
 *      evidence any actual or intended
 *      publication of such source code.

 */
/*
 * machine dependicies
 *
 */

/*
 * define that the wizard commands exist
 */
#define WIZARD

/*
 * define if you want to limit scores to one per class per userid
 */
#define LIMITSCORE

/*
 * where scorefile should live
 */

#define SAVEFILE	"arogue.save"
#define SCOREFILE	"/mit/games/lib/arogue/.arogue.roll "
#define SCOREMACHINE	""

/*
 * Variables for checking to make sure the system isn't too loaded
 * for people to play
 */

/* #define	MAXUSERS	40	/* max number of users for this game */
    
/* #define	MAXLOAD		40	/* 10 * max 15 minute load average */
/* #define	CHECKTIME	15	/* # of minutes between load checks */

#ifdef MAXLOAD
#define	LOADAV			/* defined if rogue should provide loadav() */

#ifdef LOADAV
#define	NAMELIST	"/vmunix"	/* where the system namelist lives */
#endif
#endif

#ifdef MAXUSERS
#define	UCOUNT			/* defined if rogue should provide ucount() */

#ifdef UCOUNT
#define UTMP	"/etc/utmp"	/* where utmp file lives */
#endif
#endif

/* #define AUTHOR 6002 */

/*
 * define the current author of the program for "special handling"
 */
#ifndef AUTHOR
#define AUTHOR 0	/* Default to root if not specified above */
#endif
