/* Wind mini-libc: storage driver + syscall surface for M2-Planet programs.
 *
 * The driver is linked into every program (Supervisor mode). It provides
 * read/write/open/close/brk/exit on top of a flat file table stored in SSD
 * logical blocks right after the program image.
 *
 * Superblock (one 4096-byte block, all fields 64-bit little-endian):
 *   0x000  magic "WINDFS01"
 *   0x008  version = 1
 *   0x010  block_size = 4096
 *   0x018  argc
 *   0x020  argv string area byte offset (0x800)
 *   0x028  file_count
 *   0x030  next_free_block
 *   0x040  directory entries, 64 bytes each:
 *            [0..39]  file name, NUL padded
 *            [40]     start_block
 *            [48]     size in bytes
 *            [56]     used (0/1)
 *   0x800  argv strings (NUL separated)
 *
 * The superblock block address is computed from the program's RWINDIMG
 * segment table (ceil(max(file_offset + length) / 4096)).
 */

typedef int FILE;
typedef unsigned long size_t;

int main(int argc, char** argv);
void wind_halt(void);
int wind_disk_read(unsigned long block, char* buffer);
int wind_disk_write(unsigned long block, char* buffer);

unsigned read(FILE* f, char* buffer, unsigned count);
unsigned write(FILE* f, char* buffer, unsigned count);
FILE* open(char* name, int flag, int mode);
int close(FILE* f);
int brk(void* addr);
void exit(int value);

char* wind_align8(char* p);
void wind_term_putc(int c);
void wind_fatal(char* msg);
unsigned long* wind_entry_ptr(int entry);
int wind_find_entry(char* name);
int wind_find_free_entry(void);
void wind_fs_init(void);
void wind_fs_flush(void);
int wind_start(void);

#define WIND_FS_BLOCK_SIZE 4096
#define WIND_FS_BLOCK_MASK 4095
#define WIND_FS_DIR_START_WORD 8
#define WIND_FS_DIR_ENTRY_WORDS 8
#define WIND_FS_DIR_MAX 31
#define WIND_FS_ARGV_OFFSET 0x800
#define WIND_HEAP_START 0x04000000
#define WIND_HEAP_LIMIT 0x0E000000

int wind_argc;
char* wind_argv[64];
char wind_sb_raw[4120];
char wind_io_raw[4120];
char* wind_sb;
char* wind_io;
unsigned long wind_sb_block;
unsigned long wind_next_free;
int wind_fd_used[32];
int wind_fd_entry[32];
unsigned long wind_fd_pos[32];
unsigned long wind_heap_cur;

char* wind_align8(char* p)
{
	unsigned long v = p;
	v = (v + 7) / 8 * 8;
	return (char*)v;
}

void wind_term_putc(int c)
{
	unsigned long* tx = (unsigned long*)0x10000000;
	tx[0] = (unsigned long)(c & 255);
}

void wind_fatal(char* msg)
{
	int i = 0;
	while(msg[i] != 0)
	{
		wind_term_putc(msg[i]);
		i = i + 1;
	}
	wind_halt();
}

unsigned long* wind_entry_ptr(int entry)
{
	unsigned long* sb = (unsigned long*)wind_sb;
	return sb + WIND_FS_DIR_START_WORD + entry * WIND_FS_DIR_ENTRY_WORDS;
}

int wind_find_entry(char* name)
{
	int i;
	int j;
	int diff;
	char* en;
	unsigned long* e;
	for(i = 0; i < WIND_FS_DIR_MAX; i = i + 1)
	{
		e = wind_entry_ptr(i);
		if(e[7] == 0) continue;
		en = (char*)e;
		j = 0;
		diff = 0;
		while(1)
		{
			if(en[j] != name[j])
			{
				diff = 1;
				break;
			}
			if(en[j] == 0) break;
			j = j + 1;
		}
		if(diff == 0) return i;
	}
	return -1;
}

int wind_find_free_entry(void)
{
	int i;
	unsigned long* e;
	for(i = 0; i < WIND_FS_DIR_MAX; i = i + 1)
	{
		e = wind_entry_ptr(i);
		if(e[7] == 0) return i;
	}
	return -1;
}

