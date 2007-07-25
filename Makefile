
#
#      Copyright (c) 1984, 1985 AT&T
#      All Rights Reserved
#
#      THIS IS UNPUBLISHED PROPRIETARY SOURCE 
#      CODE OF AT&T.
#      The copyright notice above does not 
#      evidence any actual or intended
#      publication of such source code.
#
#
# Makefile for rogue
#


HDRS=	rogue.h mach_dep.h network.h
OBJS=	vers.o		\
	chase.o		\
	command.o	\
	daemon.o	\
	daemons.o	\
	fight.o		\
	encumb.o	\
	init.o		\
	io.o		\
	list.o		\
	main.o		\
	maze.o		\
	misc.o		\
	monsters.o	\
	move.o		\
	new_level.o	\
	options.o	\
	outside.o	\
	pack.o		\
	passages.o	\
	player.o	\
	potions.o	\
	rings.o		\
	rip.o		\
	rooms.o		\
	save.o		\
	scrolls.o	\
	shops.o		\
	sticks.o	\
	things.o	\
	trader.o	\
	util.o		\
	weapons.o	\
	wear.o		\
	wizard.o	\
	rogue.o	

CFILES=	vers.c		\
	chase.c		\
	command.c	\
	daemon.c	\
	daemons.c	\
	fight.c		\
	encumb.c	\
	init.c		\
	io.c		\
	list.c		\
	main.c		\
	maze.c		\
	misc.c		\
	monsters.c	\
	move.c		\
	new_level.c	\
	options.c	\
	outside.c	\
	pack.c		\
	passages.c	\
	player.c	\
	potions.c	\
	rings.c		\
	rip.c		\
	rooms.c		\
	save.c		\
	scrolls.c	\
	shops.c		\
	sticks.c	\
	things.c	\
	trader.c	\
	util.c		\
	weapons.c	\
	wear.c		\
	wizard.c	\
	rogue.c	


CFLAGS= 
TERMLIB= -ltermlib
CRLIB=	 -lcurses
LANLIB= -ln

a.out: $(HDRS) $(OBJS)
	     $(CC) -g $(LDFLAGS) $(OBJS) $(TERMLIB) $(CRLIB) $(LANLIB)

chase.o:	rogue.h
command.o:	rogue.h
command.o:	mach_dep.h
daemon.o:	rogue.h
daemons.o:	rogue.h
edit.o:		mach_dep.h
edit.o:		rogue.h
encumb.o:	rogue.h
fight.o:	rogue.h
init.o:		rogue.h
init.o:		mach_dep.h
io.o:		rogue.h
list.o:		rogue.h
main.o:		mach_dep.h
main.o:		network.h
main.o:		rogue.h
maze.o:		rogue.h
misc.o:		rogue.h
monsters.o:	rogue.h
move.o:		rogue.h
new_level.o:	rogue.h
options.o:	rogue.h
outside.o:	rogue.h
pack.o:		rogue.h
passages.o:	rogue.h
player.o:	rogue.h
potions.o:	rogue.h
rings.o:	rogue.h
rip.o:		mach_dep.h
rip.o:		network.h
rip.o:		rogue.h
rogue.o:	rogue.h
rooms.o:	rogue.h
save.o:		rogue.h
scrolls.o:	rogue.h
shops.o:	rogue.h
sticks.o:	rogue.h
things.o:	rogue.h
trader.o:	rogue.h
util.o:		rogue.h
weapons.o:	rogue.h
wear.o:		rogue.h
wizard.o:	rogue.h
