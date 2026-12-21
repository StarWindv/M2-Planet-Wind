/* Copyright (C) 2025 Gtker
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

#include "cc_emit.h"

void emit_load_named_immediate(int reg, char* prefix, char* name, char* note);

struct token_list* emit(char *s, struct token_list* head)
{
	struct token_list* t = calloc(1, sizeof(struct token_list));
	require(NULL != t, "Exhausted memory while generating token to emit\n");
	t->next = head;
	t->s = s;
	return t;
}

void emit_out(char* s)
{
	output_list = emit(s, output_list);
}

void emit_label(char* prefix, char* name)
{
	emit_out(prefix);
	emit_out(name);
	emit_out(":\n");
}

char* emit_string;
int emit_string_index;

void emit_to_string(char* s)
{
	emit_string_index = emit_string_index + copy_string(emit_string + emit_string_index, s, MAX_STRING - emit_string_index);
	require(emit_string_index < MAX_STRING, "Instruction exceeds --max-string\n");
	emit_string[emit_string_index] = 0;
}

void reset_emit_string(void)
{
	if(NULL == emit_string) emit_string = calloc(MAX_STRING, sizeof(char));
	require(NULL != emit_string, "Out of memory formatting instruction\n");
	emit_string[0] = 0;
	emit_string_index = 0;
}

void emit_formatted(void)
{
	/* The output list outlives the formatting buffer. */
	char* text = calloc(emit_string_index + 1, sizeof(char));
	require(NULL != text, "Out of memory storing instruction\n");
	copy_string(text, emit_string, emit_string_index);
	emit_out(text);
}

char* register_from_string(int reg)
{
	if(reg == REGISTER_ZERO) return "NR1";
	else if(reg == REGISTER_ONE) return "NR2";
	else if(reg == REGISTER_TEMP) return "NR3";
	else if(reg == REGISTER_BASE) return "FPR";
	else if(reg == REGISTER_RETURN) return "LR";
	else if(reg == REGISTER_STACK) return "TPR";
	else if(reg == REGISTER_LOCALS) return "NR4";
	else if(reg == REGISTER_EMIT_TEMP) return "NR5";
	else if(reg == REGISTER_TEMP2) return "NR6";

	fputs("PROGRAMMING ERROR: Invalid register passed to register_from_string: '", stderr);
	fputs(int2str(reg, 10, FALSE), stderr);
	fputs("'\n.", stderr);
	exit(EXIT_FAILURE);
}

int wind_label_counter;

char* wind_label(char* prefix)
{
	wind_label_counter = wind_label_counter + 1;
	return concat_strings3(prefix, "_", int2str(wind_label_counter, 10, FALSE));
}

char* wind_copy_emit_string(void)
{
	char* text = calloc(emit_string_index + 1, sizeof(char));
	require(NULL != text, "Out of memory storing Wind instruction sequence\n");
	copy_string(text, emit_string, emit_string_index);
	return text;
}

char* wind_magnitude(int value)
{
	if(value == (-2147483647 - 1)) return "2147483648";
	return int2str(-value, 10, FALSE);
}