void wind_fs_flush(void)
{
	unsigned long* sb = (unsigned long*)wind_sb;
	sb[6] = wind_next_free;
	wind_disk_write(wind_sb_block, wind_sb);
}

void wind_fs_init(void)
{
	unsigned long* hdr;
	unsigned long* sb;
	unsigned long w;
	unsigned long segcount;
	unsigned long i;
	unsigned long max_end;
	unsigned long end;
	unsigned long len;
	unsigned long off;
	unsigned long flags;
	unsigned long argv_off;
	char* magic;
	char* p;
	int argc;
	int k;
	int ok;

	wind_sb = wind_align8(wind_sb_raw);
	wind_io = wind_align8(wind_io_raw);
	wind_heap_cur = WIND_HEAP_START;

	if(wind_disk_read(0, wind_io) != 1)
	{
		wind_fatal("disk read failed\n");
	}
	hdr = (unsigned long*)wind_io;
	w = hdr[1];
	segcount = w >> 32;
	max_end = 32 + segcount * 32;
	for(i = 0; i < segcount; i = i + 1)
	{
		off = hdr[4 + i * 4 + 2];
		len = hdr[4 + i * 4 + 1];
		flags = hdr[4 + i * 4 + 3];
		if((flags & 16) != 0)
		{
			end = off + len;
			if(end > max_end) max_end = end;
		}
	}
	wind_sb_block = (max_end + WIND_FS_BLOCK_MASK) / WIND_FS_BLOCK_SIZE;
	if(wind_sb_block == 0) wind_sb_block = 1;
	if(wind_disk_read(wind_sb_block, wind_sb) != 1)
	{
		wind_fatal("superblock read failed\n");
	}

	sb = (unsigned long*)wind_sb;
	magic = "WINDFS01";
	ok = 1;
	for(i = 0; i < 8; i = i + 1)
	{
		if(wind_sb[i] != magic[i]) ok = 0;
	}
	if(ok == 0) wind_fatal("bad superblock\n");

	argc = sb[3];
	argv_off = sb[4];
	wind_next_free = sb[6];
	wind_argc = argc;
	p = wind_sb + argv_off;
	for(k = 0; k < argc; k = k + 1)
	{
		wind_argv[k] = p;
		while(p[0] != 0) p = p + 1;
		p = p + 1;
	}
	if(argc < 64) wind_argv[argc] = 0;
}

unsigned read(FILE* f, char* buffer, unsigned count)
{
	unsigned long fd;
	int slot;
	int entry;
	unsigned long pos;
	unsigned long size;
	unsigned long total;
	unsigned long block_off;
	unsigned long remain;
	unsigned long want;
	unsigned long chunk;
	unsigned long block;
	char* dst;
	unsigned long* e;
	unsigned long j;

	fd = f;
	if(fd == 0) return 0;
	if(fd < 3 || fd >= 35) return 0;
	slot = fd - 3;
	if(wind_fd_used[slot] == 0) return 0;
	entry = wind_fd_entry[slot];
	e = wind_entry_ptr(entry);
	pos = wind_fd_pos[slot];
	size = e[6];
	total = 0;
	while(total < count && pos < size)
	{
		block_off = pos & WIND_FS_BLOCK_MASK;
		remain = size - pos;
		want = count - total;
		if(remain < want) want = remain;
		chunk = WIND_FS_BLOCK_SIZE - block_off;
		if(want < chunk) chunk = want;
		block = e[5] + (pos >> 12);
		dst = buffer + total;
		if(block_off == 0 && chunk == WIND_FS_BLOCK_SIZE)
		{
			wind_disk_read(block, dst);
		}
		else
		{
			wind_disk_read(block, wind_io);
			j = 0;
			while(j < chunk)
			{
				dst[j] = wind_io[block_off + j];
				j = j + 1;
			}
		}
		total = total + chunk;
		pos = pos + chunk;
	}
	wind_fd_pos[slot] = pos;
	return total;
}

