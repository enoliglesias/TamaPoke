#include "sdmon.h"
#include "pin_config.h"
#include <FS.h>
#if BOARD_AMOLED_175C
#include <LittleFS.h>
static fs::FS &SpriteFS = LittleFS;
#elif HAS_SD && SD_SPI
#include <SPI.h>
#include <SD.h>
static SPIClass sdSpi(FSPI);
static fs::FS &SpriteFS = SD;
#else
#include <SD_MMC.h>
#include <driver/sdmmc_host.h>
#include <esp_vfs_fat.h>
#if defined(SDMMC_LDO_CHANNEL)
#include <sd_pwr_ctrl_by_on_chip_ldo.h>
#include "esp32-hal-ldo.h"
#endif
static fs::FS &SpriteFS = SD_MMC;
#endif

bool sdReady = false;
bool sdDirty = false;
SdThumbs thumbs;

// --- Sprite cache ---------------------------------------------------------------
// PMD files read from the SD stay in PSRAM, the least recently used leaving first
// once they pass SPRITE_CACHE_BYTES, so showing one again skips the SD read: 65-95
// ms for one over the P4's 1-bit SDMMC, a stall on every detent of the knob in the
// gallery. A low-priority task reads ahead the ones spritePrefetch() asks for. The
// cache hands out copies, so evicting an entry never frees a sprite in use.
#ifndef SPRITE_CACHE_BYTES
#define SPRITE_CACHE_BYTES 0  // off unless the board sets a budget (board.h)
#endif

#if SPRITE_CACHE_BYTES
#include <freertos/semphr.h>
#include <freertos/queue.h>

struct CachedSprite {
  uint16_t key = 0;  // dex | shiny << 8; 0 = free slot
  char path[20] = "";
  uint8_t *data = nullptr;
  uint32_t size = 0;
  uint32_t used = 0;  // cacheTick_ at the last use
};
static const int kCacheSlots = 96;
static CachedSprite cache_[kCacheSlots];
static uint32_t cacheBytes_ = 0, cacheTick_ = 0, cacheGen_ = 0;
static SemaphoreHandle_t cacheLock_ = nullptr;
static QueueHandle_t prefetchQ_ = nullptr;

static uint16_t cacheKey(uint8_t dex, bool shiny) { return dex | (shiny ? 0x100 : 0); }

static CachedSprite *cacheFind(uint16_t key) {
  for (CachedSprite &c : cache_)
    if (c.key == key) return &c;
  return nullptr;
}

static void cacheDrop(CachedSprite &c) {
  free(c.data);
  cacheBytes_ -= c.size;
  c = CachedSprite();
}

// Takes ownership of `data` if it returns true. `gen` is cacheGen_ from before the
// file was read: a clear since then means the file may have changed.
static bool cacheAdopt(uint16_t key, const char *path, uint8_t *data, uint32_t size, uint32_t gen) {
  if (!cacheLock_ || size > SPRITE_CACHE_BYTES / 4) return false;
  xSemaphoreTake(cacheLock_, portMAX_DELAY);
  bool ok = gen == cacheGen_ && !cacheFind(key);
  while (ok) {
    CachedSprite *freeSlot = nullptr, *oldest = nullptr;
    for (CachedSprite &c : cache_) {
      if (!c.key) { if (!freeSlot) freeSlot = &c; }
      else if (!oldest || c.used < oldest->used) oldest = &c;
    }
    if (freeSlot && cacheBytes_ + size <= SPRITE_CACHE_BYTES) {
      freeSlot->key = key;
      snprintf(freeSlot->path, sizeof(freeSlot->path), "%s", path);
      freeSlot->data = data;
      freeSlot->size = size;
      freeSlot->used = ++cacheTick_;
      cacheBytes_ += size;
      break;
    }
    if (!oldest) ok = false;
    else cacheDrop(*oldest);
  }
  xSemaphoreGive(cacheLock_);
  return ok;
}