char* wind_load_value_string(int reg, unsigned size, int is_signed)
{
	char* reg_name = register_from_string(reg);
	char* lab_aligned = wind_label("_WIND_LDA");
	char* lab_done = wind_label("_WIND_LDD");
	char* temp;

	reset_emit_string();
	emit_to_string("LRSFT 3, ");
	emit_to_string(reg_name);
	emit_to_string(" NR7\n");
	emit_to_string("LSFT 3, NR7 NR7\n");
	emit_to_string("LSFT 61, ");
	emit_to_string(reg_name);
	emit_to_string(" NR8\n");
	emit_to_string("LRSFT 61, NR8 NR8\n");
	emit_to_string("LSFT 3, NR8 NR8\n");
	emit_to_string("JZ NR8 ");
	emit_to_string(lab_aligned);
	emit_to_string("\n");
	emit_to_string("LOAD NR7 NR9\n");
	emit_to_string("SADD 8, NR7 NR7\n");
	emit_to_string("LOAD NR7 NRA\n");
	emit_to_string("LRSFT NR8, NR9 NR9\n");
	emit_to_string("SSUB MR, MR MR\n");
	emit_to_string("SADD 64, MR MR\n");
	emit_to_string("SSUB MR, NR8 MR\n");
	emit_to_string("LSFT MR, NRA NRA\n");
	emit_to_string("NANDT NR9, NR9 BPR\n");
	emit_to_string("NANDT NRA, NRA NRA\n");
	emit_to_string("NANDT BPR, NRA NR9\n");
	emit_to_string("COPY NR9 ");
	emit_to_string(reg_name);
	emit_to_string("\n");
	emit_to_string("JMP ");
	emit_to_string(lab_done);
	emit_to_string("\n");
	emit_to_string(lab_aligned);
	emit_to_string(":\n");
	emit_to_string("LOAD NR7 ");
	emit_to_string(reg_name);
	emit_to_string("\n");
	emit_to_string(lab_done);
	emit_to_string(":\n");

	if(size < 8)
	{
		temp = int2str(64 - size * 8, 10, FALSE);
		if(is_signed)
		{
			emit_to_string("LSFT ");
			emit_to_string(temp);
			emit_to_string(", ");
			emit_to_string(reg_name);
			emit_to_string(" MR\n");
			emit_to_string("LRSFT ");
			emit_to_string(temp);
			emit_to_string(", MR ");
			emit_to_string(reg_name);
			emit_to_string("\n");
			emit_to_string("LRSFT 63, MR MR\n");
			emit_to_string("LSFT ");
			emit_to_string(int2str(size * 8, 10, FALSE));
			emit_to_string(", MR MR\n");
			emit_to_string("SSUB ");
			emit_to_string(reg_name);
			emit_to_string(", MR ");
			emit_to_string(reg_name);
			emit_to_string("\n");
		}
		else
		{
			emit_to_string("LSFT ");
			emit_to_string(temp);
			emit_to_string(", ");
			emit_to_string(reg_name);
			emit_to_string(" ");
			emit_to_string(reg_name);
			emit_to_string("\n");
			emit_to_string("LRSFT ");
			emit_to_string(temp);
			emit_to_string(", ");
			emit_to_string(reg_name);
			emit_to_string(" ");
			emit_to_string(reg_name);
			emit_to_string("\n");
		}
	}
	return wind_copy_emit_string();
}

