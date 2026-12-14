/*

 *      Copyright (c) 1984, 1985 AT&T
 *      All Rights Reserved

 *      THIS IS UNPUBLISHED PROPRIETARY SOURCE 
 *      CODE OF AT&T.
 *      The copyright notice above does not 
 *      evidence any actual or intended
 *      publication of such source code.

 */
/* Print flags for scoring */
#define REALLIFE 1	/* Print out machine and logname */
#define EDITSCORE 2	/* Edit the current score file */
#define ADDSCORE 3	/* Add a new score */

/*
 * File for the fun ends
 * Death or a total win
 *
 */

#include "curses.h"
#ifdef BSD
#include <sys/time.h>
#else
#include <time.h>
#include <sys/time.h>
#endif
#include <stdio.h>
#include <errno.h>
#include <signal.h>
#include <fcntl.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/resource.h>
#include <pwd.h>
#include "mach_dep.h"
#include "network.h"
#include "rogue.h"

#ifndef SYSTEM
#include <sys/utsname.h>

struct utsname ourname;
#endif

#ifdef NUMNET
/* Network machines (for mutual score keeping) */
static struct network Network[NUMNET] = {
    { "!ihesa", "/e2/michael/bin/rogue" },
    { "!ihuxe", "/e2/dalka/bin/rogue" },
    { "!ihu1g", "/g4/daf/bin/dnd" },
    { "!iwlcr", "/usr/games/rogue"},
    { "iham1",  "/usr/games/rogue"},
    { "ihwld", "/w4/michael/bin/rg" },
};
#endif

/*
 * If you change this structure, change the compatibility routines
 * scoreout() and scorein() to reflect the change.  Also update SCORELEN.
 */
struct sc_ent {
    unsigned long	sc_score;
    char	sc_name[LINELEN];
    char	sc_system[SYSLEN];
    char	sc_login[LOGLEN];
    short	sc_flags;
    short	sc_level;
    short	sc_ctype;
    short	sc_monster;
    short	sc_quest;
};
#define SCORELEN \
    (4 + LINELEN + SYSLEN + LOGLEN + 5*sizeof(short))

static char *rip[] = {
"                       __________",
"                      /          \\",
"                     /    REST    \\",
"                    /      IN      \\",
"                   /     PEACE      \\",
"                  /                  \\",
"                  |                  |",
"                  |                  |",
"                  |    killed by     |",
"                  |                  |",
"                  |       1984       |",
"                 *|     *  *  *      | *",
"         ________)/\\\\_//(\\/(/\\)/\\//\\/|_)_______",
    0
};

char	*killname();





void
byebye()
{
    if (rg_playing())		/* a file being played back is cut short */
	rg_refuse("Sorry, saved game was not played back.");
    if (!isendwin()) {
        clear();
	endwin();
    }
    printf("\n");
    exit(0);
}


/*
 * death:
 *	Do something really fun when he dies
 */

death(monst)
register short monst;
{
    register char **dp = rip, *killer;
    register struct tm *lt;
    time_t date;
    char buf[80];
    struct tm *localtime();

    time(&date);
    lt = localtime(&date);
    clear();
    move(8, 0);
    while (*dp)
	printw("%s\n", *dp++);
    mvaddstr(14, 28-((strlen(whoami)+1)/2), whoami);
    sprintf(buf, "%lu Points", pstats.s_exp );
    mvaddstr(15, 28-((strlen(buf)+1)/2), buf);
    killer = killname(monst);
    mvaddstr(17, 28-((strlen(killer)+1)/2), killer);
    mvaddstr(18, 26, (sprintf(prbuf, "%4d", 1900 + lt->tm_year), prbuf));
    move(MY_LINES-1, 0);
    refresh();
    if (in_flight != NULL)	/* what killed him is still in the air */
	o_discard(in_flight);
    score(pstats.s_exp, KILLED, monst);
    endwin();
    exit(0);
}

char *
killname(monst)
register short monst;
{
    static char mons_name[LINELEN];
    int i;

    if (monst > NUMMONST) return("a strange monster");

    if (monst >= 0) {
	switch (monsters[monst].m_name[0]) {
	    case 'a':
	    case 'e':
	    case 'i':
	    case 'o':
	    case 'u':
		sprintf(mons_name, "an %s", monsters[monst].m_name);
		break;
	    default:
		sprintf(mons_name, "a %s", monsters[monst].m_name);
	}
	return(mons_name);
    }
    for (i = 0; i< DEATHNUM; i++) {
	if (deaths[i].reason == monst)
	    break;
    }
    if (i >= DEATHNUM)
	return ("strange death");
    return (deaths[i].name);
}