// A copy of the cached file in a new PSRAM block, or false if it is not cached
static bool cacheCopy(uint16_t key, uint8_t **data, uint32_t *size, char *path, size_t pathLen) {
  if (!cacheLock_) return false;
  xSemaphoreTake(cacheLock_, portMAX_DELAY);
  CachedSprite *c = cacheFind(key);
  uint8_t *copy = c ? (uint8_t *)ps_malloc(c->size) : nullptr;
  if (copy) {
    memcpy(copy, c->data, c->size);
    *data = copy;
    *size = c->size;
    snprintf(path, pathLen, "%s", c->path);
    c->used = ++cacheTick_;
  }
  xSemaphoreGive(cacheLock_);
  return copy != nullptr;
}

static uint32_t cacheGeneration() {
  if (!cacheLock_) return 0;
  xSemaphoreTake(cacheLock_, portMAX_DELAY);
  uint32_t g = cacheGen_;
  xSemaphoreGive(cacheLock_);
  return g;
}
#endif

// Reads a PMD file (TPK2) into a new PSRAM block: the shiny one if asked and
// present, else the normal one. `path` gets the file read.
static bool readPmdFile(uint8_t dexNum, bool shiny, uint8_t **data, uint32_t *size, char *path, size_t pathLen) {
  snprintf(path, pathLen, "/mons/p%s%03u.bin", shiny ? "s" : "", dexNum);
  File f = SpriteFS.open(path, FILE_READ);
  if (!f && shiny) {  // sin shiny PMD: usa el normal
    snprintf(path, pathLen, "/mons/p%03u.bin", dexNum);
    f = SpriteFS.open(path, FILE_READ);
  }
  if (!f) return false;

  uint32_t sz = f.size();
  if (sz < 7 || sz > 3UL * 1024 * 1024) { f.close(); return false; }
  uint8_t *blob = (uint8_t *)ps_malloc(sz);
  if (!blob || f.read(blob, sz) != sz || memcmp(blob, "TPK2", 4) != 0) {
    free(blob);
    f.close();
    return false;
  }
  f.close();
  *data = blob;
  *size = sz;
  return true;
}

#if SPRITE_CACHE_BYTES
static void prefetchTask(void *) {
  for (;;) {
    uint16_t key;
    if (xQueueReceive(prefetchQ_, &key, portMAX_DELAY) != pdTRUE || !sdReady) continue;
    xSemaphoreTake(cacheLock_, portMAX_DELAY);
    const bool cached = cacheFind(key) != nullptr;
    const uint32_t gen = cacheGen_;
    xSemaphoreGive(cacheLock_);
    if (cached) continue;
    uint8_t *blob = nullptr;
    uint32_t size = 0;
    char path[20];
    if (!readPmdFile(key & 0xFF, key & 0x100, &blob, &size, path, sizeof(path))) continue;
    if (!cacheAdopt(key, path, blob, size, gen)) free(blob);
  }
}

static void spriteCacheBegin() {
  if (cacheLock_) return;
  cacheLock_ = xSemaphoreCreateMutex();
  prefetchQ_ = xQueueCreate(6, sizeof(uint16_t));
  if (!cacheLock_ || !prefetchQ_ ||
      xTaskCreate(prefetchTask, "spritepf", 4096, nullptr, 1, nullptr) != pdPASS) {
    Serial.println("sprite cache: unavailable");
    if (prefetchQ_) vQueueDelete(prefetchQ_);
    if (cacheLock_) vSemaphoreDelete(cacheLock_);
    prefetchQ_ = nullptr;
    cacheLock_ = nullptr;
    return;
  }
  Serial.printf("sprite cache: %u KB in PSRAM\n", (unsigned)(SPRITE_CACHE_BYTES / 1024));
}