char* wind_store_value_string(unsigned size)
{
	unsigned k;
	char* lab_aligned;
	char* lab_done;

	if(size == 8)
	{
		lab_aligned = wind_label("_WIND_STA");
		lab_done = wind_label("_WIND_STD");
		reset_emit_string();
		emit_to_string("LRSFT 3, NR2 NR7\n");
		emit_to_string("LSFT 3, NR7 NR7\n");
		emit_to_string("LSFT 61, NR2 NR8\n");
		emit_to_string("LRSFT 61, NR8 NR8\n");
		emit_to_string("LSFT 3, NR8 NR8\n");
		emit_to_string("JZ NR8 ");
		emit_to_string(lab_aligned);
		emit_to_string("\n");
		emit_to_string("LOAD NR7 NR9\n");
		emit_to_string("SADD 8, NR7 NR7\n");
		emit_to_string("LOAD NR7 NRA\n");
		emit_to_string("SSUB MR, MR MR\n");
		emit_to_string("SADD 1, MR MR\n");
		emit_to_string("LSFT NR8, MR MR\n");
		emit_to_string("SSUB MR, 1 MR\n");
		emit_to_string("NANDT NR9, MR BPR\n");
		emit_to_string("NANDT BPR, BPR BPR\n");
		emit_to_string("LSFT NR8, NR1 NR7\n");
		emit_to_string("NANDT BPR, BPR NR9\n");
		emit_to_string("NANDT NR7, NR7 NR7\n");
		emit_to_string("NANDT NR9, NR7 BPR\n");
		emit_to_string("NANDT MR, MR NR7\n");
		emit_to_string("NANDT NRA, NR7 NR9\n");
		emit_to_string("NANDT NR9, NR9 NR9\n");
		emit_to_string("SSUB MR, MR MR\n");
		emit_to_string("SADD 64, MR MR\n");
		emit_to_string("SSUB MR, NR8 MR\n");
		emit_to_string("LRSFT MR, NR1 NR7\n");
		emit_to_string("NANDT NR9, NR9 MR\n");
		emit_to_string("NANDT NR7, NR7 NR7\n");
		emit_to_string("NANDT MR, NR7 NR9\n");
		emit_to_string("LRSFT 3, NR2 NR7\n");
		emit_to_string("LSFT 3, NR7 NR7\n");
		emit_to_string("STR BPR NR7\n");
		emit_to_string("SADD 8, NR7 NR7\n");
		emit_to_string("STR NR9 NR7\n");
		emit_to_string("JMP ");
		emit_to_string(lab_done);
		emit_to_string("\n");
		emit_to_string(lab_aligned);
		emit_to_string(":\n");
		emit_to_string("STR NR1 NR2\n");
		emit_to_string(lab_done);
		emit_to_string(":\n");
		return wind_copy_emit_string();
	}

	reset_emit_string();
	k = 0;
	while(k < size)
	{
		if(k == 0)
		{
			emit_to_string("COPY NR2 BPR\n");
		}
		else
		{
			emit_to_string("SADD ");
			emit_to_string(int2str(k, 10, FALSE));
			emit_to_string(", NR2 BPR\n");
		}
		emit_to_string("LRSFT 3, BPR NR7\n");
		emit_to_string("LSFT 3, NR7 NR7\n");
		emit_to_string("LSFT 61, BPR NR8\n");
		emit_to_string("LRSFT 61, NR8 NR8\n");
		emit_to_string("LSFT 3, NR8 NR8\n");
		emit_to_string("LOAD NR7 NR9\n");
		emit_to_string("SSUB MR, MR MR\n");
		emit_to_string("SADD 255, MR MR\n");
		emit_to_string("LSFT NR8, MR MR\n");
		emit_to_string("NANDT MR, MR BPR\n");
		emit_to_string("NANDT NR9, BPR NRA\n");
		emit_to_string("NANDT NRA, NRA NRA\n");
		if(k == 0)
		{
			emit_to_string("COPY NR1 NR9\n");
		}
		else
		{
			emit_to_string("LRSFT ");
			emit_to_string(int2str(k * 8, 10, FALSE));
			emit_to_string(", NR1 NR9\n");
		}
		emit_to_string("LSFT 56, NR9 NR9\n");
		emit_to_string("LRSFT 56, NR9 NR9\n");
		emit_to_string("LSFT NR8, NR9 NR9\n");
		emit_to_string("NANDT NRA, NRA MR\n");
		emit_to_string("NANDT NR9, NR9 NR9\n");
		emit_to_string("NANDT MR, NR9 NRA\n");
		emit_to_string("STR NRA NR7\n");
		k = k + 1;
	}
	return wind_copy_emit_string();
}
void emit_unconditional_jump(char* prefix, char* name, char* note)
{
	emit_out("JMP ");
	emit_out(prefix);
	emit_out(name);

	if(note == NULL)
	{
		emit_out("\n");
	}
	else
	{
		emit_out(" "); emit_out("// ");
		emit_out(note);
		emit_out("\n");
	}
}

void emit_jump_if_zero(int reg, char* prefix, char* name, char* note)
{
	char* reg_name = register_from_string(reg);

	emit_out("JZ ");
	emit_out(reg_name);
	emit_out(" ");
	emit_out(prefix);
	emit_out(name);

	if(note == NULL)
	{
		emit_out("\n");
	}
	else
	{
		emit_out(" "); emit_out("// ");
		emit_out(note);
		emit_out("\n");
	}
}

void emit_jump_if_not_zero(int reg, char* prefix, char* name, char* note)
{
	char* reg_name = register_from_string(reg);

	emit_out("JNZ ");
	emit_out(reg_name);
	emit_out(" ");
	emit_out(prefix);
	emit_out(name);

	if(note == NULL)
	{
		emit_out("\n");
	}
	else
	{
		emit_out(" "); emit_out("// ");
		emit_out(note);
		emit_out("\n");
	}
}

void emit_jump_if_equal(int reg1, int reg2, char* prefix, char* name, char* note)
{
	char* reg1_name = register_from_string(reg1);
	char* reg2_name = register_from_string(reg2);

	emit_out("SSUB ");
	emit_out(reg1_name);
	emit_out(", ");
	emit_out(reg2_name);
	emit_out(" NR7\n");
	emit_out("JZ NR7 ");
	emit_out(prefix);
	emit_out(name);

	if(note == NULL)
	{
		emit_out("\n");
	}
	else
	{
		emit_out(" "); emit_out("// ");
		emit_out(note);
		emit_out("\n");
	}
}