/*
 * go_on:
 *	Wait for the player under the last screens of the game: the
 *	tombstone or the quit and then the pack, and, if leave is set,
 *	for return once more, before the list of scores
 */
static
go_on(flags, leave)
int flags;
bool leave;
{
    char *packend;

    if (flags != WINNER && flags != SCOREIT && flags != UPDATE) {
	if (flags == CHICKEN)
	    packend = "when you quit";
	else
	    packend = "at your untimely demise";
	mvaddstr(MY_LINES - 1, 0, retstr);
	refresh();
	getnstr(prbuf, LINELEN - 1);
	showpack(packend);
    }
    purse = 0;	/* Steal all the gold */
    if (!leave)
	return;

    /*
     * If this is a SCOREIT optin (rogue -s), don't call byebye.  The
     * endwin() call in byebye() will result in a core dump.
     */
    if (flags == SCOREIT) signal(SIGINT, SIG_DFL);
    else signal(SIGINT, byebye);

    if (flags != SCOREIT && flags != UPDATE)
    {
	mvaddstr(MY_LINES - 1, 0, retstr);
	refresh();
	fflush(stdout);
	getnstr(prbuf, LINELEN - 1);
    }
}

/*
 * hold_end:
 *	Hold back a hangup and a terminate (SIG_BLOCK), or let them come
 *	(SIG_UNBLOCK), so that neither reaches auto_save() and ends a game
 *	while score() writes its score
 */
static
hold_end(how)
int how;
{
    sigset_t hold;

    sigemptyset(&hold);
    sigaddset(&hold, SIGHUP);
    sigaddset(&hold, SIGTERM);
    sigprocmask(how, &hold, (sigset_t *) NULL);
}

/*
 * score -- figure score and post it.
 */

