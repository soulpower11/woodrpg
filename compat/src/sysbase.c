/* Minimal system call layer for Wood on a stock arm-none-eabi newlib. */
#include <sys/iosupport.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#define MAX_HANDLES 64
static const devoptab_t dotab_nul={"null"};
const devoptab_t* devoptab_list[STD_MAX]={
  &dotab_nul,&dotab_nul,&dotab_nul,&dotab_nul,&dotab_nul,&dotab_nul,&dotab_nul,&dotab_nul,
  &dotab_nul,&dotab_nul,&dotab_nul,&dotab_nul,&dotab_nul,&dotab_nul,&dotab_nul,&dotab_nul};
__syscalls_t __syscalls;
static int defaultDevice=-1;
static __handle hstd[3]={{0,0},{1,0},{2,0}};
static __handle* handles[MAX_HANDLES]={&hstd[0],&hstd[1],&hstd[2]};
char* fake_heap_start; char* fake_heap_end;

int AddDevice(const devoptab_t* d)
{
  int ii,free_=-1;
  for(ii=3;ii<STD_MAX;++ii)
  {
    if(!strcmp(devoptab_list[ii]->name,d->name)) break;
    if(free_<0&&devoptab_list[ii]==&dotab_nul) free_=ii;
  }
  if(ii==STD_MAX) ii=free_;
  if(ii<0) return -1;
  devoptab_list[ii]=d;
  return ii;
}
int FindDevice(const char* name)
{
  const char* colon=strchr(name,':');
  size_t len;int ii;
  if(!colon) return defaultDevice;
  len=colon-name;
  for(ii=0;ii<STD_MAX;++ii)
    if(devoptab_list[ii]!=&dotab_nul&&strlen(devoptab_list[ii]->name)==len&&!strncasecmp(devoptab_list[ii]->name,name,len)) return ii;
  return -1;
}
int RemoveDevice(const char* name)
{
  int dev=FindDevice(name);
  if(dev<0) return -1;
  devoptab_list[dev]=&dotab_nul;
  return 0;
}
void setDefaultDevice(int dev) { if(dev>2&&dev<STD_MAX) defaultDevice=dev; }
const devoptab_t* GetDeviceOpTab(const char* n) { int d=FindDevice(n); return d<0?NULL:devoptab_list[d]; }
__handle* __get_handle(int fd) { return (fd<0||fd>=MAX_HANDLES)?NULL:handles[fd]; }

#define FAIL(e) do { r->_errno=(e); return -1; } while(0)
#define BYFD(op) __handle* h=__get_handle(fd); if(!h) FAIL(EBADF); const devoptab_t* d=devoptab_list[h->device]; if(!d->op) FAIL(ENOSYS)
#define BYNAME(n,op) int dev=FindDevice(n); if(dev<0) FAIL(ENODEV); const devoptab_t* d=devoptab_list[dev]; if(!d->op) FAIL(ENOSYS)