void emit_load_named_immediate(int reg, char* prefix, char* name, char* note)
{
	char* reg_name = register_from_string(reg);
	emit_out("ADDR ");
	emit_out(prefix);
	emit_out(name);
	emit_out(" ");
	emit_out(reg_name);


	if(note == NULL)
	{
		emit_out("\n");
	}
	else
	{
		emit_out(" "); emit_out("// ");
		emit_out(note);
		emit_out("\n");
	}
}

void write_load_immediate(int reg, int value, char* note)
{
	char* reg_name = register_from_string(reg);
	char* value_string = int2str(value, 10, TRUE);
	if(value == 0)
	{
		emit_to_string("SSUB ");
		emit_to_string(reg_name);
		emit_to_string(", ");
		emit_to_string(reg_name);
		emit_to_string(" ");
		emit_to_string(reg_name);
	}
	else if(value > 0)
	{
		emit_to_string("SSUB ");
		emit_to_string(reg_name);
		emit_to_string(", ");
		emit_to_string(reg_name);
		emit_to_string(" ");
		emit_to_string(reg_name);
		emit_to_string("\n");
		emit_to_string("SADD ");
		emit_to_string(value_string);
		emit_to_string(", ");
		emit_to_string(reg_name);
		emit_to_string(" ");
		emit_to_string(reg_name);
	}
	else
	{
		emit_to_string("SSUB ");
		emit_to_string(reg_name);
		emit_to_string(", ");
		emit_to_string(reg_name);
		emit_to_string(" ");
		emit_to_string(reg_name);
		emit_to_string("\n");
		emit_to_string("SSUB ");
		emit_to_string(reg_name);
		emit_to_string(", ");
		emit_to_string(wind_magnitude(value));
		emit_to_string(" ");
		emit_to_string(reg_name);
	}

	if(note == NULL)
	{
		emit_to_string("\n");
	}
	else
	{
		emit_to_string(" "); emit_to_string("// ");
		emit_to_string(note);
		emit_to_string("\n");
	}
}

void emit_load_immediate(int reg, int value, char* note)
{
	reset_emit_string();
	write_load_immediate(reg, value, note);
	emit_formatted();
}

/* Adds destination and source and places result in destination */
void write_add(int destination_reg, int source_reg, char* note)
{
	char* destination_name = register_from_string(destination_reg);
	char* source_name = register_from_string(source_reg);

	emit_to_string("SADD ");
	emit_to_string(destination_name);
	emit_to_string(", ");
	emit_to_string(source_name);
	emit_to_string(" ");
	emit_to_string(destination_name);

	if(note == NULL)
	{
		emit_to_string("\n");
	}
	else
	{
		emit_to_string(" "); emit_to_string("// ");
		emit_to_string(note);
		emit_to_string("\n");
	}
}

void emit_add(int destination_reg, int source_reg, char* note)
{
	reset_emit_string();
	write_add(destination_reg, source_reg, note);
	emit_formatted();
}

void write_add_immediate(int reg, int value, char* note)
{
	char* reg_name = register_from_string(reg);
	if(value == 0)
	{
		emit_to_string("SADD 0, ");
		emit_to_string(reg_name);
		emit_to_string(" ");
		emit_to_string(reg_name);
	}
	else if(value > 0)
	{
		emit_to_string("SADD ");
		emit_to_string(int2str(value, 10, FALSE));
		emit_to_string(", ");
		emit_to_string(reg_name);
		emit_to_string(" ");
		emit_to_string(reg_name);
	}
	else
	{
		emit_to_string("SSUB ");
		emit_to_string(reg_name);
		emit_to_string(", ");
		emit_to_string(wind_magnitude(value));
		emit_to_string(" ");
		emit_to_string(reg_name);
	}
	if(note == NULL) emit_to_string("\n");
	else
	{
		emit_to_string(" "); emit_to_string("// ");
		emit_to_string(note);
		emit_to_string("\n");
	}
}

void emit_add_immediate(int reg, int value, char* note)
{
	reset_emit_string();
	write_add_immediate(reg, value, note);
	emit_formatted();
}

/* Subtracts destination and source and places result in destination */
void write_sub(int destination_reg, int source_reg, char* note)
{
	char* destination_name = register_from_string(destination_reg);
	char* source_name = register_from_string(source_reg);

	emit_to_string("SSUB ");
	emit_to_string(destination_name);
	emit_to_string(", ");
	emit_to_string(source_name);
	emit_to_string(" ");
	emit_to_string(destination_name);

	if(note == NULL)
	{
		emit_to_string("\n");
	}
	else
	{
		emit_to_string(" "); emit_to_string("// ");
		emit_to_string(note);
		emit_to_string("\n");
	}
}

