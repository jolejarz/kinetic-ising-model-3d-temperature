/**************************************************************
***************************************************************
*** 
***   commands.h
***
***   Jason Olejarz
***   2011-01-25
***
***   This file sets up the command arrays.
***
***************************************************************
**************************************************************/

enum {type_double, type_int, type_short_int, type_string, type_unsigned_long_int};

double arg_double[32];
int arg_int[32];
short int arg_short_int[32];
char arg_string[32][32];
unsigned long int arg_unsigned_long_int[32];

// data
void cmd_3darray();
void cmd_arraydiag();
void cmd_arrayxyz();
void cmd_bins();
void cmd_clusters();
void cmd_cnt();
void cmd_dd();
void cmd_dindex();
void cmd_disp();
void cmd_dt();
void cmd_flt();
void cmd_index();
void cmd_minmax();
void cmd_receive();
void cmd_sd();
void cmd_send();
void cmd_tag();
// file
void cmd_load();
void cmd_loadtext();
void cmd_save();
void cmd_savetext();
void cmd_xy();
// list
void cmd_dl();
void cmd_sl();
// loop
void cmd_lp();
void cmd_lpseed();
void cmd_randinit();
void cmd_tsc();
// plot
void cmd_anrt();
void cmd_anstep();
void cmd_clspins();
void cmd_spins();
// run
void cmd_run14();
void cmd_run7();
void cmd_run7F();
void cmd_run7_2d();
// save
void cmd_fbr();
void cmd_fcl();
void cmd_fcorr();
void cmd_fcorr3d();
void cmd_fe();
void cmd_fedrop();
void cmd_fm();
void cmd_fmabs();
void cmd_fs();
void cmd_ft();
void cmd_incT();
void cmd_perc();
void cmd_svseed();
// set
void cmd_af();
void cmd_blkinit();
void cmd_block();
void cmd_blockrev();
void cmd_cpcur();
void cmd_cpinit();
void cmd_reset();
void cmd_rnglcg();
void cmd_rngmt();
void cmd_seed();
void cmd_set();
void cmd_setF();
void cmd_settsc();
// step
void cmd_avgdeltae();
void cmd_check();
void cmd_checkdrop();
void cmd_edrops();
void cmd_energy();
void cmd_equstop();
void cmd_equtable();
void cmd_flips();
void cmd_mag();
void cmd_movie1();
void cmd_movie2();
void cmd_movie3();
void cmd_movie4();
void cmd_slabstop();
void cmd_slabnc0();
void cmd_slabnc1();
void cmd_swstop();
void cmd_time();
void cmd_trigs();
void cmd_trigt();
void cmd_trigtonce();

int main();

