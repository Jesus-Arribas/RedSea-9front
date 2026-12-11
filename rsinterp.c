#include <u.h>
#include <libc.h>

typedef struct RedSeaBoot RedSeaBoot;
struct RedSeaBoot
{
	u8int jump_and_nop[3];
	u8int signature;	// 0x88
	u8int reserverd[4];
	s64int drv_offset;
	s64int sects;
	s64int root_clus;
	s64int bitmap_sects;
	s64int unique_id;
	u8int code[462];
	u16int signature2;	//0xAA55
};

void
RedSeaInit(char *iso)
{
	int fd;
	RedSeaBoot boot;
	fd = open(iso, OREAD);
	if ((pread(fd, &boot, sizeof(RedSeaBoot), 0xB000) == 512)
		&& boot.signature == 0x88
		&& boot.signature2 == 0xAA55)
	print("good ISO");
}

void
main(int argc, char **argv)
{
	RedSeaInit("TempleOS.ISO");
	exits(nil);
}