void emit_sub(int destination_reg, int source_reg, char* note)
{
	reset_emit_string();
	write_sub(destination_reg, source_reg, note);
	emit_formatted();
}

void write_sub_immediate(int reg, int value, char* note)
{
	char* reg_name = register_from_string(reg);
	if(value == 0)
	{
		emit_to_string("SSUB ");
		emit_to_string(reg_name);
		emit_to_string(", 0 ");
		emit_to_string(reg_name);
	}
	else if(value > 0)
	{
		emit_to_string("SSUB ");
		emit_to_string(reg_name);
		emit_to_string(", ");
		emit_to_string(int2str(value, 10, FALSE));
		emit_to_string(" ");
		emit_to_string(reg_name);
	}
	else
	{
		emit_to_string("SADD ");
		emit_to_string(wind_magnitude(value));
		emit_to_string(", ");
		emit_to_string(reg_name);
		emit_to_string(" ");
		emit_to_string(reg_name);
	}
	if(note == NULL) emit_to_string("\n");
	else
	{
		emit_to_string(" "); emit_to_string("// ");
		emit_to_string(note);
		emit_to_string("\n");
	}
}

void emit_sub_immediate(int reg, int value, char* note)
{
	reset_emit_string();
	write_sub_immediate(reg, value, note);
	emit_formatted();
}

void write_rsub(int destination_reg, int source_reg, char* note)
{
	char* destination_name = register_from_string(destination_reg);
	char* source_name = register_from_string(source_reg);

	emit_to_string("SSUB ");
	emit_to_string(source_name);
	emit_to_string(", ");
	emit_to_string(destination_name);
	emit_to_string(" ");
	emit_to_string(destination_name);

	if(note == NULL)
	{
		emit_to_string("\n");
	}
	else
	{
		emit_to_string(" "); emit_to_string("// ");
		emit_to_string(note);
		emit_to_string("\n");
	}
}

void emit_rsub(int destination_reg, int source_reg, char* note)
{
	reset_emit_string();
	write_rsub(destination_reg, source_reg, note);
	emit_formatted();
}

void emit_mul_into_register_zero(int reg, char* note)
{
	char* reg_name = register_from_string(reg);

	char* lab_loop = wind_label("_WIND_MUL_L");
	char* lab_skip = wind_label("_WIND_MUL_S");
	char* lab_done = wind_label("_WIND_MUL_D");
	emit_out("COPY ");
	emit_out(reg_name);
	emit_out(" NR8\n");
	emit_out("COPY NR1 NR7\n");
	emit_out("SSUB NR9, NR9 NR9\n");
	emit_out(lab_loop);
	emit_out(":\n");
	emit_out("JZ NR8 ");
	emit_out(lab_done);
	emit_out("\n");
	emit_out("LSFT 63, NR8 MR\n");
	emit_out("LRSFT 63, MR MR\n");
	emit_out("JZ MR ");
	emit_out(lab_skip);
	emit_out("\n");
	emit_out("SADD NR7, NR9 NR9\n");
	emit_out(lab_skip);
	emit_out(":\n");
	emit_out("LSFT 1, NR7 NR7\n");
	emit_out("LRSFT 1, NR8 NR8\n");
	emit_out("JMP ");
	emit_out(lab_loop);
	emit_out("\n");
	emit_out(lab_done);
	emit_out(":\n");
	emit_out("COPY NR9 NR1");

	if(note == NULL)
	{
		emit_out("\n");
	}
	else
	{
		emit_out(" "); emit_out("// ");
		emit_out(note);
		emit_out("\n");
	}
}

void emit_mul_register_zero_with_immediate(int value, char* note)
{
	if(value == 0)
	{
		emit_load_immediate(REGISTER_ZERO, 0, note);
		return;
	}
	if(value > 0)
	{
		int v = value;
		int shift = 0;
		while((v & 1) == 0)
		{
			v = v >> 1;
			shift = shift + 1;
		}
		if(v == 1)
		{
			if(shift > 0)
			{
				reset_emit_string();
				emit_to_string("LSFT ");
				emit_to_string(int2str(shift, 10, FALSE));
				emit_to_string(", ");
				emit_to_string(register_from_string(REGISTER_ZERO));
				emit_to_string(" ");
				emit_to_string(register_from_string(REGISTER_ZERO));
				if(note == NULL) emit_to_string("\n");
				else
				{
					emit_to_string(" "); emit_to_string("// ");
					emit_to_string(note);
					emit_to_string("\n");
				}
				emit_formatted();
			}
			return;
		}
	}
	emit_load_immediate(REGISTER_EMIT_TEMP, value, note);
	emit_mul_into_register_zero(REGISTER_EMIT_TEMP, note);
}