/* VARARGS2 */
score(amount, flags, monst)
unsigned long amount;
short monst;
{
    extern int errno;
    static struct sc_ent top_ten[NUMSCORE];
    register struct sc_ent *scp;
    register int i;
    register struct sc_ent *sc2;
    register FILE *outf;
    register char *killer, *why = "was kept locked";
    register int prflags = 0;
    register int fd, num_read;
    bool locked = TRUE;
    short upquest, wintype, uplevel, uptype;	/* For network updating */
    char upsystem[SYSLEN], uplogin[LOGLEN];
    char *thissys;	/* Holds the name of this system */
    char *compatstr=NULL; /* Holds scores for writing compatible score files */
#define REASONLEN 3
    static char *reason[] = {
	"killed",
	"quit",
	"A total winner",
	"somehow left",
    };
    int	endit();
    struct stat sbuf;

    if (!rg_result(amount, flags, monst))
	mvaddstr(LINES - 2, 0, "Sorry, no record of this game could be written.");
    if (flags == SCOREIT || flags == UPDATE)
	signal(SIGINT, byebye);
    else {			/* the score goes in before either ends it */
	signal(SIGINT, SIG_IGN);
	signal(SIGQUIT, SIG_IGN);
    }
    if (wizard)				/* the reply says what to do */
	go_on(flags, TRUE);
    if (flags != SCOREIT && flags != UPDATE)
	hold_end(SIG_BLOCK);		/* until the table is written */

    /*
     * Open file and read list
     */

#ifdef NET
    {
	char NETLOGIN[32];
	char NETPASSWD[32];
	char LOGON[32];
	char big[LINELEN];
	char *path;

	strcpy(NETLOGIN, (char *) getenv("NETLOGIN"));
	strcpy(NETPASSWD, (char *) getenv("NETPASSWD"));
	sprintf(LOGON, "%s:%s", NETLOGIN, NETPASSWD);
        if (netunam(SCOREMACHINE, LOGON) < 0) {
		fprintf(stderr, "network connection to %s failed.\n", SCOREMACHINE);
	}
	else {
		strcpy(big, SCOREMACHINE);
		strcat(big, score_file);
		strcpy(score_file, big);
	}
    }
#endif

    if (strncmp(score_file, SCOREFILE, LINELEN - 1) != 0)
	score_fd = open(score_file, O_RDWR|O_NONBLOCK);
    if ((fd = score_fd) < 0 || fstat(fd, &sbuf) < 0
	|| (sbuf.st_mode & S_IFMT) != S_IFREG)
    {
	if (flags != SCOREIT && flags != UPDATE)
	    hold_end(SIG_UNBLOCK);
	if (!wizard)
	    go_on(flags, FALSE);
	return;
    }
    outf = fdopen(fd, "r+");

#ifndef SYSTEM
    /* Get this system's name */
    if (uname(&ourname) < 0) ourname.nodename[0] = '\0'; /* Couldn't get it */
    thissys = ourname.nodename;
#else
    thissys = SYSTEM;
#endif

    for (scp = top_ten; scp < &top_ten[NUMSCORE]; scp++)
    {
	scp->sc_score = 0L;
	for (i = 0; i < 80; i++)
	    scp->sc_name[i] = rnd(255);
	scp->sc_quest= RN;
	scp->sc_flags = RN;
	scp->sc_level = RN;
	scp->sc_monster = RN;
	scp->sc_ctype = 0;
	strncpy(scp->sc_system, thissys, SYSLEN);
	scp->sc_login[0] = '\0';
    }

    /* Check for special options: only a wizard has been asked yet */
    if (wizard && strcmp(prbuf, "names") == 0)
	prflags = REALLIFE;
#ifdef WIZARD
    else if (wizard) {
	if (strcmp(prbuf, "edit") == 0) prflags = EDITSCORE;
	else if (strcmp(prbuf, "add") == 0) {
	    prflags = ADDSCORE;
	    waswizard = FALSE;	/* We want the new score recorded */
	}
    }
#endif

    /* Read the score and convert it to a compatible format */
    if ((compatstr = (char *) malloc(NUMSCORE * SCORELEN)) == NULL) {
	if (flags != SCOREIT && flags != UPDATE)
	    hold_end(SIG_UNBLOCK);
	if (!wizard)
	    go_on(flags, FALSE);
	return;
    }
    if (!waswizard || prflags == EDITSCORE)
	locked = lock_score(fd);	/* closing the file lets it go */
    num_read = encread(compatstr, NUMSCORE * SCORELEN, fd); /* Read it */
    if (num_read < 0 && locked)		/* a table not read is not written */
    {
	locked = FALSE;
	why = "could not be read";
    }
    scorein(compatstr, top_ten, num_read);	/* Convert it */
    for (scp = sc2 = top_ten; scp < &top_ten[NUMSCORE]; scp++)
	if ((scp - top_ten + 1) * (int) SCORELEN <= num_read
	    && scp->sc_score != 0
	    && scp->sc_flags >= 0 && scp->sc_flags < REASONLEN
	    && scp->sc_ctype >= 0 && scp->sc_ctype <= C_THIEF
	    && scp->sc_quest >= 0 && scp->sc_quest < MAXRELIC)
		*sc2++ = *scp;
    while (sc2 < &top_ten[NUMSCORE])
	sc2++->sc_score = 0;

    /* Get some values if this is an update */
    if (flags == UPDATE) {
	unsigned long netread();
	int errcheck, errors = 0;

	upquest = (short) netread(&errcheck, sizeof(short), stdin);
	if (errcheck) errors++;

	if (fread(whoami, 1, LINELEN, stdin) != LINELEN) errors++;

	wintype = (short) netread(&errcheck, sizeof(short), stdin);
	if (errcheck) errors++;

	uplevel = (short) netread(&errcheck, sizeof(short), stdin);
	if (errcheck) errors++;

	uptype = (short) netread(&errcheck, sizeof(short), stdin);
	if (errcheck) errors++;

	if (fread(upsystem, 1, SYSLEN, stdin) != SYSLEN)
		errors++;
	if (fread(uplogin, 1, LOGLEN, stdin) != LOGLEN)
		errors++;
	
	if (errors) {
	    fclose(outf);
	    free(compatstr);
	    return;
	}
    }

    /*
     * Insert player in list if need be
     */
    if (!waswizard && locked) {
	struct passwd *pp, *getpwuid();
	char *login;

	if (flags != UPDATE) {
	    if ((pp = getpwuid(getuid())) == NULL) login = "";
	    else login = pp->pw_name;
	}

	if (flags == UPDATE)
	    (void) update(top_ten, amount, upquest, whoami, wintype,
		   uplevel, monst, uptype, upsystem, uplogin);
	else {
#ifdef WIZARD
	    if (prflags == ADDSCORE) {	/* Overlay characteristic by new ones */
	 	char buffer[80];
		static char newlogin[LOGLEN];
		int atoi();
		unsigned long atol();

		clear();
		mvaddstr(1, 0, "Score: ");
		mvaddstr(2, 0, "Quest (number): ");
		mvaddstr(3, 0, "Name: ");
		mvaddstr(4, 0, "System: ");
		mvaddstr(5, 0, "Login: ");
		mvaddstr(6, 0, "Level: ");
		mvaddstr(7, 0, "Char type: ");
		mvaddstr(8, 0, "Result: ");

		/* Get the score */
		move(1, 7);
		get_str(buffer, stdscr);
		amount = atol(buffer);

		/* Get the character's quest -- must be a number */
		move(2, 16);
		get_str(buffer, stdscr);
		quest_item = atoi(buffer);
		if (quest_item < 0 || quest_item >= MAXRELIC) quest_item = 0;

		/* Get the character's name */
		move(3, 6);
		get_str(buffer, stdscr);
		strncpy(whoami, buffer, LINELEN);

		/* Get the system */
		move(4, 8);
		get_str(buffer, stdscr);
		strncpy(thissys, buffer, SYSLEN);

		/* Get the login */
		move(5, 7);
		get_str(buffer, stdscr);
		strncpy(newlogin, buffer, LOGLEN);
		login = newlogin;

		/* Get the level */
		move(6, 7);
		get_str(buffer, stdscr);
		level = max_level = (short) atoi(buffer);

		/* Get the character type */
		move(7, 11);
		get_str(buffer, stdscr);
		switch (buffer[0]) {
		    case 'F':
		    case 'f':
		    default:
			player.t_ctype = C_FIGHTER;
			break;

		    case 'C':
		    case 'c':
			player.t_ctype = C_CLERIC;
			break;

		    case 'M':
		    case 'm':
			player.t_ctype = C_MAGICIAN;
			break;

		    case 'T':
		    case 't':
			player.t_ctype = C_THIEF;
			break;
		}

		/* Get the win type */
		move(8, 8);
		get_str(buffer, stdscr);
		switch (buffer[0]) {
		    case 'W':
		    case 'w':
		    case 'T':
		    case 't':
			flags = WINNER;
			break;

		    case 'Q':
		    case 'q':
			flags = CHICKEN;
			break;

		    case 'k':
		    case 'K':
		    default:
			flags = KILLED;
			break;
		}

		/* Get the monster if player was killed */
		if (flags == KILLED) {
		    mvaddstr(9, 0, "Death type: ");
		    get_str(buffer, stdscr);
		    if (buffer[0] == 'M' || buffer[0] == 'm')
			monst = makemonster(FALSE);
		    else monst = getdeath();
		}
	    }
#endif

	    if (update(top_ten, amount, (short) quest_item, whoami, flags,
		    (flags == WINNER) ? (short) max_level : (short) level,
		    monst, player.t_ctype, thissys, login)
#ifdef NUMNET
		&& fork() == 0		/* Spin off network process */
#endif
		) {
#ifdef NUMNET
		/* Send this update to the other systems in the network */
		int i, j;
		char cmd[256];	/* Command for remote execution */
		FILE *rmf, *popen();	/* For input to remote command */

		for (i=0; i<NUMNET; i++)
		    if (Network[i].system[0] != '!' &&
			strcmp(Network[i].system, thissys)) {
			sprintf(cmd,
			   "usend -s -d%s -uNoLogin -!'%s -u' - 2>/dev/null",
				Network[i].system, Network[i].rogue);

			/* Execute the command */
			if ((rmf=popen(cmd, "w")) != NULL) {
			    unsigned long temp;	/* Temporary value */

			    /* Write out the parameters */
			    (void) netwrite((unsigned long) amount,
					  sizeof(unsigned long), rmf);

			    (void) netwrite((unsigned long) monst,
					  sizeof(short), rmf);

			    (void) netwrite((unsigned long) quest_item,
					sizeof(short), rmf);

			    (void) fwrite(whoami, 1, strlen(whoami), rmf);
			    for (j=strlen(whoami); j<LINELEN; j++)
				putc('\0', rmf);

			    (void) netwrite((unsigned long) flags,
					  sizeof(short), rmf);

			    temp = (unsigned long)
				(flags==WINNER ? max_level : level);
			    (void) netwrite(temp, sizeof(short), rmf);

			    (void) netwrite((unsigned long) player.t_ctype,
					  sizeof(short), rmf);

			    (void) fwrite(thissys, 1,
						strlen(thissys), rmf);
			    for (j=strlen(thissys); j<SYSLEN; j++)
				putc('\0', rmf);

			    (void) fwrite(login, 1, strlen(login), rmf);
			    for (j=strlen(login); j<LOGLEN; j++)
				putc('\0', rmf);

			    /* Close off the command */
			    (void) pclose(rmf);
			}
		    }
		    _exit(0);	/* Exit network process */
#endif
	    }
	}
    }

    /*
     * SCOREIT -- rogue -s option.  Never started curses if this option.
     * UPDATE -- network scoring update.  Never started curses if this option.
     * EDITSCORE -- want to delete or change a score.
     */
/*   if (flags != SCOREIT && flags != UPDATE && prflags != EDITSCORE)
	endwin();	*/

    if (prflags != EDITSCORE)
	put_scores(top_ten, compatstr, outf, !waswizard && locked);
    if (flags != SCOREIT && flags != UPDATE)
	hold_end(SIG_UNBLOCK);		/* the table is in: let them come */
    if (!wizard) {			/* the table is written: wait now */
	go_on(flags, TRUE);
	if (strcmp(prbuf, "names") == 0)
	    prflags = REALLIFE;
    }
    if (flags != UPDATE) {
	if (flags != SCOREIT) {
	    clear();
	    refresh();
#if USG5_2 
	    endwin();
#endif
	}
#ifdef SIGTSTP
	signal(SIGTSTP, SIG_DFL);
#endif
	/*
	* Print the list
	*/
	if (!locked)
	    printf("\nThe score file %s, and %s.\n", why,
		waswizard ? "is left as it is" : "this score is not in it");
	printf("\nTop %d Adventurers:\nRank     Score\tName\n",
		NUMSCORE);
	for (scp = top_ten; scp < &top_ten[NUMSCORE]; scp++) {
	    char *class;

	    if (scp->sc_score != NULL) {
		scp->sc_name[LINELEN-1] = '\0';
		sc_print(scp->sc_name, LINELEN);
		sc_print(scp->sc_system, SYSLEN);
		sc_print(scp->sc_login, LOGLEN);
		switch (scp->sc_ctype) {
		    when C_FIGHTER:	class = "fighter";
		    when C_MAGICIAN:	class = "magician";
		    when C_CLERIC:	class = "cleric";
		    when C_THIEF:	class = "thief";
		    otherwise:		class = "unknown";
		}

		/* Make sure we have an in-bound reason */
		if (scp->sc_flags < 0 || scp->sc_flags > REASONLEN)
		    scp->sc_flags = REASONLEN;

		printf("%3d %10lu\t%s (%s)", (int) (scp - top_ten) + 1,
		    scp->sc_score, scp->sc_name, class);
		    
		if (prflags == REALLIFE) printf(" [in real life %.*s!%.*s]",
				SYSLEN, scp->sc_system, LOGLEN, scp->sc_login);
		printf(":\n\t\t%s on level %d", reason[scp->sc_flags],
			    scp->sc_level);

		switch (scp->sc_flags) {
		    case KILLED:
			printf(" by");
			killer = killname(scp->sc_monster);
			printf(" %s", killer);
			break;

		    case WINNER:
			printf(" with the %s",
				rel_magic[scp->sc_quest].mi_name);
			break;
		}

		if (prflags == EDITSCORE)
		{
		    fflush(stdout);
		    if (fgets(prbuf, LINELEN, stdin) == NULL)
			prbuf[0] = '\0';
		    printf("\n");
		    if (prbuf[0] == 'd') {
			for (sc2 = scp; sc2 < &top_ten[NUMSCORE-1]; sc2++)
			    *sc2 = *(sc2 + 1);
			top_ten[NUMSCORE-1].sc_score = 0;
			for (i = 0; i < 80; i++)
			    top_ten[NUMSCORE-1].sc_name[i] = rnd(255);
			top_ten[NUMSCORE-1].sc_flags = RN;
			    top_ten[NUMSCORE-1].sc_level = RN;
			    top_ten[NUMSCORE-1].sc_monster = RN;
			    scp--;
		    }
		    else if (prbuf[0] == 'e') {
			printf("Death type: ");
			if (fgets(prbuf, LINELEN, stdin) == NULL)
			    prbuf[0] = '\0';
			if (prbuf[0] == 'M' || prbuf[0] == 'm')
			    scp->sc_monster = makemonster(FALSE);
			else scp->sc_monster = getdeath();
			clear();
			refresh();
		    }
		}
		else printf("\n");
	    }
	}
/*	if (prflags == EDITSCORE) endwin();	/* End editing windowing */
    }
    if (prflags == EDITSCORE)
	put_scores(top_ten, compatstr, outf, locked);
}

