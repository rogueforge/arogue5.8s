/*

 *      Copyright (c) 1984, 1985 AT&T
 *      All Rights Reserved

 *      THIS IS UNPUBLISHED PROPRIETARY SOURCE 
 *      CODE OF AT&T.
 *      The copyright notice above does not 
 *      evidence any actual or intended
 *      publication of such source code.

 */
/* Networking information -- should not vary among networking machines */
#define SYSLEN 9
#define LOGLEN 8
struct network {
    char *system;
    char *rogue;
};
extern struct network Network[];

/* This system's name -- should not be defined if uname() is available */
#undef SYSTEM 	"ihesa"

#define SYSTEM "athena"