void spritePrefetch(uint8_t dexNum, bool shiny) {
  if (!prefetchQ_ || dexNum < 1 || dexNum > 151) return;
  uint16_t key = cacheKey(dexNum, shiny);
  xQueueSend(prefetchQ_, &key, 0);  // queue full: the knob has moved on anyway
}

void spriteCacheClear() {
  if (!cacheLock_) return;
  xSemaphoreTake(cacheLock_, portMAX_DELAY);
  for (CachedSprite &c : cache_)
    if (c.key) cacheDrop(c);
  cacheGen_++;
  xSemaphoreGive(cacheLock_);
}
#else
static void spriteCacheBegin() {}
void spritePrefetch(uint8_t, bool) {}
void spriteCacheClear() {}
#endif

bool PmdMon::load(uint8_t dexNum, bool shiny) {
  unload();
  if (!sdReady) return false;

  char path[20];
  uint32_t size = 0;
  bool fromCache = false;
#if SPRITE_CACHE_BYTES
  const uint16_t key = cacheKey(dexNum, shiny);
  fromCache = cacheCopy(key, &blob, &size, path, sizeof(path));
  if (!fromCache) {
    const uint32_t gen = cacheGeneration();
    if (!readPmdFile(dexNum, shiny, &blob, &size, path, sizeof(path))) return false;
    uint8_t *copy = (uint8_t *)ps_malloc(size);
    if (copy) {
      memcpy(copy, blob, size);
      if (!cacheAdopt(key, path, copy, size, gen)) free(copy);
    }
  }
#else
  if (!readPmdFile(dexNum, shiny, &blob, &size, path, sizeof(path))) return false;
#endif

  uint8_t nActs = blob[4];
  memcpy(&palCount, blob + 5, 2);
  if (palCount > 256 || (uint32_t)7 + palCount * 2 > size) { unload(); return false; }
  memcpy(pal, blob + 7, palCount * 2);

  const uint8_t *p = blob + 7 + palCount * 2;
  const uint8_t *end = blob + size;
  for (uint8_t i = 0; i < nActs && p + 4 <= end; i++) {
    uint8_t id = p[0], w = p[1], h = p[2], nf = p[3];
    p += 4;
    if (id >= PMD_NACTS || nf > 24) { unload(); return false; }
    // valida que ms[] y los datos del frame caben en el blob (archivo truncado)
    uint32_t bytes = (uint32_t)nf * 2 + (uint32_t)w * h * nf;
    if (w == 0 || h == 0 || nf == 0 || p + bytes > end) { unload(); return false; }
    PmdAct &a = acts[id];
    a.w = w;
    a.h = h;
    a.frames = nf;
    for (uint8_t k = 0; k < nf; k++) {
      a.ms[k] = p[0] | (p[1] << 8);
      if (a.ms[k] == 0) a.ms[k] = 100;  // nunca 0: pmdFrameAt() giraria sin avanzar
      p += 2;
    }
    a.data = p;
    p += (uint32_t)w * h * nf;
    // fila mas baja con contenido en cualquier frame: anclar por los pies
    uint8_t base = 1;
    for (uint8_t f = 0; f < nf; f++) {
      const uint8_t *fr = a.data + (uint32_t)f * w * h;
      for (int r = h - 1; r >= 0; r--) {
        bool any = false;
        for (int c = 0; c < w && !any; c++)
          if (fr[r * w + c] != 0xFF) any = true;
        if (any) { if (r + 1 > base) base = r + 1; break; }
      }
    }
    a.base = base;
  }
  loaded = true;
  Serial.printf("cargado %s (%u KB)%s\n", path, (unsigned)(size / 1024), fromCache ? " de cache" : "");
  return true;
}

void PmdMon::unload() {
  if (blob) {
    free(blob);
    blob = nullptr;
  }
  for (auto &a : acts) {
    a.w = a.h = a.frames = a.base = 0;
    a.data = nullptr;
  }
  loaded = false;
}

void SdThumbs::unload() {
  if (data) { free(data); data = nullptr; }
  loaded = false;
  count = 0;
  size = 0;
}