/*
 * lock_score:
 *	Lock the score file, waiting up to LOCKWAIT seconds for a game
 *	that has it locked, and return TRUE if it is locked now.  A game
 *	that is stopped keeps its lock for as long as it is stopped, and
 *	a lock cannot be taken from it.  The table is not written without
 *	the lock: score() leaves the score out, and says so.
 *
 *	lockf() gives the lock to the games that wait for it one at a
 *	time, in turn, and an alarm ends the wait.  Games that looked for
 *	the lock now and again would give up together and leave their
 *	scores out.  The alarm goes off again every second after the
 *	first, in case that came before the wait had begun.
 */
#define LOCKWAIT	10

static
lock_late(sig)
int sig;
{
}

lock_score(fd)
int fd;
{
    struct sigaction sa, osa;
    struct itimerval it;
    sigset_t set;
    bool locked;

    sa.sa_handler = lock_late;		/* which does not start lockf() again */
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGALRM, &sa, &osa);
    sigemptyset(&set);			/* the game may have been started */
    sigaddset(&set, SIGALRM);		/* with the alarm held back */
    sigprocmask(SIG_UNBLOCK, &set, (sigset_t *) NULL);
    it.it_value.tv_sec = LOCKWAIT;
    it.it_interval.tv_sec = 1;
    it.it_value.tv_usec = it.it_interval.tv_usec = 0;
    setitimer(ITIMER_REAL, &it, (struct itimerval *) NULL);
    locked = lockf(fd, F_LOCK, (off_t) 0) == 0;
    it.it_value.tv_sec = it.it_interval.tv_sec = 0;
    setitimer(ITIMER_REAL, &it, (struct itimerval *) NULL);
    sigaction(SIGALRM, &osa, (struct sigaction *) NULL);
    return locked;
}