void write_move(int destination_reg, int source_reg, char* note)
{
	char* destination_name = register_from_string(destination_reg);
	char* source_name = register_from_string(source_reg);

	emit_to_string("COPY ");
	emit_to_string(source_name);
	emit_to_string(" ");
	emit_to_string(destination_name);

	if(note == NULL)
	{
		emit_to_string("\n");
	}
	else
	{
		emit_to_string(" "); emit_to_string("// ");
		emit_to_string(note);
		emit_to_string("\n");
	}
}

void emit_move(int destination_reg, int source_reg, char* note)
{
	reset_emit_string();
	write_move(destination_reg, source_reg, note);
	emit_formatted();
}

void emit_load_relative_to_register(int destination, int offset_register, int value, char* note)
{
	char* destination_name = register_from_string(destination);
	char* offset_name = register_from_string(offset_register);

	if(0 == value)
	{
		emit_out("COPY ");
		emit_out(offset_name);
		emit_out(" ");
		emit_out(destination_name);
	}
	else if(value > 0)
	{
		emit_out("SADD ");
		emit_out(int2str(value, 10, FALSE));
		emit_out(", ");
		emit_out(offset_name);
		emit_out(" ");
		emit_out(destination_name);
	}
	else
	{
		emit_out("SSUB ");
		emit_out(offset_name);
		emit_out(", ");
		emit_out(wind_magnitude(value));
		emit_out(" ");
		emit_out(destination_name);
	}


	if(note == NULL)
	{
		emit_out("\n");
	}
	else
	{
		emit_out(" "); emit_out("// ");
		emit_out(note);
		emit_out("\n");
	}
}

void emit_dereference(int reg, char* note)
{
	emit_out(wind_load_value_string(reg, 8, FALSE));

	if(note == NULL)
	{
		emit_out("\n");
	}
	else
	{
		emit_out(" "); emit_out("// ");
		emit_out(note);
		emit_out("\n");
	}
}

void emit_push(int reg, char* note)
{
	char* reg_name = register_from_string(reg);
	emit_out("SSUB TPR, 8 TPR\n");
	emit_out("STR ");
	emit_out(reg_name);
	emit_out(" TPR");

	if(note == NULL)
	{
		emit_out("\n");
	}
	else
	{
		emit_out(" "); emit_out("// ");
		emit_out(note);
		emit_out("\n");
	}
}

void emit_pop(int reg, char* note)
{
	char* reg_name = register_from_string(reg);
	emit_out("LOAD TPR ");
	emit_out(reg_name);
	emit_out("\n");
	emit_out("SADD 8, TPR TPR");

	if(note == NULL)
	{
		emit_out("\n");
	}
	else
	{
		emit_out(" "); emit_out("// ");
		emit_out(note);
		emit_out("\n");
	}
}

void emit_return()
{
	emit_out(return_instruction);
}