bool SdThumbs::load() {
  unload();  // recargar sin fugar el blob anterior
  if (!sdReady) return false;
  File f = SpriteFS.open("/mons/thumbs.bin", FILE_READ);
  if (!f) {
    Serial.println("sin thumbs.bin (galeria sin miniaturas)");
    return false;
  }
  uint32_t sz = f.size();
  // acota el tamano: evita un ps_malloc absurdo con un archivo corrupto
  if (sz < 10 || sz > 2UL * 1024 * 1024) {
    Serial.println("thumbs.bin invalido (tamano)");
    f.close();
    return false;
  }
  data = (uint8_t *)ps_malloc(sz);
  if (!data || f.read(data, sz) != sz || memcmp(data, "TPTH", 4) != 0) {
    Serial.println("thumbs.bin invalido");
    if (data) { free(data); data = nullptr; }
    f.close();
    return false;
  }
  f.close();
  memcpy(&count, data + 4, 2);
  // la tabla de offsets (uno por especie) debe caber entera en lo leido
  if ((uint32_t)6 + 4UL * count > sz) {
    Serial.println("thumbs.bin invalido (tabla de offsets)");
    unload();
    return false;
  }
  size = sz;
  loaded = true;
  Serial.printf("miniaturas cargadas: %u (%u KB)\n", count, sz / 1024);
  return true;
}

const uint8_t *SdThumbs::get(int16_t dex) const {
  if (!loaded || dex < 1 || dex > count) return nullptr;
  uint32_t off;
  memcpy(&off, data + 6 + 4 * (dex - 1), 4);
  // el offset viene del fichero sin comprobar: sin esto, un thumbs.bin truncado
  // o corrupto hacia leer fuera de la reserva de PSRAM
  if (off > size - 3) return nullptr;  // la cabecera w,h,palCount debe caber (size >= 10 siempre)
  uint32_t need = 3 + (uint32_t)data[off + 2] * 2 + (uint32_t)data[off] * data[off + 1];
  if (need > size || off > size - need) return nullptr;  // y el blob entero tambien
  return data + off;
}

// solo las placas con SDMMC (1.75 original y bola 1.28) pueden formatear; en las demas SDFORMAT da ERR
#define SD_CAN_FORMAT (HAS_SD && !SD_SPI && !BOARD_AMOLED_175C)

#if SD_CAN_FORMAT
static bool sdMount() {
  sdReady = SD_MMC.begin("/sdcard", true /* modo 1-bit */, false /* no formatear */);
  if (sdReady) {
    Serial.printf("SD montada: %llu MB\n", SD_MMC.cardSize() / (1024ULL * 1024ULL));
    SD_MMC.mkdir("/mons");
  } else {
    Serial.println("SD no detectada o sin formato FAT32 (el juego usa los sprites de flash)");
  }
  return sdReady;
}