/*
 * put_scores:
 *	Update the list file: write the table back over the score file
 *	if it has changed, and close it, which unlocks it.
 */
put_scores(scores, compatstr, outf, changed)
struct sc_ent scores[];
char *compatstr;
FILE *outf;
int changed;
{
    struct rlimit lim;
    sigset_t set, oset;

    if (changed && (getrlimit(RLIMIT_FSIZE, &lim) != 0
	|| lim.rlim_cur >= NUMSCORE * SCORELEN))
    {
	fseek(outf, 0L, 0);
	scoreout(scores, compatstr); /* Get a compatibile format score string */
	sigfillset(&set);
	sigprocmask(SIG_BLOCK, &set, &oset);
	encwrite(compatstr, NUMSCORE * SCORELEN, outf);
	fflush(outf);
	sigprocmask(SIG_SETMASK, &oset, (sigset_t *) NULL);
    }
    free(compatstr);
    fclose(outf);
}

/*
 * sc_print:
 *	Make what is in a field of an entry fit to print
 */
sc_print(sp, len)
register char *sp;
register int len;
{
    for (; len > 0 && *sp != '\0'; sp++, len--)
	if (*sp < ' ' || *sp > '~')
	    *sp = '?';
}

/*
 * scorein:
 *	Convert a character string that has been translated from a
 * score file by scoreout() back to a score file structure.
 */
