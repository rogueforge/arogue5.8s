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
#define WIZARD	1

/*
 * define if you want to limit scores to one per class per userid
 */
#define LIMITSCORE 1

/*
 * where scorefile should live
 */
#ifndef SCOREFILE
#define SCOREFILE	"/usr/games/lib/.roguescore"
#endif
#define SCOREMACHINE	"/net/fowler"

/*
 * Variables for checking to make sure the system isn't too loaded
 * for people to play
 */

#ifndef MAXUSERS
#if u370 || uts
#	define	MAXUSERS	40	/* max number of users for this game */
#else
#	define	MAXUSERS	15	/* max number of users for this game */
#endif
#endif
#undef	MAXLOAD		40	/* 10 * max 15 minute load average */

#undef	CHECKTIME	15	/* number of minutes between load checks */
				/* if not defined checks are only on startup */

#ifdef MAXLOAD
#define	LOADAV			/* defined if rogue should provide loadav() */

#ifdef LOADAV
#define	NAMELIST	"/unix"	/* where the system namelist lives */
#endif
#endif

#ifdef MAXUSERS
#define	UCOUNT			/* defined if rogue should provide ucount() */

#ifdef UCOUNT
#define UTMP	"/etc/utmp"	/* where utmp file lives */
#endif
#endif

#define AUTHOR 11706

/*
 * define the current author of the program for "special handling"
 */
#ifndef AUTHOR
#define AUTHOR 0	/* Default to root if not specified above */
#endif