// Formatea una tarjeta que no monta. No se usa el formateo de SD_MMC.begin(): deja clusters de 512
// bytes, y en una tarjeta de 16 GB escribir esas FAT tarda mas de 3 minutos. Con 32 KB son segundos.
// Primero se intenta montar: una tarjeta que se lee no se borra nunca.
static bool sdFormat() {
  sdmmc_host_t host = SDMMC_HOST_DEFAULT();
  host.flags = SDMMC_HOST_FLAG_1BIT;
  sdmmc_slot_config_t slot = SDMMC_SLOT_CONFIG_DEFAULT();
#if defined(SDMMC_LDO_CHANNEL)
  // ESP32-P4 slot 0: fixed IO MUX pins (0 means "not set" to ESP-IDF) and the
  // card powered from an on-chip LDO, the same setup SD_MMC.begin() uses.
  host.slot = SDMMC_HOST_SLOT_0;
  slot.clk = slot.cmd = slot.d0 = slot.d1 = slot.d2 = slot.d3 = GPIO_NUM_0;
  slot.d4 = slot.d5 = slot.d6 = slot.d7 = GPIO_NUM_0;
  sd_pwr_ctrl_ldo_config_t ldoCfg = {};
  ldoCfg.ldo_chan_id = SDMMC_LDO_CHANNEL;
  sd_pwr_ctrl_handle_t pwr = nullptr;
  ldoSdmmcPrepareAcquire(SDMMC_LDO_CHANNEL);
  if (sd_pwr_ctrl_new_on_chip_ldo(&ldoCfg, &pwr) != ESP_OK) {
    ldoSdmmcDriverCreateFailed(SDMMC_LDO_CHANNEL);
    Serial.println("SD: no se pudo alimentar la tarjeta (LDO)");
    return false;
  }
  ldoSdmmcDriverAttached(SDMMC_LDO_CHANNEL);
  host.pwr_ctrl_handle = pwr;
#else
  host.slot = SDMMC_HOST_SLOT_1;
  slot.clk = (gpio_num_t)SDMMC_CLK;
  slot.cmd = (gpio_num_t)SDMMC_CMD;
  slot.d0 = (gpio_num_t)SDMMC_DATA;
#endif
  slot.width = 1;
  esp_vfs_fat_sdmmc_mount_config_t cfg = {};
  cfg.format_if_mount_failed = true;
  cfg.max_files = 1;
  cfg.allocation_unit_size = 32 * 1024;
  sdmmc_card_t *card = nullptr;
  esp_err_t err = esp_vfs_fat_sdmmc_mount("/sdfmt", &host, &slot, &cfg, &card);
  if (err == ESP_OK) esp_vfs_fat_sdcard_unmount("/sdfmt", card);
#if defined(SDMMC_LDO_CHANNEL)
  sd_pwr_ctrl_del_on_chip_ldo(pwr);  // SD_MMC.begin() below takes the LDO again
  ldoSdmmcDriverDetached(SDMMC_LDO_CHANNEL);
#endif
  if (err != ESP_OK) {
    Serial.printf("SD: no se pudo formatear (0x%x)\n", err);
    return false;
  }
  return sdMount();
}
#endif

bool sdBegin() {
  spriteCacheBegin();
#if BOARD_AMOLED_175C
  // Do not auto-format: a failed mount almost always means the LittleFS image
  // has not been flashed yet, and formatting would wipe a later write.
  // Partition label "storage" matches boards/175c/partitions.csv. Mount at "/littlefs"
  // (ESP-IDF VFS rejects "/") ; fs::FS paths like /mons/... are relative to
  // that mount point, so SpriteFS.open() does not need a prefix.
  sdReady = LittleFS.begin(false, "/littlefs", 10, "storage");
  if (sdReady) {
    Serial.printf("LittleFS montado: %llu KB usados de %llu KB\n",
                  LittleFS.usedBytes() / 1024ULL, LittleFS.totalBytes() / 1024ULL);
    LittleFS.mkdir("/mons");
  } else {
    Serial.println("LittleFS no montado (flashea tools/flash_175c.sh --fs o el .img)");
  }
  return sdReady;
#elif HAS_SD && SD_SPI
  // Debe correr despues de gfx->begin(): SCK/MOSI son los del bus 3-wire de la
  // pantalla, que solo se usa dentro de begin(). El ST7701S se deja deseleccionado
  // (CS alto) o tomaria el trafico del SD como comandos.
  pinMode(LCD_CS, OUTPUT);
  digitalWrite(LCD_CS, HIGH);
  sdSpi.begin(SD_SPI_SCK, SD_SPI_MISO, SD_SPI_MOSI, -1);
  // nunca formatea (format_if_empty=false): la tarjeta debe venir en FAT32
  sdReady = SD.begin(SD_SPI_CS, sdSpi, SD_SPI_HZ, "/sdcard", 5, false);
  if (!sdReady) sdReady = SD.begin(SD_SPI_CS, sdSpi, 4000000, "/sdcard", 5, false);
  if (sdReady) {
    Serial.printf("SD montada: %llu MB\n", SD.cardSize() / (1024ULL * 1024ULL));
    Serial.printf("SD tipo: %d\n", (int)SD.cardType());
    SD.mkdir("/mons");
  } else {
    Serial.println("SD no detectada (el juego usa los sprites de flash)");
  }
  return sdReady;
#elif HAS_SD
  // Nunca formatea al arrancar: una tarjeta que no monta (exFAT de una camara, p. ej.) puede llevar
  // ficheros del usuario. Solo con SDFORMAT, que el instalador web manda tras pedir confirmacion.
  SD_MMC.setPins(SDMMC_CLK, SDMMC_CMD, SDMMC_DATA);
  return sdMount();
#else
  // placa sin SD: el juego va solo con los sprites de flash
  Serial.println("SD no disponible en esta placa (el juego usa los sprites de flash)");
  return false;
#endif
}

