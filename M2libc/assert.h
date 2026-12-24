#ifndef _ASSERT_H
#define _ASSERT_H

#ifdef __M2__
#include <assert.c>
#else
void assert(int condition);
#endif

#endif