scorein(input, scores, num_bytes)
unsigned char *input;
struct sc_ent scores[];
int num_bytes;	/* Number of bytes of input that we want to convert */
{
    register int i, j;
    unsigned long *lptr;
    unsigned short *sptr;
    unsigned char *cptr;

    /* Convert a maximum of NUMSCORE entries */
    for (i=0; num_bytes >= (int) SCORELEN && i < NUMSCORE;
	 num_bytes -= SCORELEN, i++) {
	/* The long fields are first -- ordered low to high byte in input */
	lptr = &scores[i].sc_score;
	*lptr  = ((unsigned long) *input++) & 0x000000ffL;
	*lptr |= (((unsigned long) *input++) << 8) & 0x0000ff00L;
	*lptr |= (((unsigned long) *input++) << 16) & 0x00ff0000L;
	*lptr |= (((unsigned long) *input++) << 24) & 0xff000000L;

	/* The short fields are next -- ordered low to high byte in input */
	sptr = (unsigned short *) &scores[i].sc_flags;
	*sptr = ((unsigned short) *input++) & 0xff;
	*sptr |= (((unsigned short) *input++) << 8) & 0xff00;

	sptr = (unsigned short *) &scores[i].sc_level;
	*sptr = ((unsigned short) *input++) & 0xff;
	*sptr |= (((unsigned short) *input++) << 8) & 0xff00;

	sptr = (unsigned short *) &scores[i].sc_ctype;
	*sptr = ((unsigned short) *input++) & 0xff;
	*sptr |= (((unsigned short) *input++) << 8) & 0xff00;

	sptr = (unsigned short *) &scores[i].sc_monster;
	*sptr = ((unsigned short) *input++) & 0xff;
	*sptr |= (((unsigned short) *input++) << 8) & 0xff00;

	sptr = (unsigned short *) &scores[i].sc_quest;
	*sptr = ((unsigned short) *input++) & 0xff;
	*sptr |= (((unsigned short) *input++) << 8) & 0xff00;

	/* Finally comes the char fields -- they're easy */
	cptr = (unsigned char *) scores[i].sc_name;
	for (j = 0; j < LINELEN; j++) *cptr++ = *input++;

	cptr = (unsigned char *) scores[i].sc_system;
	for (j = 0; j < SYSLEN; j++) *cptr++ = *input++;

	cptr = (unsigned char *) scores[i].sc_login;
	for (j = 0; j < LOGLEN; j++) *cptr++ = *input++;
    }
}