void wind_emit_divide(int want_remainder, int is_signed)
{
	char* lab_abs_l;
	char* lab_abs_r;
	char* lab_loop;
	char* lab_skip;
	char* lab_positive;

	reset_emit_string();
	if(!is_signed)
	{
		lab_loop = wind_label("_WIND_UDIV_L");
		lab_skip = wind_label("_WIND_UDIV_S");
		emit_to_string("COPY NR2 NR7\n");
		emit_to_string("COPY NR1 NR8\n");
		emit_to_string("SSUB NR9, NR9 NR9\n");
		emit_to_string("SSUB MR, MR MR\n");
		emit_to_string("SADD 64, MR MR\n");
		emit_to_string(lab_loop);
		emit_to_string(":\n");
		emit_to_string("LRSFT 63, NR7 NRA\n");
		emit_to_string("LSFT 1, NR9 NR9\n");
		emit_to_string("SADD NR9, NRA NR9\n");
		emit_to_string("LSFT 1, NR7 NR7\n");
		emit_to_string("LGR NR8, NR9 NRA\n");
		emit_to_string("JNZ NRA ");
		emit_to_string(lab_skip);
		emit_to_string("\n");
		emit_to_string("SSUB NR9, NR8 NR9\n");
		emit_to_string("SADD 1, NR7 NR7\n");
		emit_to_string(lab_skip);
		emit_to_string(":\n");
		emit_to_string("SSUB MR, 1 MR\n");
		emit_to_string("JNZ MR ");
		emit_to_string(lab_loop);
		emit_to_string("\n");
		if(want_remainder) emit_to_string("COPY NR9 NR1\n");
		else emit_to_string("COPY NR7 NR1\n");
		emit_formatted();
		return;
	}

	lab_abs_l = wind_label("_WIND_SDIV_AL");
	lab_abs_r = wind_label("_WIND_SDIV_AR");
	lab_loop = wind_label("_WIND_SDIV_L");
	lab_skip = wind_label("_WIND_SDIV_S");
	lab_positive = wind_label("_WIND_SDIV_P");

	emit_to_string("COPY NR2 NR7\n");
	emit_to_string("COPY NR1 NR8\n");
	emit_to_string("LRSFT 63, NR2 NRA\n");
	emit_to_string("JZ NRA ");
	emit_to_string(lab_abs_l);
	emit_to_string("\n");
	emit_to_string("SSUB MR, MR MR\n");
	emit_to_string("SSUB MR, NR7 NR7\n");
	emit_to_string(lab_abs_l);
	emit_to_string(":\n");
	emit_to_string("LRSFT 63, NR1 BPR\n");
	emit_to_string("JZ BPR ");
	emit_to_string(lab_abs_r);
	emit_to_string("\n");
	emit_to_string("SSUB MR, MR MR\n");
	emit_to_string("SSUB MR, NR8 NR8\n");
	emit_to_string(lab_abs_r);
	emit_to_string(":\n");
	emit_to_string("SSUB NR9, NR9 NR9\n");
	emit_to_string("SSUB MR, MR MR\n");
	emit_to_string("SADD 64, MR MR\n");
	emit_to_string(lab_loop);
	emit_to_string(":\n");
	emit_to_string("LRSFT 63, NR7 NRA\n");
	emit_to_string("LSFT 1, NR9 NR9\n");
	emit_to_string("SADD NR9, NRA NR9\n");
	emit_to_string("LSFT 1, NR7 NR7\n");
	emit_to_string("LGR NR8, NR9 NRA\n");
	emit_to_string("JNZ NRA ");
	emit_to_string(lab_skip);
	emit_to_string("\n");
	emit_to_string("SSUB NR9, NR8 NR9\n");
	emit_to_string("SADD 1, NR7 NR7\n");
	emit_to_string(lab_skip);
	emit_to_string(":\n");
	emit_to_string("SSUB MR, 1 MR\n");
	emit_to_string("JNZ MR ");
	emit_to_string(lab_loop);
	emit_to_string("\n");
	if(want_remainder)
	{
		emit_to_string("LRSFT 63, NR2 NRA\n");
		emit_to_string("JZ NRA ");
		emit_to_string(lab_positive);
		emit_to_string("\n");
		emit_to_string("SSUB MR, MR MR\n");
		emit_to_string("SSUB MR, NR9 NR9\n");
		emit_to_string(lab_positive);
		emit_to_string(":\n");
		emit_to_string("COPY NR9 NR1\n");
	}
	else
	{
		emit_to_string("LRSFT 63, NR2 NRA\n");
		emit_to_string("LRSFT 63, NR1 BPR\n");
		emit_to_string("SSUB NRA, BPR MR\n");
		emit_to_string("JZ MR ");
		emit_to_string(lab_positive);
		emit_to_string("\n");
		emit_to_string("SSUB MR, MR MR\n");
		emit_to_string("SSUB MR, NR7 NR7\n");
		emit_to_string(lab_positive);
		emit_to_string(":\n");
		emit_to_string("COPY NR7 NR1\n");
	}
	emit_formatted();
}

