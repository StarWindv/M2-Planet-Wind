/* RISC-Wind wdos stat definitions for M2libc. */

#define S_IRWXU 00700
#define S_IXUSR 00100
#define S_IWUSR 00200
#define S_IRUSR 00400

struct stat
{
	int st_mode;
	int st_size;
};

int chmod(char* pathname, int mode)
{
	(void)pathname;
	(void)mode;
	return -1;
}

int fchmod(int a, int b)
{
	(void)a;
	(void)b;
	return -1;
}

int mkdir(char const* a, int b)
{
	(void)a;
	(void)b;
	return -1;
}

int mknod(char const* a, int b, long c)
{
	(void)a;
	(void)b;
	(void)c;
	return -1;
}

int umask(int m)
{
	(void)m;
	return 0;
}
