// pge_hal_storage_* on FatFs (ChaN). Required ffconf (FatFs R0.12c in Cube): _USE_LFN >= 1 with a static buffer
// (no heap), because names like "x.sav.tmp" are not 8.3; _FS_READONLY 0; _FS_MINIMIZE 0.
// 4 FIL objects cost about 4 * (sector buffer + ~50 B) RAM. A diskio driver (SD / USB MSC) is NOT part of this
// file. Real power-loss behaviour is not verified.
#include "pge_storage_fatfs.h"
#include <string.h>
#include "pge/config.h"
#include "pge/hal/storage.h"

enum { kSlots = 4, kInvalidArg = -1, kIo = -4 };

static FIL g_fil[kSlots];
static bool g_used[kSlots];
static FATFS* g_fs;
static const char* g_drive;
static bool g_mounted;

static bool valid(pge_file f) { return f >= 0 && f < kSlots && g_used[f]; }

static int freeSlot() {
  int i = 0;
  while (i < kSlots && g_used[i]) i++;
  return i;
}

// 1 = the file exists and *clust is its start cluster, 0 = no such file, kIo = cannot tell.
static int startCluster(FIL* fp, const char* path, uint32_t* clust) {
  const FRESULT r = f_open(fp, path, FA_READ);
  if (r == FR_NO_FILE || r == FR_NO_PATH) return 0;
  if (r != FR_OK) return kIo;
  *clust = fp->obj.sclust;
  return f_close(fp) == FR_OK ? 1 : kIo;
}

// A lost last sector write can bring a removed or renamed directory entry back, sharing its cluster chain with a sibling
// (x, x.tmp, x.bak). Truncating or unlinking it would free the sibling's data, so first cut the chain off this entry only.
static int detachShared(FIL* fp, const char* path) {
  size_t n = strlen(path);
  if (n >= 4 && (!strcmp(path + n - 4, ".tmp") || !strcmp(path + n - 4, ".bak"))) n -= 4;
  char sib[PGE_PATH_MAX];
  if (n + 5 > sizeof sib) return 0;
  uint32_t own = 0;
  int r = startCluster(fp, path, &own);
  if (r < 0) return r;
  if (!r || !own) return 0;
  static const char* const kSuffix[] = {"", ".tmp", ".bak"};
  bool shared = false;
  for (const char* suffix : kSuffix) {
    memcpy(sib, path, n);
    strcpy(sib + n, suffix);
    if (!strcmp(sib, path)) continue;
    uint32_t other = 0;
    r = startCluster(fp, sib, &other);
    if (r < 0) return r;
    if (r && other == own) shared = true;
  }
  if (!shared) return 0;
  if (f_open(fp, path, FA_WRITE) != FR_OK) return kIo;
  fp->obj.sclust = 0;
  fp->obj.objsize = 0;
  UINT put = 0;
  const FRESULT wr = f_write(fp, "", 0, &put);  // 0 bytes still marks the file modified, so close writes the entry
  const FRESULT cr = f_close(fp);
  return wr == FR_OK && cr == FR_OK ? 0 : kIo;
}

extern "C" {

int pge_fatfs_storage_bind(FATFS* fs, const char* drive) {
  if (!fs) return kInvalidArg;
  g_fs = fs;
  g_drive = drive ? drive : "";
  return 0;
}

int pge_hal_storage_mount(void) {
  if (!g_fs) return kIo;
  if (g_mounted) return 0;
  if (f_mount(g_fs, g_drive, 1) != FR_OK) return kIo;
  g_mounted = true;
  return 0;
}

int pge_hal_storage_open(const char* path, int mode, pge_file* out) {
  if (!path || !out || (mode != 0 && mode != 1)) return kInvalidArg;
  *out = -1;
  const int i = freeSlot();
  if (i == kSlots || !g_mounted) return kIo;
  if (mode && detachShared(&g_fil[i], path) != 0) return kIo;
  BYTE flags = mode ? (BYTE)(FA_WRITE | FA_CREATE_ALWAYS) : (BYTE)FA_READ;
  if (f_open(&g_fil[i], path, flags) != FR_OK) return kIo;
  g_used[i] = true;
  *out = i;
  return 0;
}

int32_t pge_hal_storage_read(pge_file f, void* buf, uint32_t n) {
  if (!valid(f) || (!buf && n)) return kInvalidArg;
  UINT got = 0;
  if (f_read(&g_fil[f], buf, (UINT)n, &got) != FR_OK) return kIo;
  return (int32_t)got;
}

int32_t pge_hal_storage_write(pge_file f, const void* buf, uint32_t n) {
  if (!valid(f) || (!buf && n)) return kInvalidArg;
  UINT put = 0;
  if (f_write(&g_fil[f], buf, (UINT)n, &put) != FR_OK || put != n) return kIo;
  return (int32_t)put;
}

int pge_hal_storage_close(pge_file f) {
  if (!valid(f)) return kInvalidArg;
  FRESULT r = f_close(&g_fil[f]);
  g_used[f] = false;
  return r == FR_OK ? 0 : kIo;
}

// FatFs fails with FR_EXIST when `to` exists, which is the HAL contract: no pre-check.
int pge_hal_storage_rename(const char* from, const char* to) {
  if (!from || !to) return kInvalidArg;
  return f_rename(from, to) == FR_OK ? 0 : kIo;
}

int pge_hal_storage_remove(const char* path) {
  if (!path) return kInvalidArg;
  const int i = freeSlot();
  if (i == kSlots || detachShared(&g_fil[i], path) != 0) return kIo;
  return f_unlink(path) == FR_OK ? 0 : kIo;
}

}  // extern "C"