bool SdMon::load(uint8_t dexNum, bool shiny) {
  unload();
  if (!sdReady) return false;

  char path[24];
  snprintf(path, sizeof(path), "/mons/%s%03u.bin", shiny ? "s" : "", dexNum);
  File f = SpriteFS.open(path, FILE_READ);
  if (!f && shiny) {  // sin variante shiny: usa la normal
    snprintf(path, sizeof(path), "/mons/%03u.bin", dexNum);
    f = SpriteFS.open(path, FILE_READ);
  }
  if (!f) {
    Serial.printf("no existe %s\n", path);
    return false;
  }

  char magic[4];
  uint16_t header[4];
  if (f.read((uint8_t *)magic, 4) != 4 || memcmp(magic, "TPK1", 4) != 0 ||
      f.read((uint8_t *)header, 8) != 8) {
    f.close();
    return false;
  }
  w = header[0];
  h = header[1];
  frames = header[2];
  frameMs = header[3];
  // acota dimensiones: evita size desbordado o absurdo con archivo corrupto
  if (f.read((uint8_t *)&palCount, 2) != 2 || palCount > 256 ||
      w == 0 || w > 256 || h == 0 || h > 256 || frames == 0 || frames > 64) {
    f.close();
    return false;
  }
  if (f.read((uint8_t *)pal, palCount * 2) != palCount * 2) {
    f.close();
    return false;
  }

  uint32_t size = (uint32_t)w * h * frames;
  data = (uint8_t *)ps_malloc(size);
  if (!data) {
    Serial.println("sin PSRAM para el sprite");
    f.close();
    return false;
  }
  uint32_t got = f.read(data, size);
  f.close();
  if (got != size) {
    Serial.printf("%s truncado (%u de %u)\n", path, got, size);
    unload();
    return false;
  }

  // zoom entero para que el bicho mida ~200 px de alto en pantalla
  scale = 200 / h;
  if (scale < 2) scale = 2;
  if (scale > 5) scale = 5;

  Serial.printf("cargado %s: %ux%u x%u frames @%ums, escala %u\n",
                path, w, h, frames, frameMs, scale);
  loaded = true;
  return true;
}

void SdMon::unload() {
  if (data) {
    free(data);
    data = nullptr;
  }
  loaded = false;
}

// ---------------------------------------------------------------------------
// Protocolo de carga por USB (para llenar el almacenamiento de sprites (SD o LittleFS) por USB):
//   PUT <ruta> <bytes>\n  + datos crudos   -> "OK" ... "DONE"
//   LS\n                                   -> listado de /mons
//   SDINFO\n                               -> espacio, y si la tarjeta se lee o se puede formatear
//   SDFORMAT\n                             -> formatea una tarjeta que no monta; si ya se lee, ERR
//   BAUD <rate>\n                          -> "OK" y cambia la velocidad del puerto serie
// Usar con tools/send_sd.py
// ---------------------------------------------------------------------------

