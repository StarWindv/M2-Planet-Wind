/* RISC-Wind wdos fcntl definitions and _open wrapper for M2libc. */

#define O_RDONLY 0
#define O_WRONLY 1
#define O_RDWR 2
#define O_CREAT 00100
#define O_EXCL 00200
#define O_TRUNC 001000
#define O_APPEND 002000

#define STDIN_FILENO 0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2

long wdos_syscall(long number, long a0, long a1, long a2, long a3, long a4);

#define WDOS_SYS_OPEN 1

int _open(char* name, int flag, int mode)
{
	return (int)wdos_syscall(WDOS_SYS_OPEN, (long)name, (long)flag, (long)mode, 0, 0);
}