/*
 * scoreout:
 *	Convert a score file structure to a character string.  We do
 * this for compatibility sake since some machines write out fields in
 * different orders.
 */
scoreout(scores, output)
struct sc_ent scores[];
unsigned char *output;
{
    register int i, j;
    unsigned long *lptr;
    unsigned short *sptr;
    unsigned char *cptr;

    for (i=0; i<NUMSCORE; i++) {
	/* The long fields are first -- ordered low to high byte in input */
	lptr = &scores[i].sc_score;
	for (j = 0; j < 4; j++)
	    *output++ = (unsigned char) ((*lptr >> 8*j) & 0xff);

	/* The short fields are next -- ordered low to high byte in input */
	sptr = (unsigned short *) &scores[i].sc_flags;
	*output++ = (unsigned char) (*sptr & 0xff);
	*output++ = (unsigned char) ((*sptr >> 8) & 0xff);

	sptr = (unsigned short *) &scores[i].sc_level;
	*output++ = (unsigned char) (*sptr & 0xff);
	*output++ = (unsigned char) ((*sptr >> 8) & 0xff);

	sptr = (unsigned short *) &scores[i].sc_ctype;
	*output++ = (unsigned char) (*sptr & 0xff);
	*output++ = (unsigned char) ((*sptr >> 8) & 0xff);

	sptr = (unsigned short *) &scores[i].sc_monster;
	*output++ = (unsigned char) (*sptr & 0xff);
	*output++ = (unsigned char) ((*sptr >> 8) & 0xff);

	sptr = (unsigned short *) &scores[i].sc_quest;
	*output++ = (unsigned char) (*sptr & 0xff);
	*output++ = (unsigned char) ((*sptr >> 8) & 0xff);

	/* Finally comes the char fields -- they're easy */
	cptr = (unsigned char *) scores[i].sc_name;
	for (j = 0; j < LINELEN; j++) *output++ = *cptr++;

	cptr = (unsigned char *) scores[i].sc_system;
	for (j = 0; j < SYSLEN; j++) *output++ = *cptr++;

	cptr = (unsigned char *) scores[i].sc_login;
	for (j = 0; j < LOGLEN; j++) *output++ = *cptr++;
    }
}

/*
 * showpack:
 *	Display the contents of the hero's pack
 */
showpack(howso)
char *howso;
{
	reg char *iname;
	reg int cnt, packnum;
	reg struct linked_list *item;
	reg struct object *obj;

	idenpack();
	cnt = 1;
	clear();
	mvprintw(0, 0, "Contents of your pack %s:\n",howso);
	packnum = 'a';
	for (item = pack; item != NULL; item = next(item)) {
		obj = OBJPTR(item);
		iname = inv_name(obj, FALSE);
		mvprintw(cnt, 0, "%c) %s\n",packnum++,iname);
		if (++cnt >= MY_LINES - 2 && 
		    next(item) != NULL) {
			cnt = 1;
			mvaddstr(MY_LINES - 1, 0, morestr);
			refresh();
			rg_space();
			clear();
		}
	}
	mvprintw(cnt + 1,0,"--- %d  Gold Pieces ---",purse);
	refresh();
}

/*
 * endwait:
 *	A terminate under the winner's banner ends the wait there
 */
int Endsig;

static
endwait(sig)
int sig;
{
    Endsig = sig;
}