void wind_emit_compare(int op, int is_signed)
{
	char* lab;

	reset_emit_string();

	if(op == WOP_EQ || op == WOP_NE)
	{
		lab = wind_label("_WIND_CMP_E");
		emit_to_string("SSUB NR2, NR1 NR7\n");
		emit_to_string("SSUB NR1, NR1 NR1\n");
		if(op == WOP_EQ) emit_to_string("JNZ NR7 ");
		else emit_to_string("JZ NR7 ");
		emit_to_string(lab);
		emit_to_string("\n");
		emit_to_string("SADD 1, NR1 NR1\n");
		emit_to_string(lab);
		emit_to_string(":\n");
		emit_formatted();
		return;
	}

	if(is_signed)
	{
		emit_to_string("SSUB NR9, NR9 NR9\n");
		emit_to_string("SADD 1, NR9 NR9\n");
		emit_to_string("LSFT 63, NR9 NR9\n");
		emit_to_string("NANDT NR2, NR9 NRA\n");
		emit_to_string("NANDT NR2, NRA MR\n");
		emit_to_string("NANDT NR9, NRA BPR\n");
		emit_to_string("NANDT MR, BPR NR7\n");
		emit_to_string("NANDT NR1, NR9 NRA\n");
		emit_to_string("NANDT NR1, NRA MR\n");
		emit_to_string("NANDT NR9, NRA BPR\n");
		emit_to_string("NANDT MR, BPR NR8\n");
	}
	else
	{
		emit_to_string("COPY NR2 NR7\n");
		emit_to_string("COPY NR1 NR8\n");
	}

	if(op == WOP_LT)
	{
		emit_to_string("LGR NR8, NR7 NR1\n");
	}
	else if(op == WOP_GT)
	{
		emit_to_string("LGR NR7, NR8 NR1\n");
	}
	else if(op == WOP_LE)
	{
		emit_to_string("LGR NR7, NR8 NR1\n");
		emit_to_string("SSUB NR7, NR7 NR7\n");
		emit_to_string("SADD 1, NR7 NR7\n");
		emit_to_string("SSUB NR7, NR1 NR1\n");
	}
	else
	{
		emit_to_string("LGR NR8, NR7 NR1\n");
		emit_to_string("SSUB NR7, NR7 NR7\n");
		emit_to_string("SADD 1, NR7 NR7\n");
		emit_to_string("SSUB NR7, NR1 NR1\n");
	}
	emit_formatted();
}

void wind_emit_binary_op(int op, int is_signed)
{
	if(op == WOP_MUL)
	{
		emit_mul_into_register_zero(REGISTER_ONE, NULL);
		return;
	}
	if(op == WOP_DIV)
	{
		wind_emit_divide(FALSE, is_signed);
		return;
	}
	if(op == WOP_MOD)
	{
		wind_emit_divide(TRUE, is_signed);
		return;
	}
	if(op == WOP_SHL)
	{
		emit_out("LSFT NR1, NR2 NR1\n");
		return;
	}
	if(op == WOP_SHR)
	{
		if(!is_signed)
		{
			emit_out("LRSFT NR1, NR2 NR1\n");
			return;
		}
		reset_emit_string();
		emit_to_string("LRSFT 63, NR2 NR7\n");
		emit_to_string("SSUB NR8, NR8 NR8\n");
		emit_to_string("SSUB NR8, NR7 NR7\n");
		emit_to_string("SSUB NR8, NR8 NR8\n");
		emit_to_string("SADD 64, NR8 NR8\n");
		emit_to_string("SSUB NR8, NR1 NR8\n");
		emit_to_string("LSFT NR8, NR7 NR7\n");
		emit_to_string("LRSFT NR1, NR2 NR1\n");
		emit_to_string("NANDT NR1, NR1 NR8\n");
		emit_to_string("NANDT NR7, NR7 NR9\n");
		emit_to_string("NANDT NR8, NR9 NR1\n");
		emit_formatted();
		return;
	}
	if(op == WOP_AND)
	{
		emit_out("NANDT NR1, NR2 NR7\n");
		emit_out("NANDT NR7, NR7 NR1\n");
		return;
	}
	if(op == WOP_OR)
	{
		emit_out("NANDT NR1, NR1 NR7\n");
		emit_out("NANDT NR2, NR2 NR8\n");
		emit_out("NANDT NR7, NR8 NR1\n");
		return;
	}
	if(op == WOP_XOR)
	{
		emit_out("NANDT NR1, NR2 NR7\n");
		emit_out("NANDT NR1, NR7 NR8\n");
		emit_out("NANDT NR2, NR7 NR7\n");
		emit_out("NANDT NR8, NR7 NR1\n");
		return;
	}

	wind_emit_compare(op, is_signed);
}