unsigned write(FILE* f, char* buffer, unsigned count)
{
	unsigned long fd;
	int slot;
	int entry;
	unsigned long pos;
	unsigned long old_size;
	unsigned long total;
	unsigned long block_off;
	unsigned long want;
	unsigned long chunk;
	unsigned long block;
	unsigned long needed;
	char* src;
	unsigned long* e;
	int i;
	unsigned long j;

	fd = f;
	if(fd == 1 || fd == 2)
	{
		i = 0;
		while(i < count)
		{
			wind_term_putc(buffer[i] & 255);
			i = i + 1;
		}
		return count;
	}
	if(fd < 3 || fd >= 35) return 0;
	slot = fd - 3;
	if(wind_fd_used[slot] == 0) return 0;
	entry = wind_fd_entry[slot];
	e = wind_entry_ptr(entry);
	pos = wind_fd_pos[slot];
	old_size = e[6];
	total = 0;
	while(total < count)
	{
		block_off = pos & WIND_FS_BLOCK_MASK;
		want = count - total;
		chunk = WIND_FS_BLOCK_SIZE - block_off;
		if(want < chunk) chunk = want;
		block = e[5] + (pos >> 12);
		src = buffer + total;
		if(block_off == 0 && chunk == WIND_FS_BLOCK_SIZE)
		{
			wind_disk_write(block, src);
		}
		else
		{
			wind_disk_read(block, wind_io);
			j = 0;
			while(j < chunk)
			{
				wind_io[block_off + j] = src[j];
				j = j + 1;
			}
			wind_disk_write(block, wind_io);
		}
		total = total + chunk;
		pos = pos + chunk;
		needed = e[5] + ((pos + WIND_FS_BLOCK_MASK) >> 12);
		if(needed > wind_next_free) wind_next_free = needed;
	}
	if(pos > old_size) e[6] = pos;
	wind_fd_pos[slot] = pos;
	return total;
}

FILE* open(char* name, int flag, int mode)
{
	int entry;
	int slot;
	int i;
	int n;
	unsigned long* e;
	unsigned long* sb;
	char* en;

	if(flag == 0)
	{
		entry = wind_find_entry(name);
		if(entry < 0) return (FILE*)0;
	}
	else
	{
		entry = wind_find_entry(name);
		if(entry < 0)
		{
			entry = wind_find_free_entry();
			if(entry < 0) return (FILE*)0;
			e = wind_entry_ptr(entry);
			en = (char*)e;
			n = 0;
			while(n < 40)
			{
				en[n] = 0;
				n = n + 1;
			}
			n = 0;
			while(name[n] != 0 && n < 39)
			{
				en[n] = name[n];
				n = n + 1;
			}
			e[7] = 1;
			sb = (unsigned long*)wind_sb;
			sb[5] = sb[5] + 1;
		}
		e = wind_entry_ptr(entry);
		e[5] = wind_next_free;
		e[6] = 0;
		wind_next_free = wind_next_free + 1;
	}

	slot = 0;
	while(slot < 32 && wind_fd_used[slot] != 0) slot = slot + 1;
	if(slot >= 32) return (FILE*)0;
	wind_fd_used[slot] = 1;
	wind_fd_entry[slot] = entry;
	wind_fd_pos[slot] = 0;
	(void)i;
	(void)mode;
	return (FILE*)(slot + 3);
}

int close(FILE* f)
{
	unsigned long fd;
	int slot;
	fd = f;
	if(fd < 3 || fd >= 35) return 0;
	slot = fd - 3;
	if(wind_fd_used[slot] == 0) return 0;
	wind_fd_used[slot] = 0;
	wind_fs_flush();
	return 0;
}

int brk(void* addr)
{
	unsigned long target;
	target = addr;
	if(target == 0) return wind_heap_cur;
	if(target > WIND_HEAP_LIMIT) return -4;
	if(target < wind_heap_cur) return wind_heap_cur;
	wind_heap_cur = target;
	return wind_heap_cur;
}

void exit(int value)
{
	(void)value;
	wind_fs_flush();
	wind_halt();
}

int wind_start(void)
{
	int ret;
	wind_fs_init();
	ret = main(wind_argc, wind_argv);
	exit(ret);
	return ret;
}
