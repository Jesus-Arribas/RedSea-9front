#include <u.h>
#include <libc.h>

#define CDIR_FILENAME_LEN 38 //Must include terminator zero

enum {
    RS_ATTR_READ_ONLY  = 0x001,
    RS_ATTR_DIR        = 0x010,
    RS_ATTR_DELETED    = 0x100,
    RS_ATTR_COMPRESSED = 0x400,
    RS_ATTR_CONTIGUOUS = 0x800
};

typedef struct CDate CDate;
struct CDate
{
	u32int time;
	s32int date;
};

typedef struct CDir CDir;
struct CDir
{
	u16int attr;
	u8int name[CDIR_FILENAME_LEN];
	s64int clus;
	s64int size;
	CDate datetime;
};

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

typedef struct {
	RedSeaBoot boot;
	int fd;
} Context;


long RedSeaRead(Context *ctx, CDir *entry, void *buf, long nbytes, vlong offset);
int RedSeaInit(Context *ctx, char *iso);
int RedSeaPath(Context *ctx, CDir *entry, char *path);
CDir* RedSeaList(Context *ctx, s64int clus, int *nentries);

long
RedSeaRead(Context *ctx, CDir *entry, void *buf, long nbytes, vlong offset)
{	
	if (nbytes < 0 || offset < 0) return -1;
	if (offset > entry->size) offset = entry->size;
	if ((offset + nbytes) > entry->size) nbytes = entry->size - offset;
	return pread(ctx->fd, buf, nbytes, entry->clus * 512 + offset);
}


int
RedSeaInit(Context *ctx, char *iso)
{
	if ((ctx->fd = open(iso, OREAD)) == -1) return 1;
	
	if ((pread(ctx->fd, &ctx->boot, sizeof(RedSeaBoot), 0xB000) == 512)
		&& ctx->boot.signature == 0x88
		&& ctx->boot.signature2 == 0xAA55)
		return 0;
	return 1;
}

int
RedSeaPath(Context *ctx, CDir *entry, char *path)
{
	int i, j, found, nfields, nentries;
	vlong clus;
	char *fields[64];
	CDir *dirp;

	clus = ctx->boot.root_clus;
	nfields = getfields(path, fields, 64, 1,"/");
	for (i=0; i<nfields; i++) {
		found = 0;
		dirp = RedSeaList(ctx, clus, &nentries);
		for (j=0; j<nentries; j++) {
			if (strcmp((char *)dirp[j].name, fields[i]) == 0) {
				clus = dirp[j].clus;
				*entry = dirp[j];
				found = 1;
				break;
			}
		}
		free(dirp);
		if (!found) {
			return 1;
		}
	}
	return 0;
}

CDir*
RedSeaList(Context *ctx, s64int clus, int *nentries)
{
	int i, entries;
	vlong offset;
	CDir dir, *dirp, *aux;
	
	offset = clus * 512;
	if (pread(ctx->fd, &dir,sizeof(dir), offset) != 64)
		return nil;
	entries = dir.size / 64;
	dirp = malloc(dir.size);
	if (dirp == nil) return nil;
	aux = dirp;
	for (i=0; i< entries; i++) {
		if (pread(ctx->fd,aux,sizeof(dir), offset) != 64) {
			free(dirp);
			return nil;
		}

		if ((aux->attr & RS_ATTR_DELETED) == 0)
			aux++;
		offset += 64;
	}
	*nentries = aux - dirp;
	if (*nentries == 0) {
		free(dirp);
		return nil;
	}
	return realloc(dirp, (uchar*)aux - (uchar*)dirp);
}

void
main(int argc, char **argv)
{	
	int nentries;
	Context ctx;
	CDir *list;
	
	CDir dir;
	
	char buf[1024];
	int bytesread;

	char ruta[] = "Adam";

	if (RedSeaInit("TempleOS.ISO", &ctx) != 0)
		exits("Bad image");
	
	if (RedSeaPath(ruta, &ctx, &dir) != 0)
		exits("Bad route");
	

	list = RedSeaList(dir.clus, &ctx, list, &nentries);
	
	print("%s",buf);
	
	for (int i=0; i<nentries; i++) {
		print("%s\n",list[i].name);
	} 
	
	exits(nil);
}
