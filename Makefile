# Makefile
# RasMol2 Molecular Graphics
# Roger Sayle, March 1995
# Version 2.6
#
# Modernised build: targets a current gcc/clang + SDL2 instead of
# 1990s Unix compilers and raw X11/Xlib. See sdlwin.c for the display
# backend that replaced x11win.c.

CC = gcc
CFLAGS = -g -g -O0 -finline-functions $(shell sdl2-config --cflags) -Wno-old-style-definition -Wno-implicit-function-declaration -Wno-implicit-int -Wno-return-type -Wno-unused-result

# For Debugging use LFLAGS =
LFLAGS =

LIBS = -lpng -lGL -lm $(shell sdl2-config --libs)


SRCS = rasmol.c molecule.c infile.c transfor.c command.c abstree.c \
       render.c repres.c sdlwin.c pixutils.c outfile.c script.c

OBJS = rasmol.o molecule.o infile.o transfor.o command.o abstree.o \
       render.o repres.o sdlwin.o sdl_lang.o sdl_ui.o sdl_atom3d.o sdl_anaglyph.o sdl_cif.o sdl_fetch.o sdl_measure.o sdl_reaction.o sdl_enzyme.o sdl_hbonds.o sdl_orbitals.o sdl_funcgroups.o sdl_electrochem.o sdl_crystal.o sdl_predict.o sdl_titration.o sdl_irspec.o sdl_nmr.o sdl_ms.o sdl_conform.o sdl_phase.o sdl_decay.o sdl_vsepr.o sdl_smart.o sdl_export3d.o sdl_labtools.o sdl_dialogs.o sdl_gl.o pixutils.o outfile.o script.o


rasmol:		$(OBJS)
		$(CC) -o rasmol $(LFLAGS) $(OBJS) $(LIBS)
		chmod 755 rasmol

rasmol.o:	rasmol.c rasmol.h molecule.h transfor.h command.h \
		abstree.h render.h graphics.h pixutils.h outfile.h
		$(CC) -c $(CFLAGS) rasmol.c

molecule.o:	molecule.c molecule.h rasmol.h command.h abstree.h \
		transfor.h render.h
		$(CC) -c $(CFLAGS) molecule.c

infile.o:	infile.c infile.h
		$(CC) -c $(CFLAGS) infile.c

transfor.o:	transfor.c transfor.h rasmol.h molecule.h command.h \
		abstree.h render.h graphics.h
		$(CC) -c $(CFLAGS) transfor.c

command.o:	command.c command.h rasmol.h tokens.h abstree.h \
		molecule.h transfor.h render.h graphics.h pixutils.h \
                outfile.h
		$(CC) -c $(CFLAGS) command.c

abstree.o:	abstree.c abstree.h rasmol.h molecule.h
		$(CC) -c $(CFLAGS) abstree.c

render.o:	render.c render.h rasmol.h molecule.h transfor.h \
		command.h abstree.h graphics.h pixutils.h
		$(CC) -c $(CFLAGS) render.c

repres.o:	repres.c repres.h rasmol.h
		$(CC) -c $(CFLAGS) repres.c

sdlwin.o:	sdlwin.c graphics.h rasmol.h command.h
		$(CC) -c $(CFLAGS) sdlwin.c

pixutils.o:	pixutils.c pixutils.h rasmol.h font.h molecule.h \
		transfor.h render.h graphics.h
		$(CC) -c $(CFLAGS) pixutils.c

outfile.o:	outfile.c outfile.h rasmol.h molecule.h command.h \
		abstree.h transfor.h render.h graphics.h pixutils.h \
		script.h
		$(CC) -c $(CFLAGS) outfile.c

script.o:	script.c script.h rasmol.h molecule.h command.h \
		abstree.h transfor.h render.h graphics.h pixutils.h
		$(CC) -c $(CFLAGS) script.c


cflow:
		cflow -I/usr/local/include $(SRCS)

clean:
		rm -f rasmol $(OBJS)

sdl_lang.o: sdl_lang.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_lang.c

sdl_ui.o: sdl_ui.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_ui.c

sdl_atom3d.o: sdl_atom3d.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_atom3d.c

sdl_anaglyph.o: sdl_anaglyph.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_anaglyph.c

sdl_cif.o: sdl_cif.c sdl_gui.h infile.h
	$(CC) $(CFLAGS) -c sdl_cif.c

sdl_fetch.o: sdl_fetch.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_fetch.c

sdl_measure.o: sdl_measure.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_measure.c

sdl_reaction.o: sdl_reaction.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_reaction.c

sdl_enzyme.o: sdl_enzyme.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_enzyme.c

sdl_hbonds.o: sdl_hbonds.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_hbonds.c

sdl_orbitals.o: sdl_orbitals.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_orbitals.c

sdl_funcgroups.o: sdl_funcgroups.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_funcgroups.c

sdl_electrochem.o: sdl_electrochem.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_electrochem.c

sdl_crystal.o: sdl_crystal.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_crystal.c

sdl_predict.o: sdl_predict.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_predict.c

sdl_titration.o: sdl_titration.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_titration.c

sdl_irspec.o: sdl_irspec.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_irspec.c

sdl_nmr.o: sdl_nmr.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_nmr.c

sdl_ms.o: sdl_ms.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_ms.c

sdl_conform.o: sdl_conform.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_conform.c

sdl_phase.o: sdl_phase.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_phase.c

sdl_decay.o: sdl_decay.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_decay.c

sdl_labtools.o: sdl_labtools.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_labtools.c

sdl_dialogs.o: sdl_dialogs.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_dialogs.c

sdl_gl.o: sdl_gl.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_gl.c

sdl_vsepr.o: sdl_vsepr.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_vsepr.c

sdl_smart.o: sdl_smart.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_smart.c

sdl_export3d.o: sdl_export3d.c sdl_gui.h
	$(CC) $(CFLAGS) -c sdl_export3d.c