bool sdSerialCommand(const String &line) {
  if (line.startsWith("PUT ")) {
    int sp = line.lastIndexOf(' ');
    String path = line.substring(4, sp);
    uint32_t size = line.substring(sp + 1).toInt();
    if (!sdReady || size == 0 || size > 4 * 1024 * 1024) {
      Serial.println("ERR");
      return true;
    }
    if (!path.startsWith("/")) path = "/" + path;
    // acota la escritura a /mons/: la ruta llega tal cual de la linea serie, sin
    // sanear, asi que un PUT manipulado podria escribir en cualquier sitio de la
    // tarjeta. Los dos clientes reales (tools/send_sd.py y web/index.html) ya
    // mandan nombres con el prefijo mons/.
    if (!path.startsWith("/mons/") || path.indexOf("..") >= 0) {
      Serial.println("ERR");
      return true;
    }
    // FILE_WRITE ANADE al final si el fichero ya existe, asi que reintentar uno
    // que quedo a medias lo alargaba en vez de reemplazarlo: quedaba un sprite
    // corrupto y mas grande que el original. Importa mas desde que el instalador
    // reanuda transferencias cortadas, porque reintenta justo los que fallaron.
    spriteCacheClear();  // the cached copy of this file would outlive it
    if (SpriteFS.exists(path)) SpriteFS.remove(path);
    File f = SpriteFS.open(path, FILE_WRITE);
    if (!f) {
      Serial.println("ERR");
      return true;
    }
    Serial.println("OK");
    static uint8_t buf[2048];
    uint32_t remaining = size;
    Serial.setTimeout(5000);
    while (remaining > 0) {
      size_t want = remaining > sizeof(buf) ? sizeof(buf) : remaining;
      size_t n = Serial.readBytes(buf, want);
      if (n == 0) break;  // timeout
      // sin mirar el retorno, una tarjeta llena o con fallo de escritura daba
      // DONE igualmente y dejaba el fichero truncado en la SD: justo la entrada
      // corrupta contra la que hay que protegerse luego al cargar el sprite
      if (f.write(buf, n) != n) break;
      remaining -= n;
      Serial.println("#");  // ack: listo para el siguiente bloque
    }
    f.close();
    Serial.setTimeout(1000);
    // a medias no sirve: el sprite cortado se quedaba en la tarjeta hasta reintentarlo
    if (remaining != 0) SpriteFS.remove(path);
    sdDirty = (remaining == 0);
    Serial.println(remaining == 0 ? "DONE" : "ERR");
    return true;
  } else if (line.startsWith("BAUD ")) {
    // On boards whose Serial is a real UART behind a USB bridge (the P4 Knob's
    // CH343), 41 MB of sprites take about an hour at 115200. Over USB CDC the
    // rate means nothing, so it is accepted and ignored. A reboot goes back to
    // 115200.
    static const uint32_t kRates[] = {115200, 230400, 460800, 921600, 1500000, 2000000};
    uint32_t baud = line.substring(5).toInt();
    bool known = false;
    for (uint32_t r : kRates) known = known || (r == baud);
    if (!known) {
      Serial.println("ERR");
      return true;
    }
    Serial.println("OK");
#if !ARDUINO_USB_CDC_ON_BOOT
    Serial.flush();
    Serial.updateBaudRate(baud);
#endif
    return true;
  } else if (line == "SDINFO") {  // diagnostico remoto de "no me reconoce la SD"
#if BOARD_AMOLED_175C
    Serial.printf("total=%llu used=%llu\n", (unsigned long long)LittleFS.totalBytes(), (unsigned long long)LittleFS.usedBytes());
#elif HAS_SD && SD_SPI
    Serial.printf("total=%llu used=%llu\n", SD.totalBytes(), SD.usedBytes());
#else
    Serial.printf("total=%llu used=%llu\n", SD_MMC.totalBytes(), SD_MMC.usedBytes());
#endif
    // el instalador web solo ofrece formatear si ve canformat=1
    Serial.printf("ready=%d canformat=%d\n", sdReady ? 1 : 0, (SD_CAN_FORMAT && !sdReady) ? 1 : 0);
    Serial.println("DONE");
    return true;
  } else if (line == "SDFORMAT") {  // formatea a FAT32 una tarjeta que no monta (la borra entera)
#if SD_CAN_FORMAT
    if (!sdReady && sdFormat()) {
      spriteCacheClear();
      sdDirty = true;
      Serial.println("DONE");
      return true;
    }
#endif
    Serial.println("ERR");
    return true;
  } else if (line == "LS") {
    File dir = SpriteFS.open("/mons");
    if (dir) {
      File e;
      while ((e = dir.openNextFile())) {
        Serial.printf("%s %u\n", e.name(), (uint32_t)e.size());
        e.close();
      }
      dir.close();
    }
    Serial.println("DONE");
    return true;
  }
  return false;
}