char *cmd_name[]=
{
	/* data */
	"3darray",
	"arraydiag",
	"arrayxyz",
	"bins",
	"clusters",
	"cnt",
	"dd",
	"dindex",
	"disp",
	"dt",
	"flt",
	"index",
	"minmax",
	"receive",
	"sd",
	"send",
	"tag",
	/* file */
	"load",
	"loadtext",
	"save",
	"savetext",
	"xy",
	/* list */
	"dl",
	"sl",
	/* loop */
	"lp",
	"lpseed",
	"randinit",
	"tsc",
	/* plot */
	"anrt",
	"anstep",
	"clspins",
	"spins",
	/* run */
	"run14",
	"run7",
	"run7F",
	"run7_2d",
	/* save */
	"fbr",
	"fcl",
	"fcorr",
	"fcorr3d",
	"fe",
	"fedrop",
	"fm",
	"fmabs",
	"fs",
	"ft",
	"incT",
	"perc",
	"svseed",
	/* set */
	"af",
	"blkinit",
	"block",
	"blockrev",
	"cpcur",
	"cpinit",
	"reset",
	"rnglcg",
	"rngmt",
	"seed",
	"set",
	"setF",
	"settsc",
	/* step */
	"avgdeltae",
	"check",
	"checkdrop",
	"edrops",
	"energy",
	"equstop",
	"equtable",
	"flips",
	"mag",
	"movie1",
	"movie2",
	"movie3",
	"movie4",
	"slabstop",
	"slabnc0",
	"slabnc1",
	"swstop",
	"time",
	"trigs",
	"trigt",
	"trigtonce",
	/* exit / quit */
	"exit",
	"quit"
};
void (*functions[])()=
{
	/* data */
	cmd_3darray,
	cmd_arraydiag,
	cmd_arrayxyz,
	cmd_bins,
	cmd_clusters,
	cmd_cnt,
	cmd_dd,
	cmd_dindex,
	cmd_disp,
	cmd_dt,
	cmd_flt,
	cmd_index,
	cmd_minmax,
	cmd_receive,
	cmd_sd,
	cmd_send,
	cmd_tag,
	/* file */
	cmd_load,
	cmd_loadtext,
	cmd_save,
	cmd_savetext,
	cmd_xy,
	/* list */
	cmd_dl,
	cmd_sl,
	/* loop */
	cmd_lp,
	cmd_lpseed,
	cmd_randinit,
	cmd_tsc,
	/* plot */
	cmd_anrt,
	cmd_anstep,
	cmd_clspins,
	cmd_spins,
	/* run */
	cmd_run14,
	cmd_run7,
	cmd_run7F,
	cmd_run7_2d,
	/* save */
	cmd_fbr,
	cmd_fcl,
	cmd_fcorr,
	cmd_fcorr3d,
	cmd_fe,
	cmd_fedrop,
	cmd_fm,
	cmd_fmabs,
	cmd_fs,
	cmd_ft,
	cmd_incT,
	cmd_perc,
	cmd_svseed,
	/* set */
	cmd_af,
	cmd_blkinit,
	cmd_block,
	cmd_blockrev,
	cmd_cpcur,
	cmd_cpinit,
	cmd_reset,
	cmd_rnglcg,
	cmd_rngmt,
	cmd_seed,
	cmd_set,
	cmd_setF,
	cmd_settsc,
	/* step */
	cmd_avgdeltae,
	cmd_check,
	cmd_checkdrop,
	cmd_edrops,
	cmd_energy,
	cmd_equstop,
	cmd_equtable,
	cmd_flips,
	cmd_mag,
	cmd_movie1,
	cmd_movie2,
	cmd_movie3,
	cmd_movie4,
	cmd_slabstop,
	cmd_slabnc0,
	cmd_slabnc1,
	cmd_swstop,
	cmd_time,
	cmd_trigs,
	cmd_trigt,
	cmd_trigtonce,
	/* exit / quit */
	0,
	0
};
int num_args[]=
{
	/* data */
		/* 3darray */	5,
		/* arraydiag */	4,
		/* arrayxyz */	4,
		/* bins */	2,
		/* clusters */	1,
		/* cnt */	3,
		/* dd */	1,
		/* dindex */	0,
		/* disp */	3,
		/* dt */	0,
		/* flt */	3,
		/* index */	2,
		/* minmax */	1,
		/* receive */	0,
		/* sd */	0,
		/* send */	0,
		/* tag */	2,
	/* file */
		/* load */	2,
		/* loadtext */	2,
		/* save */	2,
		/* savetext */	2,
		/* xy */	3,
	/* list */
		/* dl */	2,
		/* sl */	1,
	/* loop */
		/* lp */	3,
		/* lpseed */	5,
		/* randinit */	3,
		/* tsc */	2,
	/* plot */
		/* anrt */	15,
		/* anstep */	9,
		/* clspins */	4,
		/* spins */	6,
	/* run */
		/* run14 */	2,
		/* run7 */	2,
		/* run7F */	2,
		/* run7_2d */	2,
	/* save */
		/* fbr */	5,
		/* fcl */	5,
		/* fcorr */	14,
		/* fcorr3d */	11,
		/* fe */	4,
		/* fedrop */	7,
		/* fm */	4,
		/* fmabs */	4,
		/* fs */	4,
		/* ft */	4,
		/* incT */	3,
		/* perc */	8,
		/* svseed */	5,
	/* set */
		/* af */	2,
		/* blkinit */	2,
		/* block */	8,
		/* blockrev */	7,
		/* cpcur */	1,
		/* cpinit */	1,
		/* reset */	5,
		/* rnglcg */	1,
		/* rngmt */	1,
		/* seed */	3,
		/* set */	10,
		/* setF */	10,
		/* settsc */	1,
	/* step */
		/* avgdeltae */	4,
		/* check */	3,
		/* checkdrop */	9,
		/* edrops */	13,
		/* energy */	4,
		/* equstop */	9,
		/* equtable */	11,
		/* flips */	4,
		/* mag */	4,
		/* movie1 */	7,
		/* movie2 */	11,
		/* movie3 */	10,
		/* movie4 */	11,
		/* slabstop */	10,
		/* slabnc0 */	14,
		/* slabnc1 */	14,
		/* swstop */	6,
		/* time */	4,
		/* trigs */	5,
		/* trigt */	5,
		/* trigtonce */	5,
	/* exit / quit */
		/* exit */	0,
		/* quit */	0
};
int arg_types[][32]=
{
	/* data */
		/* 3darray */	{type_short_int, type_int, type_short_int, type_string, type_string},
		/* arraydiag */	{type_short_int, type_int, type_short_int, type_string},
		/* arrayxyz */	{type_short_int, type_int, type_short_int, type_string},
		/* bins */	{type_short_int, type_int},
		/* clusters */	{type_short_int},
		/* cnt */	{type_short_int, type_double, type_double},
		/* dd */	{type_short_int},
		/* dindex */	{},
		/* disp */	{type_short_int, type_int, type_int},
		/* dt */	{},
		/* flt */	{type_short_int, type_double, type_double},
		/* index */	{type_short_int, type_int},
		/* minmax */	{type_short_int},
		/* receive */	{},
		/* sd */	{},
		/* send */	{},
		/* tag */	{type_short_int, type_short_int},
	/* file */
		/* load */	{type_short_int, type_string},
		/* loadtext */	{type_short_int, type_string},
		/* save */	{type_short_int, type_string},
		/* savetext */	{type_short_int, type_string},
		/* xy */	{type_short_int, type_short_int, type_string},
	/* list */
		/* dl */	{type_short_int, type_short_int},
		/* sl */	{type_short_int},
	/* loop */
		/* lp */	{type_short_int, type_int, type_short_int},
		/* lpseed */	{type_short_int, type_short_int, type_short_int, type_short_int, type_int},
		/* randinit */	{type_short_int, type_short_int, type_double},
		/* tsc */	{type_short_int, type_short_int},
	/* plot */
		/* anrt */	{type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_double, type_double, type_double, type_double, type_double, type_short_int, type_string, type_string, type_string, type_string},
		/* anstep */	{type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_double, type_double, type_string, type_string},
		/* clspins */	{type_short_int, type_int, type_string, type_string},
		/* spins */	{type_short_int, type_short_int, type_int, type_short_int, type_string, type_string},
	/* run */
		/* run14 */	{type_short_int, type_short_int},
		/* run7 */	{type_short_int, type_short_int},
		/* run7F */	{type_short_int, type_short_int},
		/* run7_2d */	{type_short_int, type_short_int},
	/* save */
		/* fbr */	{type_short_int, type_short_int, type_short_int, type_short_int, type_int},
		/* fcl */	{type_short_int, type_short_int, type_short_int, type_short_int, type_int},
		/* fcorr */	{type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_int},
		/* fcorr3d */	{type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_int},
		/* fe */	{type_short_int, type_short_int, type_short_int, type_int},
		/* fedrop */	{type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_int},
		/* fm */	{type_short_int, type_short_int, type_short_int, type_int},
		/* fmabs */	{type_short_int, type_short_int, type_short_int, type_int},
		/* fs */	{type_short_int, type_short_int, type_short_int, type_int},
		/* ft */	{type_short_int, type_short_int, type_short_int, type_int},
		/* incT */	{type_short_int, type_short_int, type_double},
		/* perc */	{type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_int},
		/* svseed */    {type_short_int, type_short_int, type_short_int, type_short_int, type_int},
	/* set */
		/* af */	{type_short_int, type_short_int},
		/* blkinit */	{type_short_int, type_int},
		/* block */	{type_short_int, type_short_int, type_int, type_int, type_int, type_int, type_int, type_int},
		/* blockrev */	{type_short_int, type_int, type_int, type_int, type_int, type_int, type_int},
		/* cpcur */	{type_short_int},
		/* cpinit */	{type_short_int},
		/* reset */	{type_short_int, type_unsigned_long_int, type_double, type_double, type_double},
		/* rnglcg */	{type_short_int},
		/* rngmt */	{type_short_int},
		/* seed */	{type_short_int, type_double, type_double},
		/* set */	{type_short_int, type_short_int, type_int, type_int, type_int, type_unsigned_long_int, type_double, type_double, type_double, type_int},
		/* setF */	{type_short_int, type_short_int, type_int, type_int, type_int, type_unsigned_long_int, type_double, type_double, type_double, type_int},
		/* settsc */	{type_short_int},
	/* step */
		/* avgdeltae */	{type_short_int, type_short_int, type_short_int, type_short_int},
		/* check */	{type_short_int, type_short_int, type_double},
		/* checkdrop */	{type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_int},
		/* edrops */	{type_short_int, type_short_int, type_short_int, type_short_int, type_int, type_short_int, type_short_int, type_short_int, type_double, type_double, type_double, type_double, type_int},
		/* energy */	{type_short_int, type_short_int, type_short_int, type_short_int},
		/* equstop */	{type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_int, type_short_int, type_int},
		/* equtable */	{type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_unsigned_long_int, type_double, type_int},
		/* flips */	{type_short_int, type_short_int, type_short_int, type_unsigned_long_int},
		/* mag */	{type_short_int, type_short_int, type_short_int, type_short_int},
		/* movie1 */	{type_short_int, type_short_int, type_short_int, type_int, type_double, type_double, type_double},
		/* movie2 */	{type_short_int, type_short_int, type_double, type_double, type_int, type_short_int, type_int, type_int, type_double, type_double, type_double},
		/* movie3 */	{type_short_int, type_short_int, type_double, type_double, type_int, type_short_int, type_int, type_double, type_double, type_double},
		/* movie4 */	{type_short_int, type_short_int, type_double, type_double, type_int, type_short_int, type_int, type_double, type_double, type_double, type_double},
		/* slabstop */	{type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_int, type_double, type_short_int, type_int},
		/* slabnc0 */	{type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_int, type_double, type_short_int, type_short_int, type_short_int, type_short_int, type_int, type_int},
		/* slabnc1 */	{type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_short_int, type_int, type_double, type_short_int, type_short_int, type_short_int, type_short_int, type_int, type_int},
		/* swstop */	{type_short_int, type_short_int, type_short_int, type_short_int, type_double, type_int},
		/* time */	{type_short_int, type_short_int, type_short_int, type_short_int},
		/* trigs */	{type_short_int, type_short_int, type_short_int, type_unsigned_long_int, type_short_int},
		/* trigt */	{type_short_int, type_short_int, type_short_int, type_double, type_short_int},
		/* trigtonce */	{type_short_int, type_short_int, type_short_int, type_double, type_int},
	/* exit / quit */
		/* exit */	{},
		/* quit */	{}
};

