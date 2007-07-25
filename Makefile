#
# Makefile for rogue
#


HDRS=	rogue.h mach_dep.h network.h
OBJS=	vers.o	chase.o	command.o daemon.o daemons.o fight.o encumb.o \
	init.o io.o list.o main.o maze.o misc.o monsters.o move.o \
	new_level.o options.o outside.o pack.o passages.o player.o \
	potions.o rings.o rip.o rooms.o	save.o scrolls.o shops.o \
	sticks.o things.o trader.o util.o weapons.o wear.o wizard.o \
	overlay.o log.o	rogue.o	

CFILES=	vers.c	chase.c	command.c daemon.c daemons.c fight.c encumb.c \
	init.c io.c list.c main.c maze.c misc.c monsters.c move.c \
	new_level.c options.c outside.c pack.c passages.c player.c \
	potions.c rings.c rip.c rooms.c	save.c scrolls.c shops.c \
	sticks.c things.c trader.c util.c weapons.c wear.c wizard.c \
	overlay.c log.c	rogue.c	

LDFLAGS= -O
CFLAGS= -O -DBSD
LIBS= -lcurses -ltermlib
#LANLIB= -ln

all: arogue

arogue: $(HDRS) $(OBJS)
	     $(CC) -o $@ $(LDFLAGS) $(OBJS) $(LIBS)

install: arogue
	install -s $(DESTDIR)bin/@sys/arogue

clean: 
	rm -f ${OBJS} core
