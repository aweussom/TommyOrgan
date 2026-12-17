/* SPDX-License-Identifier: GPL-2.0-or-later
 * glue.c - what setBfree's engine needs of its MIDI layer, without the layer: a table of its named control functions.
 *
 * In setBfree, midi.c, program.c and state.c map CCs, load programmes and mirror every change to a user interface. The plug-in does
 * all of that itself, so here a control function is only remembered, and a change is told to nobody.
 */
#include "glue.h"

#include "src/midi.h"

#include <stdlib.h>
#include <string.h>

double SampleRateD = 48000.0; /* the engine computes at this rate only (see organ_engine.cpp) */

#define MAX_FUNCTIONS 128

struct functions {
	int count;
	struct {
		const char* name;
		void (*fn) (void*, unsigned char);
		void* d;
	} item[MAX_FUNCTIONS];
};

void*
tommyAllocFunctions (void)
{
	return calloc (1, sizeof (struct functions));
}

void
tommyFreeFunctions (void* m)
{
	free (m);
}

void
useMIDIControlFunction (void* m, const char* cfname, void (*f) (void*, unsigned char), void* d)
{
	struct functions* t = (struct functions*)m;
	if (t->count < MAX_FUNCTIONS) {
		t->item[t->count].name = cfname;
		t->item[t->count].fn   = f;
		t->item[t->count].d    = d;
		t->count++;
	}
}

void
callMIDIControlFunction (void* m, const char* cfname, unsigned char val)
{
	struct functions* t = (struct functions*)m;
	for (int i = 0; i < t->count; ++i)
		if (!strcmp (t->item[i].name, cfname))
			t->item[i].fn (t->item[i].d, val);
}

void
notifyControlChangeByName (void* m, const char* cfname, unsigned char val)
{
	(void)m;
	(void)cfname;
	(void)val;
}

void
notifyControlChangeById (void* m, int id, unsigned char val)
{
	(void)m;
	(void)id;
	(void)val;
}
