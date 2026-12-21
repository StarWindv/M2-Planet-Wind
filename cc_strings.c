/* Copyright (C) 2016 Jeremiah Orians
 * Copyright (C) 2018 Jan (janneke) Nieuwenhuizen <janneke@gnu.org>
 * This file is part of M2-Planet.
 *
 * M2-Planet is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * M2-Planet is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with M2-Planet.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "cc.h"
#include <stdint.h>

struct token_list* emit(char *s, struct token_list* head);
void require(int bool, char* error);

char upcase(char a)
{
	if(in_set(a, "abcdefghijklmnopqrstuvwxyz"))
	{
		a = a - 32;
	}

	return a;
}


int char2hex(int c)
{
	if (c >= '0' && c <= '9') return (c - 48);
	else if (c >= 'a' && c <= 'f') return (c - 87);
	else if (c >= 'A' && c <= 'F') return (c - 55);
	else return -1;
}

int hexify(int c, int high)
{
	int i = char2hex(c);

	if(0 > i)
	{
		fputs("Tried to print non-hex number\n", stderr);
		exit(EXIT_FAILURE);
	}

	if(high)
	{
		i = i << 4;
	}
	return i;
}

int digit_is_octal(char digit)
{
	return digit >= '0' && digit <= '7';
}

int parse_octal_escape_code(char* digits)
{
	int result = 0;
	int i = 0;
	while(digit_is_octal(digits[i]) && i < 3)
	{
		result = result * 8;
		result = result + (digits[i] - '0');

		i = i + 1;
	}
	/* implementation defined behavior: Octals above 0177 (127) wrap around in 2s complement. Same as GCC. */
	while(result > 127)
	{
		result = result - 256;
	}

	return result;
}

int amount_of_escaped_chars_to_skip(char* string)
{
	if (string[1] == 'x') return 3;
	else if (digit_is_octal(string[1]))
	{
		int i = 2;
		while(digit_is_octal(string[i]) && i < 4)
		{
			i = i + 1;
		}
		return i - 1;
	}

	return 1;
}

/* Lookup escape values */
int escape_lookup(char* c)
{
	if('\\' != c[0]) return c[0];

	if(c[1] == 'x')
	{
		int t1 = hexify(c[2], TRUE);
		int t2 = hexify(c[3], FALSE);
		return t1 + t2;
	}
	else if(c[1] == 'a') return 7;
	else if(c[1] == 'b') return 8;
	else if(c[1] == 't') return 9;
	else if(c[1] == 'n') return 10;
	else if(c[1] == 'v') return 11;
	else if(c[1] == 'f') return 12;
	else if(c[1] == 'r') return 13;
	else if(c[1] == 'e') return 27;
	else if(c[1] == '"') return 34;
	else if(c[1] == '\'') return 39;
	else if(c[1] == '\\') return 92;
	else if(c[1] == '?') return 63;
	else if(digit_is_octal(c[1])) return parse_octal_escape_code(c + 1);

	fputs("Unknown escape received: ", stderr);
	fputs(c, stderr);
	fputs(" Unable to process\n", stderr);
	exit(EXIT_FAILURE);
}

int wind_append_number(char* out, int pos, int value)
{
	if(value >= 100)
	{
		out[pos] = '0' + value / 100;
		pos = pos + 1;
		value = value % 100;
		out[pos] = '0' + value / 10;
		pos = pos + 1;
		out[pos] = '0' + value % 10;
		pos = pos + 1;
	}
	else if(value >= 10)
	{
		out[pos] = '0' + value / 10;
		pos = pos + 1;
		out[pos] = '0' + value % 10;
		pos = pos + 1;
	}
	else
	{
		out[pos] = '0' + value;
		pos = pos + 1;
	}
	return pos;
}

/* Format a C string token as WindAssembly @[byte(1)] data lines.
 * Byte data is used instead of @[chars] to avoid assembler issues with
 * punctuation inside string literals. */
char* parse_string_wind(char* string)
{
	int len = string_length(string);
	char* out = calloc(len * 4 + (len / 16 + 4) * 20 + 128, sizeof(char));
	require(NULL != out, "Exhausted available memory while formatting Wind string\n");
	int pos = 0;
	int count = 0;
	char* s = string + 1;

	while('"' != s[0] && 0 != s[0])
	{
		int c;
		if('\\' == s[0])
		{
			c = escape_lookup(s) & 0xFF;
			s = s + amount_of_escaped_chars_to_skip(s) + 1;
		}
		else
		{
			c = s[0] & 0xFF;
			s = s + 1;
		}

		if(0 == count)
		{
			pos = pos + copy_string(out + pos, "@[byte(1)] ", 64);
		}
		else
		{
			out[pos] = ',';
			pos = pos + 1;
		}
		pos = wind_append_number(out, pos, c);
		count = count + 1;
		if(16 == count)
		{
			out[pos] = '\n';
			pos = pos + 1;
			count = 0;
		}
	}

	if(0 == count)
	{
		pos = pos + copy_string(out + pos, "@[byte(1)] 0\n", 64);
	}
	else
	{
		out[pos] = ',';
		pos = pos + 1;
		pos = wind_append_number(out, pos, 0);
		out[pos] = '\n';
		pos = pos + 1;
	}
	out[pos] = 0;
	return out;
}
