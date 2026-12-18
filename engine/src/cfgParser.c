/* setBfree - DSP tonewheel organ
 *
 * Copyright (C) 2003-2004 Fredrik Kilander <fk@dsv.su.se>
 * Copyright (C) 2008-2018 Robin Gareus <robin@gareus.org>
 * Copyright (C) 2012 Will Panther <pantherb@setbfree.org>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

/*
 * config.c --- Parse a configuration file and build a key,value structure.
 * 14-may-2004/FK Dropped rotsim.
 */

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <assert.h>
#include <ctype.h>
#include <locale.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

#include "cfgParser.h"

#include <locale.h>
#include <ctype.h>
#include "global_inst.h" /* LOCALEGUARD */

/* TommyOrgan: only the readers of one parameter are left. Nothing reads files or a command line here. */


void
showConfigfileContext (ConfigContext* cfg, const char* msg)
{
	assert (cfg != NULL);
	assert (msg != NULL);

	fprintf (stderr,
	         "%s:line %d:name %s:value %s:%s\n",
	         cfg->fname,
	         cfg->linenr,
	         cfg->name,
	         cfg->value,
	         msg);
}

void
configIntUnparsable (ConfigContext* cfg)
{
	assert (cfg != NULL);
	showConfigfileContext (cfg, "value is not an integer");
}

void
configDoubleUnparsable (ConfigContext* cfg)
{
	assert (cfg != NULL);
	showConfigfileContext (cfg, "value is not a real");
}

void
configDoubleOutOfRange (ConfigContext* cfg,
                        double         lowest,
                        double         highest)
{
	char buf[256];
	assert (cfg != NULL);
	sprintf (buf, "real value out of range (%lf -- %lf)", lowest, highest);
	showConfigfileContext (cfg, buf);
}

void
configIntOutOfRange (ConfigContext* cfg, int lowest, int highest)
{
	char buf[256];
	assert (cfg != NULL);
	sprintf (buf, "integer value out of range (%d -- %d)", lowest, highest);
	showConfigfileContext (cfg, buf);
}

/*
 * Assigns an sample range integer from the configuration context's value.
 * If the value is real (contains a period), it is interpreted as a
 * normalised quantity (-1.0 -- 1.0) and multiplied with 32767.0.
 * Otherwise the value is interpreted to be an integer and is assigned
 * as it is.
 */
void
setConfigRangeInt (int* vp, ConfigContext* cfg)
{
	assert (vp != NULL);
	assert (cfg != NULL);

	if (strchr (cfg->value, '.') != NULL) {
		LOCALEGUARD_START;
		double d;
		if (sscanf (cfg->value, "%lf", &d) == 1) {
			*vp = (int)(32767.0 * d);
		} else {
			configDoubleUnparsable (cfg);
		}
		LOCALEGUARD_END;
	} else {
		int k;
		if (sscanf (cfg->value, "%d", &k) == 1) {
			*vp = k;
		} else {
			configIntUnparsable (cfg);
		}
	}
}

/*
 * Assigns an integer from the configuration context's value.
 */
void
setConfigInt (int* vp, ConfigContext* cfg)
{
	int k;
	assert (vp != NULL);
	assert (cfg != NULL);
	if (sscanf (cfg->value, "%d", &k) == 1) {
		*vp = k;
	} else {
		configIntUnparsable (cfg);
	}
}

/*
 * Assigns a double from the configuration context's value.
 */
void
setConfigDouble (double* vp, ConfigContext* cfg)
{
	double d;
	assert (vp != NULL);
	assert (cfg != NULL);
	LOCALEGUARD_START;
	if (sscanf (cfg->value, "%lf", &d) == 1) {
		*vp = d;
	} else {
		configDoubleUnparsable (cfg);
	}
	LOCALEGUARD_END;
}

/*
 * Returns the configuration entry's value string.
 */
const char*
getConfigValue (ConfigContext* cfg)
{
	return cfg->value;
}

/*
 * Helper function for other module's config routines.
 * This routine compares the supplied parameter name with the name
 * in the configuration context struct and when a match is found,
 * attempts to set the target of the supplied storage pointer.
 * @param par  Pointer to the parameter name string.
 * @param cfg  Pointer to the configuration context.
 * @param dp   Pointer the double to set if a match is found.
 * @returns    Zero if the parameter name did not match the name in
 *             the context, 1 if it did and an assignment was made
 *             -1 if the name matched but no assignment was made.
 */
int
getConfigParameter_d (const char* par, ConfigContext* cfg, double* dp)
{
	assert (par != NULL);
	assert (cfg != NULL);
	assert (dp != NULL);

	if (strcasecmp (cfg->name, par) == 0) {
		LOCALEGUARD_START;
		double a;
		if (sscanf (cfg->value, "%lf", &a) == 1) {
			*dp = a;
		} else {
			configDoubleUnparsable (cfg);
			LOCALEGUARD_END;
			return -1;
		}
		LOCALEGUARD_END;
		return 1;
	}
	return 0;
}

