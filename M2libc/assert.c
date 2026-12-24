/* Minimal assertion helper for M2libc. */
#ifndef _ASSERT_C
#define _ASSERT_C

#include <stdio.h>
#include <stdlib.h>

void assert(int condition)
{
	if(!condition)
	{
		fputs("M2libc assertion failed\n", stderr);
		exit(EXIT_FAILURE);
	}
}

#endif