// ---------- copies of the save ----------

static const char BK_DIR[] = "/tamapoke", BK_NEW[] = "/tamapoke/save.txt",
                  BK_OLD[] = "/tamapoke/save-1.txt", BK_TMP[] = "/tamapoke/save.tmp";

bool backupWrite(const char *text, size_t len) {
  if (!sdReady || !text || !len) return false;
  SpriteFS.mkdir(BK_DIR);
  File f = SpriteFS.open(BK_TMP, FILE_WRITE);
  if (!f) return false;
  const size_t put = f.write((const uint8_t *)text, len);
  f.close();
  if (put != len) {
    SpriteFS.remove(BK_TMP);
    return false;
  }
  if (SpriteFS.exists(BK_NEW)) {
    SpriteFS.remove(BK_OLD);
    SpriteFS.rename(BK_NEW, BK_OLD);
  }
  return SpriteFS.rename(BK_TMP, BK_NEW);
}

size_t backupRead(uint8_t gen, char *out, size_t cap) {
  if (!out || !cap) return 0;
  out[0] = 0;
  if (!sdReady) return 0;
  File f = SpriteFS.open(gen ? BK_OLD : BK_NEW, FILE_READ);
  if (!f) return 0;
  const size_t size = f.size();
  size_t got = 0;
  if (size < cap) got = f.read((uint8_t *)out, size);
  f.close();
  if (got != size || size >= cap) {
    out[0] = 0;
    return 0;
  }
  out[got] = 0;
  return got;
}

// ---------- the battery log ----------

static const char BL_NEW[] = "/tamapoke/battery.csv", BL_OLD[] = "/tamapoke/battery-1.csv";
static const size_t BL_MAX = 512 * 1024;

bool batLogAppend(const char *line) {
  if (!sdReady || !line) return false;
  SpriteFS.mkdir(BK_DIR);
  File f = SpriteFS.open(BL_NEW, FILE_APPEND);
  if (!f) return false;
  const size_t size = f.size();
  f.close();
  if (size > BL_MAX) {
    SpriteFS.remove(BL_OLD);
    SpriteFS.rename(BL_NEW, BL_OLD);
  }
  f = SpriteFS.open(BL_NEW, FILE_APPEND);
  if (!f) return false;
  const size_t len = strlen(line);
  const bool ok = f.write((const uint8_t *)line, len) == len && f.write('\n') == 1;
  f.close();
  return ok;
}

void batLogPrint() {
  for (const char *path : { BL_OLD, BL_NEW }) {
    if (!sdReady) break;
    File f = SpriteFS.open(path, FILE_READ);
    if (!f) continue;
    uint8_t buf[256];
    size_t n;
    while ((n = f.read(buf, sizeof(buf))) > 0) Serial.write(buf, n);
    f.close();
  }
}

void batLogClear() {
  if (!sdReady) return;
  SpriteFS.remove(BL_OLD);
  SpriteFS.remove(BL_NEW);
}