/*
 * Helper function for other module's config routines.
 * This routine compares the supplied parameter name with the name
 * in the configuration context struct and when a match is found,
 * attempts to set the target of the supplied storage pointer.
 * @param par  Pointer to the parameter name string.
 * @param cfg  Pointer to the configuration context.
 * @param ip   Pointer the int to set if a match is found.
 * @returns    Zero if the parameter name did not match the name in
 *             the context, 1 if it did and an assignment was made
 *             -1 if the name matched but no assignment was made.
 */
int
getConfigParameter_i (const char* par, ConfigContext* cfg, int* ip)
{
	assert (par != NULL);
	assert (cfg != NULL);
	assert (ip != NULL);

	if (strcasecmp (cfg->name, par) == 0) {
		int i;
		if (sscanf (cfg->value, "%d", &i) == 1) {
			*ip = i;
		} else {
			configIntUnparsable (cfg);
			return -1;
		}
		return 1;
	}
	return 0;
}

/*
 * Helper function for other module's config routines.
 * This routine compares the supplied parameter name with the name
 * in the configuration context struct and when a match is found,
 * attempts to set the target of the supplied storage pointer.
 * @param par  Pointer to the parameter name string.
 * @param cfg  Pointer to the configuration context.
 * @param fp   Pointer the float to set if a match is found.
 * @returns    Zero if the parameter name did not match the name in
 *             the context, 1 if it did and an assignment was made
 *             -1 if the name matched but no assignment was made.
 */
int
getConfigParameter_f (const char* par, ConfigContext* cfg, float* fp)
{
	assert (par != NULL);
	assert (cfg != NULL);
	assert (fp != NULL);

	if (strcasecmp (cfg->name, par) == 0) {
		LOCALEGUARD_START;
		float a;
		if (sscanf (cfg->value, "%f", &a) == 1) {
			*fp = a;
		} else {
			configDoubleUnparsable (cfg);
			LOCALEGUARD_END;
			return -1;
		}
		LOCALEGUARD_END;
		return 1;
	}
	return 0;
}

/*
 * Range-checking version of getConfigParameter_i(...)
 * @param par  Pointer to the parameter name string.
 * @param cfg  Pointer to the configuration context.
 * @param fp   Pointer the float to set if a match is found.
 * @param lowInc Low limit (inclusive)
 * @param highInc High limit (inclusive)
 * @returns    Zero if the parameter name did not match the name in
 *             the context, 1 if it did and an assignment was made
 *             -1 if the name matched but no assignment was made.
 */
int
getConfigParameter_ir (const char*    par,
                       ConfigContext* cfg,
                       int*           ip,
                       int            lowInc,
                       int            highInc)
{
	int k;
	int rtn;

	assert (ip != NULL);
	assert (lowInc <= highInc);

	rtn = getConfigParameter_i (par, cfg, &k);
	if (rtn == 1) {
		if ((lowInc <= k) && (k <= highInc)) {
			*ip = k;
		} else {
			fprintf (stderr, "Value for config parameter %s is out range (%d--%d).",
			         cfg->name,
			         lowInc,
			         highInc);
			rtn = -1;
		}
	}
	return rtn;
}

/*
 * Double-type with range-checking.
 * @returns    Zero if the parameter name did not match the name in
 *             the context, 1 if it did and an assignment was made
 *             -1 if the name matched but no assignment was made.
 */
int
getConfigParameter_dr (const char*    par,
                       ConfigContext* cfg,
                       double*        dp,
                       double         lowInc,
                       double         highInc)
{
	double d;
	int    rtn;

	assert (dp != NULL);
	assert (lowInc <= highInc);

	rtn = getConfigParameter_d (par, cfg, &d);
	if (rtn == 1) {
		if ((lowInc <= d) && (d <= highInc)) {
			*dp = d;
		} else {
			configDoubleOutOfRange (cfg, lowInc, highInc);
			rtn = -1;
		}
	}
	return rtn;
}

/*
 * Float-type with range-checking.
 * @returns    Zero if the parameter name did not match the name in
 *             the context, 1 if it did and an assignment was made
 *             -1 if the name matched but no assignment was made.
 */
int
getConfigParameter_fr (const char*    par,
                       ConfigContext* cfg,
                       float*         fp,
                       float          lowInc,
                       float          highInc)
{
	double d;
	int    rtn;

	assert (fp != NULL);
	assert (lowInc <= highInc);

	rtn = getConfigParameter_dr (par, cfg, &d, (double)lowInc, (double)highInc);
	if (rtn == 1) {
		*fp = d;
	}
	return rtn;
}
