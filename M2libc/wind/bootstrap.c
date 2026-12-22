/* RISC-Wind wdos startup for M2-Planet programs.
 *
 * The wdos kernel jumps to _start (libc-core.asm) with NR1=argc and
 * NR2=argv. _start passes them to wind_start in the M2 calling convention.
 * Program I/O goes through wdos syscalls provided by wind/unistd.c.
 */

int main(int argc, char** argv);
void __init_io(void);
void __kill_io(void);
void __init_malloc(void);
void exit(int value);
void _exit(int value);

int wind_start(int argc, char** argv)
{
	int ret;
	__init_malloc();
	__init_io();
	ret = main(argc, argv);
	__kill_io();
	exit(ret);
	return ret;
}

void exit(int value)
{
	_exit(value);
	for(;;) { }
}
