/* Minimal getopt/getopt_long for M2libc, adapted from the public-domain
 * implementation by Gregory Pietsch used in picolibc.
 * Supports the subset needed by command-line tools: short options with
 * bundling and attached or separate arguments, long options with --name,
 * --name=value and --name value, and the -- terminator.
 */
#ifndef _GETOPT_C
#define _GETOPT_C

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef __M2__
#include <getopt.h>
#endif

char* optarg = 0;
int optind = 1;
int opterr = 1;
int optopt = '?';

static int getopt_where = 1;
static int getopt_last_optind = 1;
static int getopt_seen_double_dash = 0;

static int getopt_string_equals(char* left, char* right, int length)
{
	int i = 0;
	while(i < length)
	{
		if(left[i] != right[i]) return 0;
		i = i + 1;
	}
	return 1;
}

static int getopt_find_long(struct option const* longopts, char* name, int length)
{
	int index = 0;
	while(longopts[index].name != 0)
	{
		char* candidate = longopts[index].name;
		int candidate_length = 0;
		while(candidate[candidate_length] != 0) candidate_length = candidate_length + 1;
		if(candidate_length == length)
		{
			if(getopt_string_equals(candidate, name, length)) return index;
		}
		index = index + 1;
	}
	return -1;
}

int getopt_long(int argc, char* argv[], char const* shortopts,
	struct option const* longopts, int* longind)
{
	int current;
	char* argument;
	char* name;
	char* equals;
	int length;
	int match;
	int has_arg;
	int char_index;
	char option_char;
	char* cp;
	int needs_arg;

	if(getopt_seen_double_dash) return -1;
	if(optind < 1) optind = 1;
	if(optind != getopt_last_optind)
	{
		getopt_where = 1;
		if(optind == 1) getopt_seen_double_dash = 0;
		getopt_last_optind = optind;
	}
	if(argc <= 0 || argv == 0 || optind >= argc) return -1;

	while(optind < argc)
	{
		argument = argv[optind];
		if(argument == 0)
		{
			optind = optind + 1;
			getopt_where = 1;
			continue;
		}
		if(argument[0] != '-')
		{
			getopt_last_optind = optind;
			return -1;
		}
		if(argument[1] == 0)
		{
			getopt_last_optind = optind;
			return -1;
		}
		if(argument[1] == '-' && argument[2] == 0)
		{
			optind = optind + 1;
			getopt_where = 1;
			getopt_seen_double_dash = 1;
			getopt_last_optind = optind;
			return -1;
		}
		if(argument[1] == '-')
		{
			name = argument + 2;
			equals = strchr(name, '=');
			if(equals == 0)
			{
				length = 0;
				while(name[length] != 0) length = length + 1;
			}
			else
			{
				length = (int)(equals - name);
			}
			match = -1;
			if(longopts != 0) match = getopt_find_long(longopts, name, length);
			if(match < 0)
			{
				optopt = (unsigned char)name[0];
				optind = optind + 1;
				getopt_where = 1;
				getopt_last_optind = optind;
				return '?';
			}
			has_arg = longopts[match].has_arg;
			optarg = 0;
			if(has_arg == no_argument)
			{
				if(equals != 0)
				{
					optopt = (unsigned char)name[0];
					optind = optind + 1;
					getopt_where = 1;
					getopt_last_optind = optind;
					return '?';
				}
			}
			else if(has_arg == required_argument)
			{
				if(equals != 0)
				{
					optarg = equals + 1;
				}
				else if(optind + 1 < argc)
				{
					optind = optind + 1;
					optarg = argv[optind];
				}
				else
				{
					optopt = (unsigned char)name[0];
					optind = optind + 1;
					getopt_where = 1;
					getopt_last_optind = optind;
					return '?';
				}
			}
			else
			{
				if(equals != 0) optarg = equals + 1;
			}
			if(longind != 0) *longind = match;
			optind = optind + 1;
			getopt_where = 1;
			getopt_last_optind = optind;
			if(longopts[match].flag != 0)
			{
				*(longopts[match].flag) = longopts[match].val;
				return 0;
			}
			return longopts[match].val;
		}

		if(getopt_where >= 2)
		{
			argument = argv[optind];
		}
		char_index = getopt_where;
		option_char = argument[char_index];
		if(option_char == 0)
		{
			optind = optind + 1;
			getopt_where = 1;
			continue;
		}
		cp = 0;
		if(shortopts != 0) cp = strchr(shortopts, option_char);
		if(cp == 0 || option_char == ':')
		{
			optopt = (unsigned char)option_char;
			char_index = char_index + 1;
			if(argument[char_index] == 0)
			{
				optind = optind + 1;
				getopt_where = 1;
			}
			else
			{
				getopt_where = char_index;
			}
			getopt_last_optind = optind;
			return '?';
		}
		needs_arg = (cp[1] == ':');
		optarg = 0;
		if(needs_arg)
		{
			if(argument[char_index + 1] != 0)
			{
				optarg = argument + char_index + 1;
				optind = optind + 1;
				getopt_where = 1;
			}
			else if(optind + 1 < argc)
			{
				optind = optind + 1;
				optarg = argv[optind];
				optind = optind + 1;
				getopt_where = 1;
			}
			else
			{
				optopt = (unsigned char)option_char;
				optind = optind + 1;
				getopt_where = 1;
				getopt_last_optind = optind;
				return '?';
			}
		}
		else
		{
			char_index = char_index + 1;
			if(argument[char_index] == 0)
			{
				optind = optind + 1;
				getopt_where = 1;
			}
			else
			{
				getopt_where = char_index;
			}
		}
		optopt = (unsigned char)option_char;
		getopt_last_optind = optind;
		return (int)(unsigned char)option_char;
	}
	getopt_last_optind = optind;
	return -1;
}

int getopt(int argc, char* argv[], char const* optstring)
{
	return getopt_long(argc, argv, optstring, 0, 0);
}

#endif
