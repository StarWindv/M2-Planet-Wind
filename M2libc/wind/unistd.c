/* RISC-Wind wdos platform layer for M2libc.
 *
 * Syscall ABI: long wdos_syscall(number, arg0, arg1, arg2, arg3, arg4).
 * Implemented in wind/libc-core.asm as FUNCTION_wdos_syscall.
 */

long wdos_syscall(long number, long a0, long a1, long a2, long a3, long a4);

#define WDOS_SYS_EXIT 0
#define WDOS_SYS_OPEN 1
#define WDOS_SYS_READ 2
#define WDOS_SYS_WRITE 3
#define WDOS_SYS_CLOSE 4
#define WDOS_SYS_LSEEK 5
#define WDOS_SYS_BRK 6
#define WDOS_SYS_UNLINK 7

#define WDOS_SEEK_SET 0
#define WDOS_SEEK_CUR 1
#define WDOS_SEEK_END 2

int read(int fd, char* buf, unsigned count)
{
	return (int)wdos_syscall(WDOS_SYS_READ, (long)fd, (long)buf, (long)count, 0, 0);
}

int write(int fd, char* buf, unsigned count)
{
	return (int)wdos_syscall(WDOS_SYS_WRITE, (long)fd, (long)buf, (long)count, 0, 0);
}

int close(int fd)
{
	return (int)wdos_syscall(WDOS_SYS_CLOSE, (long)fd, 0, 0, 0, 0);
}

int lseek(int fd, int offset, int whence)
{
	return (int)wdos_syscall(WDOS_SYS_LSEEK, (long)fd, (long)offset, (long)whence, 0, 0);
}

int unlink(char* filename)
{
	return (int)wdos_syscall(WDOS_SYS_UNLINK, (long)filename, 0, 0, 0, 0);
}

int brk(void* addr)
{
	return (int)wdos_syscall(WDOS_SYS_BRK, (long)addr, 0, 0, 0, 0);
}

void _exit(int value)
{
	wdos_syscall(WDOS_SYS_EXIT, (long)value, 0, 0, 0, 0);
	for(;;) { }
}

/* Stubs for interfaces that have no wdos equivalent yet. */
int access(char* pathname, int mode)
{
	(void)pathname;
	(void)mode;
	return -1;
}

int chdir(char* path)
{
	(void)path;
	return -1;
}

int fchdir(int fd)
{
	(void)fd;
	return -1;
}

int fork()
{
	return -1;
}

int waitpid(int pid, int* status_ptr, int options)
{
	(void)pid;
	(void)status_ptr;
	(void)options;
	return -1;
}

int execve(char* file_name, char** argv, char** envp)
{
	(void)file_name;
	(void)argv;
	(void)envp;
	return -1;
}

int symlink(char* path1, char* path2)
{
	(void)path1;
	(void)path2;
	return -1;
}

int _getcwd(char* buf, int size)
{
	(void)size;
	if(buf != 0) buf[0] = '/';
	return (int)buf;
}

char* getcwd(char* buf, unsigned size)
{
	(void)size;
	if(buf != 0) buf[0] = '/';
	return buf;
}

char* getwd(char* buf)
{
	(void)buf;
	return "/";
}

char* get_current_dir_name()
{
	return "/";
}

int uname(struct utsname* unameData)
{
	if(unameData == 0) return -1;
	unameData->sysname[0] = 'w';
	unameData->sysname[1] = 'd';
	unameData->sysname[2] = 'o';
	unameData->sysname[3] = 's';
	unameData->sysname[4] = 0;
	return 0;
}

int unshare(int flags)
{
	(void)flags;
	return -1;
}

int isatty(int fd)
{
	(void)fd;
	return 0;
}

int geteuid()
{
	return 0;
}

int getegid()
{
	return 0;
}

int chroot(char const* path)
{
	(void)path;
	return -1;
}

int mount(char const* source, char const* target, char const* filesystemtype, void* mountflags, void const* data)
{
	(void)source;
	(void)target;
	(void)filesystemtype;
	(void)mountflags;
	(void)data;
	return -1;
}