int _open_r(struct _reent* r,const char* name,int flags,int mode)
{
  BYNAME(name,open_r);
  int fd;
  for(fd=0;fd<MAX_HANDLES&&handles[fd];++fd);
  if(fd==MAX_HANDLES) FAIL(ENFILE);
  __handle* h=malloc(sizeof(__handle)+d->structSize);
  if(!h) FAIL(ENOMEM);
  h->device=dev; h->fileStruct=h+1;
  if(d->open_r(r,h->fileStruct,name,flags,mode)==-1) { free(h); return -1; }
  handles[fd]=h;
  return fd;
}
int _close_r(struct _reent* r,int fd)
{
  __handle* h=__get_handle(fd);
  int res=0;
  if(!h) FAIL(EBADF);
  if(devoptab_list[h->device]->close_r) res=devoptab_list[h->device]->close_r(r,(int)h->fileStruct);
  if(fd>2) free(h);
  handles[fd]=NULL;
  return res;
}
_ssize_t _read_r(struct _reent* r,int fd,void* p,size_t n) { BYFD(read_r); return d->read_r(r,(int)h->fileStruct,p,n); }
_ssize_t _write_r(struct _reent* r,int fd,const void* p,size_t n)
{
  __handle* h=__get_handle(fd);
  if(!h) FAIL(EBADF);
  if(!devoptab_list[h->device]->write_r) { if(fd<3) return n; FAIL(ENOSYS); }
  return devoptab_list[h->device]->write_r(r,(int)h->fileStruct,p,n);
}
_off_t _lseek_r(struct _reent* r,int fd,_off_t pos,int dir) { BYFD(seek_r); return d->seek_r(r,(int)h->fileStruct,pos,dir); }
int _fstat_r(struct _reent* r,int fd,struct stat* st)
{
  __handle* h=__get_handle(fd);
  if(!h) FAIL(EBADF);
  if(!devoptab_list[h->device]->fstat_r) { memset(st,0,sizeof(*st)); st->st_mode=S_IFCHR; return 0; }
  return devoptab_list[h->device]->fstat_r(r,(int)h->fileStruct,st);
}
int _stat_r(struct _reent* r,const char* n,struct stat* st) { BYNAME(n,stat_r); return d->stat_r(r,n,st); }
int _link_r(struct _reent* r,const char* a,const char* b) { BYNAME(a,link_r); return d->link_r(r,a,b); }
int _unlink_r(struct _reent* r,const char* n) { BYNAME(n,unlink_r); return d->unlink_r(r,n); }
int _rename_r(struct _reent* r,const char* a,const char* b)
{
  BYNAME(a,rename_r);
  if(FindDevice(b)!=dev) FAIL(EXDEV);
  return d->rename_r(r,a,b);
}
int rename(const char* a,const char* b) { return _rename_r(_REENT,a,b); }
int _mkdir_r(struct _reent* r,const char* n,int mode) { BYNAME(n,mkdir_r); return d->mkdir_r(r,n,mode); }
int mkdir(const char* n,mode_t mode) { return _mkdir_r(_REENT,n,mode); }
int chdir(const char* n)
{
  struct _reent* r=_REENT;
  BYNAME(n,chdir_r);
  if(d->chdir_r(r,n)<0) return -1;
  setDefaultDevice(dev);
  return 0;
}
int ftruncate(int fd,off_t len) { struct _reent* r=_REENT; BYFD(ftruncate_r); return d->ftruncate_r(r,(int)h->fileStruct,len); }
int fsync(int fd) { struct _reent* r=_REENT; BYFD(fsync_r); return d->fsync_r(r,(int)h->fileStruct); }
int statvfs(const char* n,struct statvfs* b) { struct _reent* r=_REENT; BYNAME(n,statvfs_r); return d->statvfs_r(r,n,b); }

DIR_ITER* diropen(const char* path)
{
  struct _reent* r=_REENT;
  int dev=FindDevice(path);
  if(dev<0) { r->_errno=ENODEV; return NULL; }
  if(!devoptab_list[dev]->diropen_r) { r->_errno=ENOSYS; return NULL; }
  DIR_ITER* h=malloc(sizeof(DIR_ITER)+devoptab_list[dev]->dirStateSize);
  if(!h) { r->_errno=ENOMEM; return NULL; }
  h->device=dev; h->dirStruct=h+1;
  if(!devoptab_list[dev]->diropen_r(r,h,path)) { free(h); return NULL; }
  return h;
}
int dirreset(DIR_ITER* s) { return s?devoptab_list[s->device]->dirreset_r(_REENT,s):-1; }
int dirnext(DIR_ITER* s,char* n,struct stat* st) { return s?devoptab_list[s->device]->dirnext_r(_REENT,s,n,st):-1; }
int dirclose(DIR_ITER* s)
{
  if(!s) return -1;
  int res=devoptab_list[s->device]->dirclose_r(_REENT,s);
  free(s);
  return res;
}

extern char __end__[];
void* _sbrk_r(struct _reent* r,ptrdiff_t incr)
{
  static char* cur;
  char* end=fake_heap_end;
  char* prev;
  if(!cur) cur=fake_heap_start?fake_heap_start:__end__;
  if(!end) end=(char*)__builtin_frame_address(0);
  prev=cur;
  if(cur+incr>end) { r->_errno=ENOMEM; return (void*)-1; }
  cur+=incr;
  return prev;
}
time_t* punixTime;
int _gettimeofday_r(struct _reent* r,struct timeval* tv,void* tz)
{
  if(tv) { tv->tv_sec=punixTime?*punixTime:0; tv->tv_usec=0; }
  return 0;
}
int _isatty_r(struct _reent* r,int fd) { return fd<3; }
int _isatty(int fd) { return fd<3; }
int _getpid_r(struct _reent* r) { return 1; }
int _kill_r(struct _reent* r,int pid,int sig) { FAIL(ENOSYS); }
void _exit(int rc) { if(__syscalls.exit) __syscalls.exit(rc); while(1); }
int _getentropy(void* p,size_t n) { memset(p,0,n); return 0; }