total_winner()
{
    register struct linked_list *item;
    register struct object *obj;
    register int worth;
    register char c;
    register int oldpurse;
    struct sigaction sa, oterm;

    signal(SIGINT, SIG_IGN);	/* neither ends the game before */
    signal(SIGQUIT, SIG_IGN);	/* score() has recorded the win */
    clear();
    standout();
    addstr("                                                               \n");
    addstr("  @   @               @   @           @          @@@  @     @  \n");
    addstr("  @   @               @@ @@           @           @   @     @  \n");
    addstr("  @   @  @@@  @   @   @ @ @  @@@   @@@@  @@@      @  @@@    @  \n");
    addstr("   @@@@ @   @ @   @   @   @     @ @   @ @   @     @   @     @  \n");
    addstr("      @ @   @ @   @   @   @  @@@@ @   @ @@@@@     @   @     @  \n");
    addstr("  @   @ @   @ @  @@   @   @ @   @ @   @ @         @   @  @     \n");
    addstr("   @@@   @@@   @@ @   @   @  @@@@  @@@@  @@@     @@@   @@   @  \n");
    addstr("                                                               \n");
    addstr("     Congratulations, you have made it to the light of day!    \n");
    standend();
    addstr("\nYou have joined the elite ranks of those who have escaped the\n");
    addstr("Dungeons of Doom alive.  You journey home and sell all your loot at\n");
    addstr("a great profit and are appointed leader of a ");
    switch (player.t_ctype) {
	when C_MAGICIAN:addstr("magic user's guild.\n");
	when C_FIGHTER:	addstr("fighters guild.\n");
	when C_CLERIC:	addstr("monastery.\n");
	when C_THIEF:	addstr("thief's guild.\n");
	otherwise:	addstr("tavern.\n");
    }
    mvaddstr(MY_LINES - 1, 0, spacemsg);
    refresh();
    sa.sa_handler = endwait;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGTERM, &sa, &oterm);
    rg_space();
    sigaction(SIGTERM, &oterm, (struct sigaction *) NULL);
    if (Endsig != 0)
    {
	close(0);
	open("/dev/null", O_RDONLY);
    }
    clear();
    mvaddstr(0, 0, "   Worth  Item");
    oldpurse = purse;
    for (c = 'a', item = pack; item != NULL; c++, item = next(item))
    {
	obj = OBJPTR(item);
	worth = get_worth(obj);
	if (obj->o_group == NULL)
	    worth *= obj->o_count;
	whatis(item);
	mvprintw(c - 'a' + 1, 0, "%c) %6d  %s", c, worth, inv_name(obj, FALSE));
	purse += worth;
    }
    mvprintw(c - 'a' + 1, 0,"   %5d  Gold Pieces          ", oldpurse);
    refresh();
    score(pstats.s_exp + (long) purse, WINNER, '\0');
    endwin();
    exit(0);
}

update(top_ten, amount, quest, whoami, flags, level, monst, ctype, system, login)
struct sc_ent top_ten[];
unsigned long amount;
short quest, flags, level, monst, ctype;
char *whoami, *system, *login;
{
    register struct sc_ent *scp, *sc2;
    int retval=0;	/* 1 if a change, 0 otherwise */

    for (scp = top_ten; scp < &top_ten[NUMSCORE]; scp++) {
	if (amount >= scp->sc_score)
	    break;

#ifdef LIMITSCORE	/* Limits player to one entry per class per uid */
	/* If this good score is the same class and uid, then forget it */
	if (strncmp(scp->sc_login, login, LOGLEN) == 0 &&
	    scp->sc_ctype == ctype &&
	    strncmp(scp->sc_system, system, SYSLEN) == 0) return(0);
#endif
    }

    if (scp < &top_ten[NUMSCORE])
    {
	retval = 1;

#ifdef LIMITSCORE	/* Limits player to one entry per class per uid */
    /* If a lower scores exists for the same login and class, delete it */
    for (sc2 = scp ;sc2 < &top_ten[NUMSCORE]; sc2++) {
	if (sc2->sc_score == 0L) break;	/* End of useful scores */

	if (strncmp(sc2->sc_login, login, LOGLEN) == 0 &&
	    sc2->sc_ctype == ctype &&
	    strncmp(sc2->sc_system, system, SYSLEN) == 0) {
	    /* We want to delete this entry */
	    while (sc2 < &top_ten[NUMSCORE-1]) {
		*sc2 = *(sc2+1);
		sc2++;
	    }
	    sc2->sc_score = 0L;
	}
    }
#endif

	for (sc2 = &top_ten[NUMSCORE-1]; sc2 > scp; sc2--)
	    *sc2 = *(sc2-1);
	scp->sc_score = amount;
	scp->sc_quest = quest;
	strncpy(scp->sc_name, whoami, LINELEN);
	scp->sc_flags = flags;
	scp->sc_level = level;
	scp->sc_monster = monst;
	scp->sc_ctype = ctype;
	strncpy(scp->sc_system, system, SYSLEN);
	strncpy(scp->sc_login, login, LOGLEN);
    }

    return(retval);
}
