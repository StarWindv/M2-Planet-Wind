#ifndef _GETOPT_H
#define _GETOPT_H

#define no_argument 0
#define required_argument 1
#define optional_argument 2

struct option
{
	char* name;
	int has_arg;
	int* flag;
	int val;
};

#ifdef __M2__
#include <getopt.c>
#else
extern char* optarg;
extern int optind;
extern int opterr;
extern int optopt;

extern int getopt(int argc, char* argv[], char const* optstring);
extern int getopt_long(int argc, char* argv[], char const* shortopts,
	struct option const* longopts, int* longind);
#endif

#endif
