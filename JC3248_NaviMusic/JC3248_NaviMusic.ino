/*
  ESP32-S3 Guition JC3248W535EN  -  Navi + Music remote  v5  (XOAY MAN HINH + SUA HUONG BAN DO)

  - Man hinh NHAC (anh bia bai dang phat) va man hinh BAN DO (anh ban do + banner re) doc lap.
  - XOAY MAN HINH: 4 huong (0/90/180/270). Cham nut "XOAY" tren thanh trang thai, hoac doi trong app.
    Huong duoc luu vao bo nho (NVS) va giu sau khi tat nguon.
  - Moi anh (ban do, anh bia, ban do SD) deu duoc ve qua ham ve cua thu vien Arduino_GFX
    (draw16bitRGBBitmap) nen luon cung huong voi chu va nut - khong con lech doc/ngang.

  MAP_SOURCE:  1 = ANH BAN DO DO DIEN THOAI GUI (mac dinh) | 0 = OFFLINE tu the SD (/tiles/z/x/y.jpg)

  GIAO THUC BLE (service 7a5c0001-...):
    0002 GPS     (write) "lat,lon,speed_kmh,heading"
    0003 MEDIA   (write) "title|artist|nextTitle|nextArtist|playing"
    0004 CTRL    (notify) PLAY_PAUSE | NEXT | PREV | VOL_UP | VOL_DOWN | ZOOM_IN | ZOOM_OUT
                          VIEW_MAP | VIEW_MUSIC | VIEW_MAPSD   (man hinh dang hien, moi 5s)
                          ROT0..ROT3                           (huong man hinh dang dung, moi 5s)
    0005 IMG     (write no-rsp) anh ban do JPEG (320x480 doc / 480x320 ngang): 0x01 header(25B) + 0x02 goi du lieu
    0006 NAV     (write) "code|instruction|distance|extra"  hoac "END"
    0007 NAVICON (write) 200 byte bitmap 1-bit 40x40 (tuy chon)
    0008 COVER   (write no-rsp) anh bia JPEG vuong (cung giao thuc IMG; total=0 => xoa anh)
    0009 CFG     (write) "M1"/"M0" = dung/khong dung ban do ; "R0".."R3" = dat huong man hinh
                         "D1"/"D0" = da/chua chon diem den (AUTO hien ban do) ; "P" = hoi lai trang thai
                         "N<ten>|<tinh nang 1>|<tinh nang 2>" = ten intro (luu NVS) ; "I" = xem thu intro
    CTRL them: SYNC (chip SYNC tren ESP32: yeu cau app nap lai nhac + anh bia)
    CTRL them: ACK:<M|C>:<frame>:<1|0>  (ESP32 bao da nhan anh ban do/anh bia dung hay sai checksum)

  AOD (Always-On Display, v8.9):
    000a AOD (write no-rsp) 0x20 header [seq][item][orient 0=ngang 1=doc][delay u16 ms][total u32][sum u32]
                            0x21 du lieu [seq][offset u32][payload] ; 0x22 = xoa het.  Moi khung = 1 JPEG (GIF = nhieu khung).
    CFG them: A1/A0 = vao/thoat AOD ; AI<giay> = tu vao AOD sau N giay khong cham (0 = tat) ; AP<giay> = nhu AI nhung khi dang phat nhac ; AS<giay> = thoi gian doi anh
              AR1/AR0 = ngau nhien/tuan tu ; AM0/AM1 = anh-gif/dong ho ; AC<epoch UTC>|<lech phut> = dong bo gio
    CTRL them: AODACK:<seq>:<1|0> ; AODS:<dang_AOD 0|1>:<che do>:<so khung>:<KB da dung>:<KB pool>   ; CFG AX = giai phong bo nho AOD
  THONG BAO (v8.10):
    000b NOTIF (write no-rsp) 0x30 tin nhan [0x30][id][phan][so phan][byte...]  (ASCII: "A|id|key|app|tieu de|noi dung" them/cap nhat, "R|id" xoa, "C" xoa het)
                              0x32 icon app 32x32 RGB565 LE [0x32][key u16][offset u16][byte...] (2048 byte)
    CTRL them: NICON:<key> (ESP32 xin app gui lai icon)
    Vuot xuong tu mep tren (1/5 man hinh) mo bang thong bao: doc = nua tren man hinh, ngang = cot ben phai. Cac nut XOAY/RST/AUTO/AOD nam trong bang.
    Trong AOD: cham don = anh/gif ke tiep, cham doi = ve giao dien chinh, chip XOAY (trai tren), chip GIO/ANH (phai tren).
  LYRICS (v8.12):
    000c LYR (write no-rsp) 0x40 [id] = xoa ; 0x41 [id][tong u16][1] = bat dau ; 0x42 [id][idx u16][phan][so phan][phan 0: t_ms u32 LE][UTF-8...] = 1 dong ;
           0x44 [id][idx u16][dau][so chu] + moi chu (byte ket thuc u8, bat dau u16 ms tu dau dong, dai u16 ms) = thoi gian tung chu (v8.40) ;
                            0x43 [id][vi tri ms u32 LE][dang phat 0|1] = dong bo vi tri (ESP32 tu noi suy giua 2 lan dong bo)
    Chip "Lyrics" o goc tren phai anh bia (chi hien khi bai co loi co thoi gian); cham chip = bat/tat loi tren vung anh bia. Font co dau tieng Viet nhung trong ma nguon.
  POPUP/DO SANG: CFG QP1/QP0 = bat/tat popup thong bao ; QD<giay> ; QB<20..100> = do sang ; QT<mask> = 4 nut chinh cua bang (7 nut)
    CTRL them: POP:<popup 0|1>   (moi 10 giay hoac khi doi)
  THONG BAO/CUOC GOI/TOC DO (v8.27, v8.28 them Waze HUD Link; v8.30 bo OSM: CFG LR/LM/LW, CTRL WZ:): CFG L<km/h> gioi han toc do (0 tat); NOTIF S|id,id = dong bo, K|app|ten = cuoc goi, KX = het
    CTRL them: NDEL:<id[,id]> / NCLR (xoa tren ESP32), CALLA / CALLD (nghe / tu choi)
  DESKTOP MODE (v8.37): app Windows NaviMusic Desktop noi BLE song song voi dien thoai (toi da 3 ket noi).
    CFG PC1 = ket noi nay la laptop => desktop mode (PC0 = laptop thoat). CFG FV = hoi phien ban (tra CTRL FWV:<so>). (AOD kieu 2); nhac/anh bia/loi/anh man cho chi nhan tu laptop, lenh nhac chi gui laptop.
    CFG DS<cpu>|<ram>|<pin -1 = khong co>|<sac 0/1> ; DK0/DK1 = man cho dong ho / anh. CTRL PC:1 / PC:0 bao dien thoai (laptop noi / ngat).
  NGU NHE (v8.23): CFG ZE0/1 bat/tat tu ngu, ZD<phut> ngu sau khi mat ket noi, ZI<phut> ngu khi khong cham (0 = tat), ZS ngu ngay, ZW thuc
    CTRL them: SLP:<0|1> ; VOLS:<+n|-n> = vuot len/xuong tren anh bia ; CFG V<0..100> = am luong (app bao lai de ve thanh)
  PIN (v8.21): CFG BE0/1 bat/tat, BC<cell>, BL<mV 0%>, BH<mV 100%>, BD<he so x1000>, BK<mV pin that> = hieu chuan
    CTRL them: BAT:<%>:<mV>:<hop le>:<he so x1000>:<mV chan ADC>:<cam USB 0|1>:<nguon 0 pin|1 USB|2 sac|3 day>:<noi may tinh 0|1>
*/

#define MAP_SOURCE     1      // 1 = anh tu dien thoai | 0 = the SD offline

// ---- Chi dung cho MAP_SOURCE 0 (the SD) ----
#define MAP_HEADING_UP 0      // 1 = ban do SD xoay theo huong di (chi khi toc do > 8 km/h)
#define VIEW_SCALE     1
#define TILE_DIR       "/tiles"
#define SD_MODE        2      // 2 = tu dong (SD_MMC roi SPI) | 1 = chi SD_MMC | 0 = chi SPI
#define SD_CS    10
#define SD_MOSI  11
#define SD_SCK   12
#define SD_MISO  13

// ---- Chan man hinh / cam ung ----
#define PIN_BL      1
#define PIN_BAT     5            // GPIO5 = chia ap pin cua bo (cong pin 1.25 2P): V_pin = V_adc x he so (mac dinh 1,87, hieu chuan duoc)
#define TOUCH_SDA   4
#define TOUCH_SCL   8
#define TOUCH_ADDR  0x3B
#define TOUCH_FLIP_X false
#define TOUCH_FLIP_Y false

// ---- UUID BLE ----
#define SVC_UUID      "7a5c0001-6d1e-4f3a-9b52-0c3d8e1f2a10"
#define GPS_UUID      "7a5c0002-6d1e-4f3a-9b52-0c3d8e1f2a10"
#define MEDIA_UUID    "7a5c0003-6d1e-4f3a-9b52-0c3d8e1f2a10"
#define CTRL_UUID     "7a5c0004-6d1e-4f3a-9b52-0c3d8e1f2a10"
#define IMG_UUID      "7a5c0005-6d1e-4f3a-9b52-0c3d8e1f2a10"
#define NAV_UUID      "7a5c0006-6d1e-4f3a-9b52-0c3d8e1f2a10"
#define NAVICON_UUID  "7a5c0007-6d1e-4f3a-9b52-0c3d8e1f2a10"
#define COVER_UUID    "7a5c0008-6d1e-4f3a-9b52-0c3d8e1f2a10"
#define CFG_UUID      "7a5c0009-6d1e-4f3a-9b52-0c3d8e1f2a10"
#define AOD_UUID      "7a5c000a-6d1e-4f3a-9b52-0c3d8e1f2a10"
#define NOTIF_UUID    "7a5c000b-6d1e-4f3a-9b52-0c3d8e1f2a10"
#define LYR_UUID      "7a5c000c-6d1e-4f3a-9b52-0c3d8e1f2a10"
#define OTA_UUID      "7a5c000d-6d1e-4f3a-9b52-0c3d8e1f2a10"
#define FW_VERSION    "8.43"                 // GitHub Release + app doc so nay (CTRL FWV:<so>) de biet co ban moi
// ===============================================================

#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <Wire.h>
#include <Preferences.h>
#include <JPEGDEC.h>
#include <NimBLEDevice.h>
#include <Update.h>                             // cap nhat firmware tu xa (OTA qua BLE)
#if __has_include("soc/usb_serial_jtag_reg.h")
#include "soc/usb_serial_jtag_reg.h"          // doc so khung SOF: biet cong USB-C dang noi MAY TINH (nap firmware)
#define HAVE_USJ_SOF 1
#endif
#if MAP_SOURCE == 0
  #include <FS.h>
  #include <SPI.h>
  #include <SD.h>
  #include <SD_MMC.h>
#endif

#define NAT_W 320                 // kich thuoc GOC cua panel (doc)
#define NAT_H 480
#define IMG_BUF_SIZE 98304

#define C_BG     0x0000
#define C_PANEL  0x18E3
#define C_BTN    0x39E7
#define C_TXT    0xFFFF
#define C_DIM    0xBDF7
#define C_OK     0x07E0
#define C_BAD    0xF800
#define C_ACC    0x1B7F
#define C_NODATA 0x2945
#define C_NAV    0x0328

// ------------- Kieu du lieu (dat o dau file de Arduino IDE tu sinh prototype khong loi) -------------
struct Gps {
  double lat = 0, lon = 0;
  float speed = 0, heading = 0;
  bool valid = false;
  uint32_t lastMs = 0;
};
struct Media {
  char title[100]   = "-";
  char artist[100]  = "-";
  char nTitle[100]  = "-";
  char nArtist[100] = "-";
  bool playing = false;
};
struct Nav {
  bool active = false;
  int code = 9;
  char text[100];
  char dist[64];                        // dong chu to (khoang cach, hoac ca cau "Head southeast toward ..." khi chua co khoang cach)
  char extra[72];
  uint32_t ms = 0;
};
struct ImgMeta {
  double lat = 0, lon = 0;
  int bearing = 0;
  int zoom = 0;
  float mpp = 1.0f;     // met / pixel cua anh
};
struct ImgRx {                       // trang thai nhan 1 anh JPEG qua BLE
  uint8_t *buf = nullptr;
  size_t cap = 0;
  bool active = false;
  uint8_t frame = 0;
  uint32_t total = 0, got = 0, sum = 0;
  ImgMeta meta;
  volatile bool ready = false;       // da nhan du + dung checksum, cho giai ma
  volatile bool clear = false;       // dien thoai yeu cau xoa anh
  char tag = 'M';                    // 'M' = ban do, 'C' = anh bia (dung trong tin ACK)
  volatile bool ackPending = false;  // can bao ket qua nhan anh cho dien thoai
  uint8_t ackFrame = 0;
  bool ackOk = false;
  uint32_t lastMs = 0;               // thoi diem nhan goi gan nhat (tu bo nhan dang do neu im lang)
};
enum { B_VOLD, B_PREV, B_PLAY, B_NEXT, B_VOLU, B_ZIN, B_ZOUT, B_MODE, B_ROT, B_RST, B_SYNC };
struct Btn { int16_t x, y, w, h; const char *label; uint8_t id; };
// ---- AOD (Always-On Display): moi khung hinh la 1 JPEG nam trong PSRAM ----
#define AOD_POOL_SIZE   (4 * 1024 * 1024)
#define AOD_MAX_FRAMES  64
struct AodFrame { uint32_t off, len; uint16_t delayMs; uint8_t item, orient; };   // orient: 0 = ngang (480x320), 1 = doc (320x480)
struct AodRx {
  bool active = false;
  uint8_t seq = 0, item = 0, orient = 0;
  uint16_t delayMs = 100;
  uint32_t total = 0, got = 0, sum = 0;
};

// ---- THONG BAO ----
#define NOTIF_MAX    12
#define NICON_SLOTS  10
#define NBG          0x1904       // nen 1 thong bao (app ve icon tren nen nay: RGB 24,32,32)
#define PBG          0x0841       // nen bang thong bao
struct Notif {
  uint16_t id, key;
  uint32_t t;                     // gio dia phuong (giay) luc nhan, 0 = chua dong bo gio
  uint32_t reqAt;                 // lan cuoi xin icon
  bool fresh;                     // chua doc (tinh vao so tren thanh tren cung)
  char app[14], title[44], text[132];
};
struct IconSlot { uint16_t key; bool valid; uint32_t use; };
struct Pop { bool on; uint8_t kind; uint16_t key; uint32_t until; char title[44]; char text[132]; };   // popup: kind 0 = thong bao app, 1 = pin

Arduino_DataBus *bus = new Arduino_ESP32QSPI(45 /*CS*/, 47 /*SCK*/, 21 /*D0*/, 48 /*D1*/, 40 /*D2*/, 39 /*D3*/);
Arduino_GFX *panel = new Arduino_AXS15231B(bus, GFX_NOT_DEFINED /*RST*/, 0 /*rotation*/, false /*IPS*/, NAT_W, NAT_H);
Arduino_Canvas *gfx = new Arduino_Canvas(NAT_W, NAT_H, panel);

JPEGDEC jpeg;
Preferences prefs;

portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
Gps gps;
Media media;
Nav nav;
uint8_t navIcon[200];
bool navIconValid = false;
volatile bool dirty = true;
volatile bool bleConnected = false;
NimBLECharacteristic *ctrlChar = nullptr;
int wantZoom = 16;               // chi dung cho che do SD

// ---- Huong man hinh (logic) ----
int SW = NAT_W, SH = NAT_H;      // kich thuoc LOGIC hien tai (doi khi xoay)
uint8_t rot = 0;                 // 0..3
bool land = false;               // true khi xoay ngang (rot le)
volatile int pendingRot = -1;    // yeu cau xoay tu cam ung / dien thoai (xu ly trong loop)
volatile bool rotDirty = true;   // can bao huong cho dien thoai

// ---- Ket noi BLE ----
NimBLEServer *bleServer = nullptr;
volatile int connCount = 0;       // so ket noi dang song (app tat/bat nhanh co the de lai ket noi "ma")
char uName[20] = "";            // ten hien thi (dat trong app, luu NVS)
char uF1[12] = "BAN DO";         // ten rieng cua tinh nang 1
char uF2[12] = "NHAC";           // ten rieng cua tinh nang 2
volatile bool namesDirty = false;
volatile int pendingIntro = 0;    // >0: ms hien intro thu (lenh I tu app)
uint32_t flashUntil = 0; int flashDir = 0;   // hieu ung khi vuot: 1 = NEXT, -1 = PREV, 2 = phat/tam dung (khai bao som: handleTouch dung)
// Mot lan cham (dat tay -> nha tay) do LUONG CAM UNG ghi lai voi moc thoi gian that (khong phu thuoc viec ve man hinh)
struct Stroke { uint32_t t0, t1; int16_t x0, y0, x1, y1, maxd; };
volatile uint32_t strokeCut = 0;               // bo cac lan cham bat dau truoc moc nay (da dung cho popup / bang thong bao / AOD)
uint32_t volFlashUntil = 0; int volDir = 0, volPct = -1;   // hieu ung am luong khi vuot len/xuong (volPct do app bao lai)
// ---- NGU NHE: tat den nen, ha CPU 80 MHz, quang ba BLE thua; thuc khi cham man hinh hoac dien thoai noi lai ----
bool sleepOn = false, sleepEn = true, sleepAuto = false;
uint8_t sleepDiscMin = 3, sleepIdleMin = 0;     // ngu sau X phut mat ket noi / Y phut khong cham (0 = khong dung)
volatile bool sleepReq = false, wakeReq = false, sleepDirty = true;
uint32_t lastConnMs = 0;
volatile int pendingReset = 0;    // 1 = reset ket noi (nhe), 2 = khoi dong lai ESP32

// ---- Nhan anh tu dien thoai (ban do + anh bia) ----
ImgRx mapRx, coverRx;
uint16_t *mapFrame = nullptr;     // anh ban do da giai ma (toi da 153600 diem anh: 320x480 hoac 480x320)
uint16_t *coverFrame = nullptr;   // anh bia da giai ma (toi da 320x320)
int mapW = 0, mapH = 0, coverW = 0, coverH = 0;
bool haveFrame = false, decodeFail = false, haveCover = false;
ImgMeta frameMeta;
uint32_t frameMs = 0;
uint8_t uiMode = 0;               // 0 = AUTO, 1 = MAP, 2 = NHAC
bool mapEnabled = true;           // dien thoai bao co dung ban do khong (CFG)
bool routeOn = false;             // dien thoai da chon diem den => AUTO se hien ban do de xem duong di
bool viewMap = false;             // man hinh dang hien: ban do (true) hay nhac (false)
volatile bool viewDirty = true;   // can bao man hinh dang hien cho dien thoai

// ---- AOD ----
uint8_t *aodPool = nullptr;
uint32_t aodPoolSize = 0;         // kich thuoc pool that su cap phat duoc (thu 5/4/3/2 MB)
int aodLastSeq = -1;              // seq khung vua nhan dung: gui lai cung seq (do ACK tre) thi khong luu trung
volatile bool pendingAodFree = false;
AodFrame aodF[AOD_MAX_FRAMES];
volatile int aodN = 0;            // so khung hinh da luu
uint32_t aodUsed = 0;
AodRx aodRx;
volatile bool aodAckPend = false; volatile uint8_t aodAckSeq = 0; volatile bool aodAckOk = false;
bool aodActive = false;           // dang o man hinh AOD
volatile int pendingAod = -1;     // 1 = vao AOD, 0 = thoat (tu app / widget)
uint32_t aodIdleSec = 0;          // 0 = tat tu dong; >0 = vao AOD sau so giay khong cham
uint32_t aodMusicSec = 120;      // vao AOD sau so giay khi CHI nghe nhac (0 = tat)
uint32_t aodSwitchSec = 30;       // thoi gian tu chuyen giua cac anh/gif
bool aodRandom = true;
uint8_t aodMode = 0;              // 0 = anh/gif, 1 = dong ho, 2 = che do Ban (anh + dong ho + thoi tiet + nhac)
volatile bool aodSaveDirty = false;
volatile bool aodNeedDraw = true;
volatile bool aodItemDirty = true;
int aodCur = 0, aodFirst = 0, aodCnt = 0, aodFi = 0;
uint32_t aodFrameAt = 0, aodItemAt = 0, aodTouchLock = 0, lastTouchMs = 0;
volatile bool aodTimeOk = false; volatile int64_t aodBase = 0; volatile uint32_t aodBaseMs = 0;
// ---- CHE DO BAN: app bat khi ESP32 cam USB-C o Wi-Fi nha; nen = anh AOD (co "anh trong ngay"), them dong ho / thoi tiet / AQI / bai dang phat ----
volatile bool deskReq = false, deskOffReq = false;
bool deskOn = false; uint8_t deskPrevMode = 0;
// ---- DESKTOP MODE (app Windows NaviMusic Desktop noi qua BLE) ----
// App Windows gui CFG "PC1" ngay khi noi => ket noi do la laptop: bat desktop mode, nhac / anh bia / loi / anh man cho lay tu laptop.
// Dien thoai van noi song song (cuoc goi, thong bao, ban do). Laptop ngat => ve che do thuong.
volatile uint16_t pcConn = 0xFFFF;               // ket noi cua laptop (0xFFFF = khong co)
volatile int pcCpu = -1, pcRam = -1, pcBat = -1; volatile bool pcChg = false;   // CFG DS<cpu>|<ram>|<pin>|<sac>
volatile uint8_t deskKind = 1;                   // CFG DK0 = man cho dong ho, DK1 = anh (anh nen Windows / anh tu chon)
volatile uint16_t kickConn = 0xFFFF; volatile uint32_t kickAt = 0, helloAt = 0;   // helloAt: 2 s sau ket noi gui FWV + PC:x   // ket noi moi: sau 4 s neu khong phai laptop => ngat cac ket noi cu (ket noi "ma")
static inline bool fromMusicSrc(uint16_t h) { return pcConn == 0xFFFF || h == pcConn; }
volatile bool aodStateDirty = true;

// ---- THONG BAO: danh sach + icon app ----
Notif notifs[NOTIF_MAX];
int notifN = 0;
int notifUnread = 0;                         // = so thong bao fresh (tinh lai moi khi danh sach doi)
// Vuot xoa muot: muc dang keo theo ngon tay + truot ra khi tha
int shDragRow = -1, shDragX = 0, shAnimDir = 0, shAnimFrom = 0;
uint32_t shAnimAt = 0; uint16_t shAnimId = 0, shAnimKey = 0; bool shAnimGroup = false;
volatile bool shFrame = false;               // chi ve lai bang thong bao (nhanh, khong ve ca man hinh)
int popDragX = 0, popAnimDir = 0, popAnimFrom = 0; uint32_t popAnimAt = 0;
uint32_t fastUntil = 0;                      // tam thoi ve nhanh (30 ms) khi dang keo popup
// Cuoc goi den (dien thoai / Zalo / Messenger...): the nho + 2 nut Nghe / Tu choi
bool callOn = false; uint32_t callAt = 0; char callApp[16] = "", callName[44] = "";
// Canh bao toc do: app gui gioi han (km/h) theo loai xe; 0 = tat
int spdLimit = 0; bool spdOver = false;
// Gioi han theo duong: Waze HUD Link (HLP/1 qua BLE) > Waze Mod lien ket app (CFG LW) > muc co dinh
bool limRoad = true, limCapMoto = false;     // CFG LR0/1 = dung gioi han theo duong; LM0/1 = xe may: khong vuot muc co dinh
// HUD canh bao (Waze): cot ben phai ban do, duoi nut zoom. CFG LH<mask> chon muc hien:
//  1 bien gioi han | 2 camera | 4 canh sat | 8 su co / nguy hiem | 16 bien bao | 32 vung cam vuot
uint8_t hudMask = 63;
// "Nghe gan day" (man nhac): app gui tung hang RR<i>|<n>|<ten>|<ca si>|<app>; ESP32 xin bang CTRL RECENT:<n>, phat bang RPLAY:<i>
struct RecSong { char t[40]; char a[32]; char app[16]; };
RecSong rec[4]; volatile int recN = -1;      // -1 = chua tai / dang tai
bool recOpen = false; uint32_t recAskAt = 0;
#define REC_PX 40                            // bang "Gan day" (doc): ~1/2 ban cu, giua anh bia, chua cho cham ra ngoai de dong
#define REC_PY 116
#define REC_PW 240
#define REC_PH 144
#define REC_RH 28                            // chieu cao 1 hang
#define REC_ROW_Y(i) (REC_PY + 22 + (i) * (REC_RH + 2))
#define REC_LX 296
#define REC_LW 136
#define REC_LROW_Y(i) (130 + (i) * 29)
struct HAlert { int16_t k; int16_t v; int32_t d; };
HAlert hal[3]; volatile int halN = 0; volatile uint32_t halAt = 0;        // tu app (Waze Mod lien ket app), CFG WA
volatile int halAvg = 0, halAvgL = 0;
volatile int wzAlr = 0, wzAlrD = -1, wzAlrV = 0, wzAvg = 0, wzAvgL = 0;   // tu HUD Link (HLP)
volatile int appWzLim = 0;                   // CFG LW<km/h>: app doc tu Waze Mod (lien ket app, AIDL); 0 = khong co
volatile int wzLim = 0, wzSpd = -1; volatile uint32_t wzAt = 0;   // tu Waze (HLP "s")
volatile uint16_t hlpConn = BLE_HS_CONN_HANDLE_NONE;   // ket noi dang bat notify HLP
int effLimit = 0; char effSrc = 'F';         // gioi han dang dung + nguon: W Waze, F co dinh
uint16_t *iconPx = nullptr;                 // NICON_SLOTS * 1024 diem anh (PSRAM)
IconSlot iconMeta[NICON_SLOTS];
int iconRxSlot = -1;
char nq[4][400];                            // hang doi tin nhan nhan tu BLE (callback ghi, loop xu ly)
volatile int nqHead = 0, nqTail = 0;
static uint8_t nrx[400]; static int nrxLen = 0;
bool shadeOpen = false;                     // bang thong bao dang keo xuong
bool shadeArm = false;                      // true sau khi tha tay lan dau (de khong bam nham ngay luc mo)
int shadeScroll = 0;
uint8_t tileMask = 99;                      // 4 nut chinh o trang 1 cua bang (bit i = nut i; mac dinh: BLE, GPS, AOD, chuong popup)
int shadePage = 0;                          // 0 = 4 nut chinh, 1 = nut con lai (vuot trai/phai)
int shadeExpKey = -1;                       // app dang mo rong nhom thong bao (hien 3 tin moi nhat)

// ---- POPUP / DO SANG ----
bool popOn = true; uint16_t popSec = 30;        // popup thong bao: bat/tat, thoi gian hien (giay)
// ---- PIN (v8.21) ----
bool batEn = true;                              // dung mach doc pin cua bo (GPIO5)
uint8_t batCells = 1;                           // so cell noi tiep (1S..4S)
uint16_t batEmptyMv = 3300, batFullMv = 4150;   // dien ap MOI CELL coi la 0% / 100%
uint16_t batDivX1000 = 1870;                    // he so chia ap x1000 (mac dinh 1,87: ADC 2245 mV khi pin day 4,2 V; hieu chuan duoc trong app)
int batPinMv = 0, batMv = 0, batPct = -1;       // mV o chan ADC, mV pin (da loc), % (-1 = chua biet)
bool batValid = false, batFilterReset = true;
bool batCharging = false;                       // dang cam USB-C khi co pin (dang sac hoac da day)
uint8_t batSrc = 0;                             // NGUON: 0 = chi pin, 1 = chi USB-C (khong thay pin), 2 = USB-C + pin dang sac, 3 = USB-C + pin day
bool usbHost = false;                           // USB-C dang noi may tinh (thay khung SOF) - sac/cuc sac thuong khong co tin hieu nay
volatile bool batDirty = true;
volatile int pendingBatCal = 0;                 // >0: hieu chuan he so chia theo mV pin that
bool langEn = false;                          // ngon ngu giao dien ESP32 (theo app): false = Viet, true = English
struct TrEntry { const char *vi, *en; };
static const TrEntry TR_TAB[] = {
  {"XOAY", "ROTATE"},
  {"SYNC", "SYNC"},
  {"NHAC", "MUSIC"},
  {"BAN DO", "MAP"},
  {"ANH", "IMG"},
  {"GIO", "CLOCK"},
  {"THOAT", "EXIT"},
  {"XOA", "CLEAR"},
  {"Khong co thong bao", "No notifications"},
  {"Chua co anh bia - bam SYNC", "No cover - tap SYNC"},
  {"Mo app NaviMusic Bridge", "Open NaviMusic Bridge app"},
  {"Chua co anh bia", "No cover art"},
  {"Chua ket noi dien thoai", "Phone not connected"},
  {"Mo app NaviMusic Bridge > BAT DAU", "Open NaviMusic Bridge > START"},
  {"Loi giai ma anh JPEG", "JPEG decode error"},
  {"Cho GPS tu dien thoai...", "Waiting for phone GPS..."},
  {"Dang doi anh ban do", "Waiting for map image"},
  {"cho huong man hinh moi...", "for new orientation..."},
  {"Dang nhan anh ban do...", "Receiving map image..."},
  {"Khong doc duoc the SD", "Cannot read SD card"},
  {"Format FAT32, cam lai the cho chat", "Format FAT32, reseat the card"},
  {"The SD chua co ban do", "SD card has no map"},
  {"Can thu muc /tiles/z/x/y.jpg", "Needs folder /tiles/z/x/y.jpg"},
  {"Ngoai vung ban do da nap", "Outside loaded map area"},
  {"Chua dong bo gio", "Clock not synced"},
  {"Anh AOD loi", "AOD image error"},
  {"Chua co anh AOD", "No AOD image"},
  {"Them anh/GIF trong app", "Add images/GIFs in the app"},
  {"Xin chao,", "Hello,"},
  {"Xin chao!", "Hello!"},
  {"Dang ket noi lai...", "Reconnecting..."},
  {"Dang khoi dong...", "Starting..."},
  {"Xem thu intro", "Intro preview"},
  {"Dang khoi dong lai...", "Restarting..."},
  {"Thu SD_MMC va SPI deu loi", "SD_MMC and SPI both failed"},
  {"Cuoc goi den", "Incoming call"},
  {"Nghe", "Answer"},
  {"Tu choi", "Decline"},
  {"Troi quang", "Clear"},
  {"It may", "Partly cloudy"},
  {"Nhieu may", "Cloudy"},
  {"Suong mu", "Fog"},
  {"Mua", "Rain"},
  {"Tuyet", "Snow"},
  {"Mua rao", "Showers"},
  {"Dong", "Storm"},
};
static const char *T(const char *vi) {
  if (!langEn || !vi) return vi;
  for (size_t i = 0; i < sizeof(TR_TAB) / sizeof(TR_TAB[0]); i++) if (!strcmp(vi, TR_TAB[i].vi)) return TR_TAB[i].en;
  return vi;
}

uint8_t brightPct = 100;                        // do sang man hinh binh thuong (20..100)
volatile bool popDirty = true, cfgSaveDirty = false;
Pop pop; bool popMq = false;
bool shadeMq = false;                       // co dong chu dai dang chay trong bang

// ============================ TIEN ICH ============================
static void cleanCopy(char *dst, size_t n, const std::string &s, bool dash) {   // khong dung tham so mac dinh: bo chuyen .ino cua PlatformIO sinh prototype trung gia tri mac dinh => loi
  size_t j = 0;
  for (unsigned char c : s) {
    if (c >= 32 && c < 127 && j < n - 1) dst[j++] = (char)c;
  }
  dst[j] = 0;
  if (!j && dash) { dst[0] = '-'; dst[1] = 0; }
}
static inline uint32_t le32(const uint8_t *p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static inline uint16_t le16(const uint8_t *p) { return (uint16_t)p[0] | ((uint16_t)p[1] << 8); }

// ============================ BLE ============================
// Bo trang thai nhan anh dang do (dung khi vao phien ket noi moi / reset)
void resetRxState() {
  mapRx.active = false;   mapRx.ready = false;   mapRx.clear = false;   mapRx.ackPending = false;
  coverRx.active = false; coverRx.ready = false; coverRx.clear = false; coverRx.ackPending = false;
}

static void lyrClear(uint8_t song);

// =====================================================================
//   CAP NHAT FIRMWARE QUA BLE (OTA): app gui file firmware.bin tu GitHub Release
// =====================================================================
// Goi tren OTA_UUID:
//   0x01 | size u32 LE | md5 (32 ky tu hex)  => bat dau (ghi vao vung OTA con trong, mat dien giua chung van chay ban cu)
//   0x02 | offset u32 LE | du lieu           => chi nhan dung offset dang cho (app gui lai tu offset da xac nhan)
//   0x04                                      => huy
// ESP32 bao qua CTRL: OTA:R (san sang), OTA:A:<da ghi> (moi ~8 KB), OTA:OK (ghi xong, khoi dong lai), OTA:E:<loi>
void exitSleep();                                   // khai bao truoc (dinh nghia o duoi)
#define OTA_RING (64 * 1024)
static uint8_t *otaRing = nullptr;
static volatile uint32_t otaHead = 0, otaTail = 0;     // vong dem PSRAM: callback BLE ghi vao, loop ghi xuong flash
static volatile uint32_t otaRxOff = 0;                  // offset ke tiep app phai gui
static volatile bool otaBeginReq = false, otaAbortReq = false;
static volatile uint32_t otaSize = 0;
static char otaMd5[33];
bool otaOn = false;
static uint32_t otaWritten = 0, otaAckAt = 0, otaLastMs = 0, otaDrawAt = 0;

class OtaCB : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *c, NimBLEConnInfo &info) override {
    std::string v = c->getValue();
    const uint8_t *d = (const uint8_t *)v.data();
    size_t n = v.size();
    if (n < 1) return;
    if (d[0] == 0x01 && n >= 5) {
      if (otaBeginReq || otaOn) return;
      otaSize = le32(d + 1);
      memset(otaMd5, 0, sizeof(otaMd5));
      if (n >= 37) memcpy(otaMd5, d + 5, 32);
      otaHead = otaTail = 0; otaRxOff = 0;
      otaBeginReq = true;
    } else if (d[0] == 0x02 && n > 5 && otaOn && otaRing) {
      uint32_t off = le32(d + 1);
      if (off != otaRxOff) return;                       // trung lap / sai thu tu: bo qua
      size_t k = n - 5;
      uint32_t used = otaHead - otaTail;
      if (used + k > OTA_RING) return;                   // day: bo, app se gui lai tu offset da xac nhan
      for (size_t i = 0; i < k; i++) otaRing[(otaHead + i) % OTA_RING] = d[5 + i];
      otaHead += k; otaRxOff += k;
    } else if (d[0] == 0x04) {
      otaAbortReq = true;
    }
  }
};

static void otaDraw(const char *msg, uint16_t col) {
  gfx->fillScreen(C_BG);
  txtCenter(langEn ? "Updating firmware" : "Dang cap nhat firmware", SW / 2, SH / 2 - 60, 2, C_TXT);
  int bw = SW - 60, bx = 30, by = SH / 2 - 12;
  gfx->drawRoundRect(bx, by, bw, 24, 6, C_DIM);
  int fw = otaSize ? (int)((uint64_t)(bw - 4) * otaWritten / otaSize) : 0;
  if (fw > 0) gfx->fillRoundRect(bx + 2, by + 2, fw, 20, 4, C_ACC);
  char b[48]; snprintf(b, sizeof(b), "%u%%  (%u / %u KB)", otaSize ? (unsigned)((uint64_t)100 * otaWritten / otaSize) : 0,
                        (unsigned)(otaWritten / 1024), (unsigned)(otaSize / 1024));
  txtCenter(b, SW / 2, by + 36, 1, C_TXT);
  txtCenter(msg, SW / 2, by + 56, 1, col);
  txtCenter(langEn ? "Keep the phone close. Do not unplug." : "Giu dien thoai gan, dung rut nguon.", SW / 2, SH - 40, 1, C_DIM);
  gfx->flush();
}

static void otaFail(const char *why) {
  char b[64]; snprintf(b, sizeof(b), "OTA:E:%s", why); sendCmd(b);
  if (Update.isRunning()) Update.abort();
  otaDraw(why, C_BAD); delay(1500);
  otaOn = false; otaBeginReq = false; otaAbortReq = false;
  viewDirty = true; rotDirty = true; dirty = true;
}

// Goi dau moi vong loop. Tra true khi dang cap nhat (loop bo qua phan con lai).
bool otaPoll() {
  if (otaBeginReq && !otaOn) {
    otaBeginReq = false;
    if (sleepOn) exitSleep();
    if (!otaRing) otaRing = (uint8_t *)ps_malloc(OTA_RING);
    if (!otaRing) { otaFail("no memory"); return false; }
    if (otaSize == 0 || !Update.begin(otaSize, U_FLASH)) { otaFail(Update.errorString()); return false; }
    if (otaMd5[0] && !Update.setMD5(otaMd5)) { otaFail("bad md5"); return false; }
    otaOn = true; otaWritten = 0; otaAckAt = 0; otaLastMs = millis(); otaDrawAt = 0;
    otaDraw(langEn ? "Receiving..." : "Dang nhan...", C_DIM);
    sendCmd("OTA:R");
  }
  if (!otaOn) return false;
  if (otaAbortReq) { otaFail("cancelled"); return false; }
  if (!bleConnected) { otaFail("disconnected"); return false; }
  static uint8_t chunk[4096];
  uint32_t avail = otaHead - otaTail;
  if (avail) {
    uint32_t k = avail > sizeof(chunk) ? sizeof(chunk) : avail;
    for (uint32_t i = 0; i < k; i++) chunk[i] = otaRing[(otaTail + i) % OTA_RING];
    if (Update.write(chunk, k) != k) { otaFail(Update.errorString()); return false; }
    otaTail += k; otaWritten += k; otaLastMs = millis();
  }
  if (otaWritten - otaAckAt >= 8192 || (otaWritten != otaAckAt && otaHead == otaTail)) {
    otaAckAt = otaWritten;
    char b[24]; snprintf(b, sizeof(b), "OTA:A:%u", (unsigned)otaWritten); sendCmd(b);
  }
  if (millis() - otaDrawAt > 400) { otaDrawAt = millis(); otaDraw(langEn ? "Receiving..." : "Dang nhan...", C_DIM); }
  if (otaWritten >= otaSize) {
    if (!Update.end(true)) { otaFail(Update.errorString()); return false; }
    sendCmd("OTA:OK");
    otaDraw(langEn ? "Done, restarting..." : "Xong, dang khoi dong lai...", 0x07E0);
    delay(1200);
    ESP.restart();
  }
  if (millis() - otaLastMs > 30000) { otaFail("timeout"); return false; }
  return true;
}

class ServerCB : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer *s, NimBLEConnInfo &info) override {
    connCount = connCount + 1;
    bleConnected = true;
    resetRxState();
    // Ket noi moi: cho 4 s xem co phai laptop (CFG PC1) khong; neu la dien thoai => loop ngat cac ket noi cu (tru laptop)
    kickConn = info.getConnHandle(); kickAt = millis(); helloAt = millis() | 1;
    NimBLEDevice::startAdvertising();          // tiep tuc quang ba de ket noi lai duoc ngay
    viewDirty = true; rotDirty = true; dirty = true;
    wakeReq = true; sleepDirty = true;         // dien thoai noi lai => thuc day
  }
  void onDisconnect(NimBLEServer *s, NimBLEConnInfo &info, int reason) override {
    if (connCount > 0) connCount = connCount - 1;
    bleConnected = (connCount > 0);            // truoc day: dat false ngay ca khi ket noi moi van song => ESP32 ngung bao ACK/man hinh
    if (info.getConnHandle() == hlpConn) hlpConn = BLE_HS_CONN_HANDLE_NONE;
    if (info.getConnHandle() == pcConn) { pcConn = 0xFFFF; deskOffReq = true; }       // laptop ngat => thoat desktop mode
    if (!bleConnected) { resetRxState(); lyrClear(0); appWzLim = 0; }
    dirty = true;
    NimBLEDevice::startAdvertising();
  }
};

class GpsCB : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *c, NimBLEConnInfo &info) override {
    std::string v = c->getValue();
    double lat, lon; float sp = 0, hd = 0;
    int n = sscanf(v.c_str(), "%lf,%lf,%f,%f", &lat, &lon, &sp, &hd);
    if (n >= 2 && lat >= -90 && lat <= 90 && lon >= -180 && lon <= 180) {
      portENTER_CRITICAL(&mux);
      gps.lat = lat; gps.lon = lon;
      gps.speed = (n >= 3) ? sp : 0;
      gps.heading = (n >= 4) ? hd : gps.heading;
      gps.valid = true; gps.lastMs = millis();
      portEXIT_CRITICAL(&mux);
      dirty = true;
    }
  }
};

class MediaCB : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *c, NimBLEConnInfo &info) override {
    if (!fromMusicSrc(info.getConnHandle())) return;          // desktop mode: bo qua nhac cua dien thoai
    std::string v = c->getValue();
    std::string f[5];
    int k = 0;
    for (char ch : v) {
      if (ch == '|') { if (++k >= 5) break; }
      else f[k] += ch;
    }
    Media m;
    cleanCopy(m.title, sizeof(m.title), f[0], true);
    cleanCopy(m.artist, sizeof(m.artist), f[1], true);
    cleanCopy(m.nTitle, sizeof(m.nTitle), f[2], true);
    cleanCopy(m.nArtist, sizeof(m.nArtist), f[3], true);
    m.playing = (f[4] == "1");
    portENTER_CRITICAL(&mux);
    media = m;
    portEXIT_CRITICAL(&mux);
    dirty = true;
  }
};

class NavCB : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *c, NimBLEConnInfo &info) override {
    std::string v = c->getValue();
    if (v.compare(0, 3, "END") == 0) {
      portENTER_CRITICAL(&mux);
      nav.active = false; navIconValid = false;
      portEXIT_CRITICAL(&mux);
      dirty = true;
      return;
    }
    std::string f[4];
    int k = 0;
    for (char ch : v) {
      if (ch == '|') { if (++k >= 4) break; }
      else f[k] += ch;
    }
    Nav n;
    n.active = true; n.ms = millis();
    n.code = atoi(f[0].c_str());
    cleanCopy(n.text,  sizeof(n.text),  f[1], false);
    cleanCopy(n.dist,  sizeof(n.dist),  f[2], false);
    cleanCopy(n.extra, sizeof(n.extra), f[3], false);
    portENTER_CRITICAL(&mux);
    nav = n;
    portEXIT_CRITICAL(&mux);
    dirty = true;
  }
};

class NavIconCB : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *c, NimBLEConnInfo &info) override {
    std::string v = c->getValue();
    portENTER_CRITICAL(&mux);
    if (v.size() == 200) { memcpy(navIcon, v.data(), 200); navIconValid = true; }
    else navIconValid = false;
    portEXIT_CRITICAL(&mux);
    dirty = true;
  }
};

// Nhan anh JPEG: goi 0x01 = header(25B), goi 0x02 = du lieu [0x02][frameId][offset u32][payload]
// Header co total = 0 nghia la "xoa anh".
class ImgCB : public NimBLECharacteristicCallbacks {
  ImgRx *r;
 public:
  explicit ImgCB(ImgRx *x) : r(x) {}
  void onWrite(NimBLECharacteristic *c, NimBLEConnInfo &info) override {
    if (r == &coverRx && !fromMusicSrc(info.getConnHandle())) return;   // anh bia: chi nhan tu nguon nhac dang dung
    std::string v = c->getValue();
    const uint8_t *d = (const uint8_t *)v.data();
    size_t n = v.size();
    if (n < 2) return;
    r->lastMs = millis();

    if (d[0] == 0x01 && n >= 25) {
      uint32_t total = le32(d + 2);
      if (total == 0) { r->active = false; r->clear = true; dirty = true; return; }
      if (!r->buf || r->ready) return;              // chua cap phat hoac dang cho giai ma anh truoc
      if (total > r->cap) { r->active = false; return; }
      r->frame = d[1]; r->total = total; r->sum = le32(d + 6);
      r->meta.lat = (double)(int32_t)le32(d + 10) / 1e7;
      r->meta.lon = (double)(int32_t)le32(d + 14) / 1e7;
      r->meta.bearing = (int16_t)le16(d + 18);
      r->meta.zoom = d[20];
      memcpy(&r->meta.mpp, d + 21, 4);
      r->got = 0;
      r->active = true;
    } else if (d[0] == 0x02 && n > 6 && r->active && d[1] == r->frame && r->buf) {
      uint32_t off = le32(d + 2);
      size_t len = n - 6;
      if (off + len <= r->total) {
        memcpy(r->buf + off, d + 6, len);
        r->got += len;
        if (r->got >= r->total) {
          uint32_t s = 0;
          for (uint32_t i = 0; i < r->total; i++) s += r->buf[i];
          r->active = false;
          r->ackFrame = r->frame;
          r->ackOk = (s == r->sum);
          r->ackPending = true;                      // loop() gui "ACK:<M|C>:<frame>:<1|0>" cho dien thoai
          if (r->ackOk) r->ready = true;             // vong lap chinh se giai ma
          dirty = true;
        }
      }
    }
  }
};

// Nhan khung hinh AOD: 0x20 = header [0x20][seq][item][orient][delay u16][total u32][sum u32],
// 0x21 = du lieu [0x21][seq][offset u32][payload], 0x22 = xoa toan bo AOD.
class AodCB : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *c, NimBLEConnInfo &info) override {
    if (!fromMusicSrc(info.getConnHandle())) return;          // desktop mode: anh man cho do laptop gui
    std::string v = c->getValue();
    const uint8_t *d = (const uint8_t *)v.data();
    size_t n = v.size();
    if (n < 1 || !aodPool) return;
    if (d[0] == 0x22) { aodN = 0; aodUsed = 0; aodRx.active = false; aodLastSeq = -1; aodItemDirty = true; aodNeedDraw = true; return; }
    if (d[0] == 0x20 && n >= 15) {
      uint32_t total = le32(d + 6);
      aodRx.seq = d[1]; aodRx.item = d[2]; aodRx.orient = d[3] ? 1 : 0;
      aodRx.delayMs = le16(d + 4);
      aodRx.total = total; aodRx.sum = le32(d + 10); aodRx.got = 0;
      if ((int)aodRx.seq == aodLastSeq) {                                  // ban gui lai cua khung da luu (ACK bi tre): chi xac nhan lai
        aodRx.active = false; aodAckSeq = aodRx.seq; aodAckOk = true; aodAckPend = true; return;
      }
      aodRx.active = (total > 0 && aodN < AOD_MAX_FRAMES && aodUsed + total <= aodPoolSize);
      if (!aodRx.active) { aodAckSeq = aodRx.seq; aodAckOk = false; aodAckPend = true; }   // day bo nho / qua nhieu khung: bao loi
    } else if (d[0] == 0x21 && n > 6 && aodRx.active && d[1] == aodRx.seq) {
      uint32_t off = le32(d + 2);
      size_t len = n - 6;
      if (off + len <= aodRx.total) {
        memcpy(aodPool + aodUsed + off, d + 6, len);
        aodRx.got += len;
        if (aodRx.got >= aodRx.total) {
          uint32_t s = 0;
          const uint8_t *p = aodPool + aodUsed;
          for (uint32_t i = 0; i < aodRx.total; i++) s += p[i];
          aodRx.active = false;
          bool ok = (s == aodRx.sum);
          if (ok) {
            AodFrame &f = aodF[aodN];
            f.off = aodUsed; f.len = aodRx.total; f.delayMs = aodRx.delayMs; f.item = aodRx.item; f.orient = aodRx.orient;
            aodUsed += aodRx.total;
            aodLastSeq = aodRx.seq;
            aodN = aodN + 1;
            aodItemDirty = true; aodNeedDraw = true;
          }
          aodAckSeq = aodRx.seq; aodAckOk = ok; aodAckPend = true;
        }
      }
    }
  }
};

// Tu dong sinh boi genfont2.py - DejaVu Sans 12px (thuong + dam), alpha 2 bit (Latin + tieng Viet day du)
struct LyGlyph { uint16_t cp; uint8_t adv, w, h; int8_t bx, by; uint16_t off; };
#define LYF_ASC 16
#define LYF_N 421
static const LyGlyph LYF_G[LYF_N] PROGMEM = {
{0x0020,5,0,0,0,0,0},{0x0021,7,3,12,2,12,0},{0x0022,8,6,5,1,12,9},{0x0023,14,12,11,1,11,17},{0x0024,11,9,16,1,13,50},{0x0025,16,16,12,0,12,86},{0x0026,13,12,12,1,12,134},{0x0027,5,3,5,1,12,170},{0x0028,7,5,15,1,13,174},{0x0029,7,5,15,1,13,193},{0x002A,8,8,8,0,12,212},{0x002B,14,12,12,1,12,228},{0x002C,5,3,4,1,2,264},{0x002D,6,6,2,0,6,267},{0x002E,5,3,2,1,2,270},{0x002F,6,6,14,0,12,272},{0x0030,11,9,12,1,12,293},{0x0031,11,9,12,1,12,320},{0x0032,11,9,12,1,12,347},{0x0033,11,9,12,1,12,374},{0x0034,11,10,12,0,12,401},{0x0035,11,9,12,1,12,431},{0x0036,11,9,12,1,12,458},{0x0037,11,9,12,1,12,485},{0x0038,11,9,12,1,12,512},{0x0039,11,9,12,1,12,539},{0x003A,6,2,9,2,9,566},{0x003B,6,3,11,1,9,571},{0x003C,14,12,9,1,10,580},{0x003D,14,12,6,1,8,607},{0x003E,14,12,9,1,10,625},{0x003F,9,7,12,1,12,652},{0x0040,17,15,15,1,12,673},{0x0041,12,12,12,0,12,730},{0x0042,12,10,12,1,12,766},{0x0043,12,11,12,0,12,796},{0x0044,13,12,12,1,12,829},{0x0045,11,9,12,1,12,865},{0x0046,10,8,12,1,12,892},{0x0047,13,12,12,0,12,916},{0x0048,13,11,12,1,12,952},{0x0049,5,3,12,1,12,985},{0x004A,5,5,15,-1,12,994},{0x004B,11,11,12,1,12,1013},{0x004C,9,9,12,1,12,1046},{0x004D,15,12,12,1,12,1073},{0x004E,13,11,12,1,12,1109},{0x004F,13,13,12,0,12,1142},{0x0050,10,9,12,1,12,1181},{0x0051,13,13,14,0,12,1208},{0x0052,12,11,12,1,12,1254},{0x0053,11,9,12,1,12,1287},{0x0054,10,12,12,-1,12,1314},{0x0055,12,10,12,1,12,1350},{0x0056,12,12,12,0,12,1380},{0x0057,17,17,12,0,12,1416},{0x0058,12,12,12,0,12,1467},{0x0059,10,11,12,0,12,1503},{0x005A,12,11,12,0,12,1536},{0x005B,7,4,15,1,13,1569},{0x005C,6,6,14,0,12,1584},{0x005D,7,5,15,1,13,1605},{0x005E,14,12,5,1,12,1624},{0x005F,8,10,1,-1,-3,1639},{0x0060,8,5,3,1,14,1642},{0x0061,10,8,9,1,9,1646},{0x0062,11,9,13,1,13,1664},{0x0063,9,9,9,0,9,1694},{0x0064,11,10,13,0,13,1715},{0x0065,10,10,9,0,9,1748},{0x0066,6,7,13,0,13,1771},{0x0067,11,10,13,0,9,1794},{0x0068,11,9,13,1,13,1827},{0x0069,5,3,13,1,13,1857},{0x006A,5,5,17,-1,13,1867},{0x006B,10,9,13,1,13,1889},{0x006C,5,3,13,1,13,1919},{0x006D,17,15,9,1,9,1929},{0x006E,11,9,9,1,9,1963},{0x006F,10,10,9,0,9,1984},{0x0070,11,9,13,1,9,2007},{0x0071,11,10,13,0,9,2037},{0x0072,7,6,9,1,9,2070},{0x0073,9,9,9,0,9,2084},{0x0074,7,7,12,0,12,2105},{0x0075,11,9,9,1,9,2126},{0x0076,10,10,9,0,9,2147},{0x0077,14,14,9,0,9,2170},{0x0078,10,10,9,0,9,2202},{0x0079,10,10,13,0,9,2225},{0x007A,9,9,9,0,9,2258},{0x007B,11,7,16,2,13,2279},{0x007C,6,2,17,2,13,2307},{0x007D,11,7,16,2,13,2316},{0x007E,14,12,5,1,8,2344},{0x00A0,5,0,0,0,0,2359},{0x00A1,7,3,12,2,9,2359},{0x00A2,11,8,13,1,11,2368},{0x00A3,11,9,12,1,12,2394},{0x00A4,11,10,9,0,10,2421},{0x00A5,11,11,12,0,12,2444},{0x00A6,6,2,14,2,12,2477},{0x00A7,8,8,14,0,12,2484},{0x00A8,8,6,2,1,13,2512},{0x00A9,17,13,12,2,12,2515},{0x00AA,8,7,9,0,12,2554},{0x00AB,10,8,8,1,9,2570},{0x00AC,14,12,5,1,7,2586},{0x00AD,0,0,0,0,0,2601},{0x00AE,17,13,12,2,12,2601},{0x00AF,8,6,1,1,13,2640},{0x00B0,8,6,5,1,12,2642},{0x00B1,14,12,10,1,10,2650},{0x00B2,7,6,7,0,12,2680},{0x00B3,7,6,7,0,12,2691},{0x00B4,8,4,3,3,14,2702},{0x00B5,11,10,13,1,9,2705},{0x00B6,11,8,14,1,12,2738},{0x00B7,5,3,2,1,7,2766},{0x00B8,8,4,3,2,0,2768},{0x00B9,7,5,7,1,12,2771},{0x00BA,8,8,9,0,12,2780},{0x00BB,10,9,8,1,9,2798},{0x00BC,16,15,13,1,12,2816},{0x00BD,16,15,13,1,12,2865},{0x00BE,16,16,13,0,12,2914},{0x00BF,9,7,13,1,9,2966},{0x00C0,12,12,15,0,15,2989},{0x00C1,12,12,15,0,15,3034},{0x00C2,12,12,15,0,15,3079},{0x00C3,12,12,15,0,15,3124},{0x00C4,12,12,16,0,16,3169},{0x00C5,12,12,16,0,16,3217},{0x00C6,17,16,12,0,12,3265},{0x00C7,12,11,15,0,12,3313},{0x00C8,11,9,15,1,15,3355},{0x00C9,11,9,15,1,15,3389},{0x00CA,11,9,15,1,15,3423},{0x00CB,11,9,16,1,16,3457},{0x00CC,5,4,15,0,15,3493},{0x00CD,5,4,15,1,15,3508},{0x00CE,5,5,15,0,15,3523},{0x00CF,5,5,16,0,16,3542},{0x00D0,13,13,12,0,12,3562},{0x00D1,13,11,15,1,15,3601},{0x00D2,13,13,15,0,15,3643},{0x00D3,13,13,15,0,15,3692},{0x00D4,13,13,15,0,15,3741},{0x00D5,13,13,15,0,15,3790},{0x00D6,13,13,16,0,16,3839},{0x00D7,14,10,10,2,10,3891},{0x00D8,13,13,14,0,13,3916},{0x00D9,12,10,15,1,15,3962},{0x00DA,12,10,15,1,15,4000},{0x00DB,12,10,15,1,15,4038},{0x00DC,12,10,16,1,16,4076},{0x00DD,10,11,15,0,15,4116},{0x00DE,10,9,12,1,12,4158},{0x00DF,11,9,13,1,13,4185},{0x00E0,10,8,14,1,14,4215},{0x00E1,10,8,14,1,14,4243},{0x00E2,10,8,14,1,14,4271},{0x00E3,10,8,13,1,13,4299},{0x00E4,10,8,13,1,13,4325},{0x00E5,10,8,15,1,15,4351},{0x00E6,17,15,9,1,9,4381},{0x00E7,9,9,12,0,9,4415},{0x00E8,10,10,14,0,14,4442},{0x00E9,10,10,14,0,14,4477},{0x00EA,10,10,14,0,14,4512},{0x00EB,10,10,13,0,13,4547},{0x00EC,5,5,14,-1,14,4580},{0x00ED,5,5,14,1,14,4598},{0x00EE,5,6,14,-1,14,4616},{0x00EF,5,6,13,-1,13,4637},{0x00F0,10,10,13,0,13,4657},{0x00F1,11,9,13,1,13,4690},{0x00F2,10,10,14,0,14,4720},{0x00F3,10,10,14,0,14,4755},{0x00F4,10,10,14,0,14,4790},{0x00F5,10,10,13,0,13,4825},{0x00F6,10,10,13,0,13,4858},{0x00F7,14,12,8,1,10,4891},{0x00F8,10,10,11,0,10,4915},{0x00F9,11,9,14,1,14,4943},{0x00FA,11,9,14,1,14,4975},{0x00FB,11,9,14,1,14,5007},{0x00FC,11,9,13,1,13,5039},{0x00FD,10,10,18,0,14,5069},{0x00FE,11,9,17,1,13,5114},{0x00FF,10,10,17,0,13,5153},{0x0100,12,12,16,0,16,5196},{0x0101,10,8,13,1,13,5244},{0x0102,12,12,17,0,17,5270},{0x0103,10,8,14,1,14,5321},{0x0104,12,12,15,0,12,5349},{0x0105,10,9,12,1,9,5394},{0x0106,12,11,15,0,15,5421},{0x0107,9,9,14,0,14,5463},{0x0108,12,11,15,0,15,5495},{0x0109,9,9,14,0,14,5537},{0x010A,12,11,16,0,16,5569},{0x010B,9,9,13,0,13,5613},{0x010C,12,11,15,0,15,5643},{0x010D,9,9,14,0,14,5685},{0x010E,13,12,15,1,15,5717},{0x010F,11,13,13,0,13,5762},{0x0110,13,13,12,0,12,5805},{0x0111,11,11,13,0,13,5844},{0x0112,11,9,16,1,16,5880},{0x0113,10,10,13,0,13,5916},{0x0114,11,9,15,1,15,5949},{0x0115,10,10,14,0,14,5983},{0x0116,11,9,16,1,16,6018},{0x0117,10,10,13,0,13,6054},{0x0118,11,9,15,1,12,6087},{0x0119,10,10,12,0,9,6121},{0x011A,11,9,15,1,15,6151},{0x011B,10,10,14,0,14,6185},{0x011C,13,12,15,0,15,6220},{0x011D,11,10,18,0,14,6265},{0x011E,13,12,15,0,15,6310},{0x011F,11,10,18,0,14,6355},{0x0120,13,12,16,0,16,6400},{0x0121,11,10,17,0,13,6448},{0x0122,13,12,16,0,12,6491},{0x0123,11,10,17,0,13,6539},{0x0124,13,11,15,1,15,6582},{0x0125,11,11,15,-1,15,6624},{0x0126,16,13,12,1,12,6666},{0x0127,12,9,13,1,13,6705},{0x0128,5,7,15,-1,15,6735},{0x0129,5,7,13,-1,13,6762},{0x012A,5,5,16,0,16,6785},{0x012B,5,6,13,-1,13,6805},{0x012C,5,7,15,-1,15,6825},{0x012D,5,6,14,-1,14,6852},{0x012E,5,4,15,1,12,6873},{0x012F,5,4,16,1,13,6888},{0x0130,5,3,16,1,16,6904},{0x0131,5,3,9,1,9,6916},{0x0132,10,8,15,1,12,6923},{0x0133,9,7,17,1,13,6953},{0x0134,5,6,18,-1,15,6983},{0x0135,5,6,18,-1,14,7010},{0x0136,11,11,16,1,12,7037},{0x0137,10,9,17,1,13,7081},{0x0138,10,9,9,1,9,7120},{0x0139,9,9,15,1,15,7141},{0x013A,5,4,16,1,16,7175},{0x013B,9,9,16,1,12,7191},{0x013C,5,3,17,1,13,7227},{0x013D,9,9,13,1,13,7240},{0x013E,6,6,13,1,13,7270},{0x013F,9,9,12,1,12,7290},{0x0140,6,5,13,1,13,7317},{0x0141,10,11,12,-1,12,7334},{0x0142,5,5,13,0,13,7367},{0x0143,13,11,15,1,15,7384},{0x0144,11,9,14,1,14,7426},{0x0145,13,11,16,1,12,7458},{0x0146,11,9,13,1,9,7502},{0x0147,13,11,15,1,15,7532},{0x0148,11,9,14,1,14,7574},{0x0149,14,12,12,1,12,7606},{0x014A,13,10,15,1,12,7642},{0x014B,11,9,13,1,9,7680},{0x014C,13,13,16,0,16,7710},{0x014D,10,10,13,0,13,7762},{0x014E,13,13,15,0,15,7795},{0x014F,10,10,14,0,14,7844},{0x0150,13,13,15,0,15,7879},{0x0151,10,10,14,0,14,7928},{0x0152,18,18,12,0,12,7963},{0x0153,17,17,9,0,9,8017},{0x0154,12,11,15,1,15,8056},{0x0155,7,7,14,1,14,8098},{0x0156,12,11,16,1,12,8123},{0x0157,7,6,13,1,9,8167},{0x0158,12,11,15,1,15,8187},{0x0159,7,7,14,1,14,8229},{0x015A,11,9,15,1,15,8254},{0x015B,9,9,14,0,14,8288},{0x015C,11,9,15,1,15,8320},{0x015D,9,9,14,0,14,8354},{0x015E,11,9,15,1,12,8386},{0x015F,9,9,12,0,9,8420},{0x0160,11,9,15,1,15,8447},{0x0161,9,9,14,0,14,8481},{0x0162,10,12,15,-1,12,8513},{0x0163,7,7,15,0,12,8558},{0x0164,10,12,15,-1,15,8585},{0x0165,7,7,14,0,14,8630},{0x0166,10,12,12,-1,12,8655},{0x0167,7,7,12,0,12,8691},{0x0168,12,10,15,1,15,8712},{0x0169,11,9,13,1,13,8750},{0x016A,12,10,16,1,16,8780},{0x016B,11,9,13,1,13,8820},{0x016C,12,10,15,1,15,8850},{0x016D,11,9,14,1,14,8888},{0x016E,12,10,16,1,16,8920},{0x016F,11,9,15,1,15,8960},{0x0170,12,10,15,1,15,8994},{0x0171,11,9,14,1,14,9032},{0x0172,12,10,15,1,12,9064},{0x0173,11,10,12,1,9,9102},{0x0174,17,17,15,0,15,9132},{0x0175,14,14,14,0,14,9196},{0x0176,10,11,15,0,15,9245},{0x0177,10,10,18,0,14,9287},{0x0178,10,11,16,0,16,9332},{0x0179,12,11,15,0,15,9376},{0x017A,9,9,14,0,14,9418},{0x017B,12,11,16,0,16,9450},{0x017C,9,9,13,0,13,9494},{0x017D,12,11,15,0,15,9524},{0x017E,9,9,14,0,14,9566},{0x017F,6,7,13,0,13,9598},{0x01A0,16,13,13,0,13,9621},{0x01A1,10,10,10,1,10,9664},{0x01AF,15,13,13,1,13,9689},{0x01B0,11,11,10,1,10,9732},{0x1EA0,12,12,16,0,12,9760},{0x1EA1,10,8,13,1,9,9808},{0x1EA2,12,12,17,0,17,9834},{0x1EA3,10,8,14,1,14,9885},{0x1EA4,12,12,17,0,17,9913},{0x1EA5,10,9,14,1,14,9964},{0x1EA6,12,12,17,0,17,9996},{0x1EA7,10,8,14,1,14,10047},{0x1EA8,12,12,17,0,17,10075},{0x1EA9,10,9,15,1,15,10126},{0x1EAA,12,12,17,0,17,10160},{0x1EAB,10,8,14,1,14,10211},{0x1EAC,12,12,19,0,15,10239},{0x1EAD,10,8,18,1,14,10296},{0x1EAE,12,12,17,0,17,10332},{0x1EAF,10,8,14,1,14,10383},{0x1EB0,12,12,17,0,17,10411},{0x1EB1,10,8,14,1,14,10462},{0x1EB2,12,12,17,0,17,10490},{0x1EB3,10,8,15,1,15,10541},{0x1EB4,12,12,17,0,17,10571},{0x1EB5,10,8,14,1,14,10622},{0x1EB6,12,12,21,0,17,10650},{0x1EB7,10,8,18,1,14,10713},{0x1EB8,11,9,16,1,12,10749},{0x1EB9,10,10,13,0,9,10785},{0x1EBA,11,9,17,1,17,10818},{0x1EBB,10,10,14,0,14,10857},{0x1EBC,11,9,15,1,15,10892},{0x1EBD,10,10,13,0,13,10926},{0x1EBE,11,10,17,1,17,10959},{0x1EBF,10,11,14,0,14,11002},{0x1EC0,11,9,17,1,17,11041},{0x1EC1,10,10,14,0,14,11080},{0x1EC2,11,10,17,1,17,11115},{0x1EC3,10,11,15,0,15,11158},{0x1EC4,11,9,17,1,17,11200},{0x1EC5,10,10,14,0,14,11239},{0x1EC6,11,9,19,1,15,11274},{0x1EC7,10,10,18,0,14,11317},{0x1EC8,5,5,17,0,17,11362},{0x1EC9,5,5,14,0,14,11384},{0x1ECA,5,3,16,1,12,11402},{0x1ECB,5,3,17,1,13,11414},{0x1ECC,13,13,16,0,12,11427},{0x1ECD,10,10,13,0,9,11479},{0x1ECE,13,13,17,0,17,11512},{0x1ECF,10,10,14,0,14,11568},{0x1ED0,13,13,17,0,17,11603},{0x1ED1,10,11,14,0,14,11659},{0x1ED2,13,13,17,0,17,11698},{0x1ED3,10,10,14,0,14,11754},{0x1ED4,13,13,17,0,17,11789},{0x1ED5,10,11,15,0,15,11845},{0x1ED6,13,13,17,0,17,11887},{0x1ED7,10,10,14,0,14,11943},{0x1ED8,13,13,19,0,15,11978},{0x1ED9,10,10,18,0,14,12040},{0x1EDA,16,13,15,0,15,12085},{0x1EDB,10,10,14,1,14,12134},{0x1EDC,16,13,15,0,15,12169},{0x1EDD,10,10,14,1,14,12218},{0x1EDE,16,13,17,0,17,12253},{0x1EDF,10,10,14,1,14,12309},{0x1EE0,16,13,15,0,15,12344},{0x1EE1,10,10,13,1,13,12393},{0x1EE2,16,13,17,0,13,12426},{0x1EE3,10,10,14,1,10,12482},{0x1EE4,12,10,16,1,12,12517},{0x1EE5,11,9,13,1,9,12557},{0x1EE6,12,10,17,1,17,12587},{0x1EE7,11,9,14,1,14,12630},{0x1EE8,15,13,15,1,15,12662},{0x1EE9,11,11,14,1,14,12711},{0x1EEA,15,13,15,1,15,12750},{0x1EEB,11,11,14,1,14,12799},{0x1EEC,15,13,17,1,17,12838},{0x1EED,11,11,14,1,14,12894},{0x1EEE,15,13,15,1,15,12933},{0x1EEF,11,11,13,1,13,12982},{0x1EF0,15,13,17,1,13,13018},{0x1EF1,11,11,14,1,10,13074},{0x1EF2,10,11,15,0,15,13113},{0x1EF3,10,10,18,0,14,13155},{0x1EF4,10,11,16,0,12,13200},{0x1EF5,10,10,13,0,9,13244},{0x1EF6,10,11,17,0,17,13277},{0x1EF7,10,10,18,0,14,13324},{0x1EF8,10,11,15,0,15,13369},{0x1EF9,10,10,17,0,13,13411},{0x2013,8,8,1,0,5,13454},{0x2014,17,17,1,0,5,13456},{0x2018,5,3,4,1,12,13461},{0x2019,5,3,4,1,12,13464},{0x201C,9,7,4,1,12,13467},{0x201D,9,7,4,1,12,13474},{0x2026,17,15,2,1,2,13481},{0x20AB,11,11,15,0,13,13489},
};
static const uint8_t LYF_D[13531] PROGMEM = {
93,215,117,93,215,53,0,208,117,77,215,116,77,215,116,77,7,0,28,13,0,13,10,0,10,7,248,255,255,64,67,3,64,131,2,128,194,1,254,255,63,208,208,0,160,160,0,160,112,0,0,2,0,8,64,254,2,155,36,13,2,56,8,208,39,0,249,11,0,251,0,72,7,32,157,134,57,228,47,0,8,0,32,0,128,0,224,7,192,1,40,29,160,0,28,40,52,0,28,40,28,0,28,40,10,0,40,93,147,11,224,199,113,40,0,160,52,52,0,52,52,112,0,24,52,52,0,10,112,40,64,7,144,11,144,47,0,180,160,0,52,64,0,116,0,0,240,1,0,104,7,52,14,29,56,11,120,44,11,224,14,14,128,11,124,208,31,224,111,120,77,211,52,13,208,192,65,3,10,28,116,208,128,3,13,116,192,1,10,52,192,1,13,13,176,64,3,28,176,128,3,14,52,224,128,3,11,28,52,176,208,0,64,2,64,2,89,146,160,27,160,27,89,146,64,2,64,2,0,40,0,0,40,0,0,40,0,0,40,0,0,40,0,253,255,127,253,255,127,0,40,0,0,40,0,0,40,0,0,40,0,0,40,0,44,219,41,253,215,127,109,11,0,11,112,64,3,40,192,1,13,160,0,7,52,128,2,28,208,1,14,176,0,224,31,224,209,210,1,142,3,116,14,192,46,0,187,0,172,3,176,14,208,117,128,131,71,11,248,7,228,11,96,45,0,176,0,192,2,0,11,0,44,0,176,0,192,2,0,11,0,44,0,176,0,255,127,228,27,120,224,17,0,14,0,56,0,240,0,224,1,208,2,208,2,208,2,208,2,208,2,128,255,63,228,27,100,208,2,0,14,0,56,0,180,128,191,0,64,11,0,116,0,208,1,64,103,64,11,250,6,0,244,0,192,15,0,234,0,52,14,192,225,0,10,14,120,224,192,2,14,253,255,15,0,14,0,224,0,0,14,253,127,116,0,208,1,64,7,0,253,27,96,224,1,0,14,0,116,0,208,1,128,99,128,7,254,6,144,111,208,66,194,2,64,3,0,158,47,248,209,227,1,173,7,176,30,192,118,64,135,71,15,244,11,254,255,1,192,3,64,11,0,30,0,60,0,116,0,224,0,192,2,128,7,0,15,0,29,0,56,0,228,47,180,208,227,1,93,7,116,44,180,128,191,192,70,139,3,116,14,192,58,64,219,66,15,249,11,228,27,176,208,225,0,206,2,116,11,208,58,128,219,66,47,249,118,0,208,1,128,130,129,3,249,2,187,0,0,176,11,44,11,0,0,0,176,108,167,0,0,0,100,0,144,111,0,254,6,228,27,0,189,0,0,228,27,0,0,254,6,0,144,111,0,0,100,253,255,127,253,255,127,0,0,0,0,0,0,253,255,127,253,255,127,25,0,0,248,6,0,64,190,1,0,224,47,0,0,125,0,208,47,64,190,1,248,6,0,25,0,0,248,135,65,7,192,2,180,0,15,240,0,30,128,3,224,0,0,0,14,128,3,0,249,27,0,224,1,121,0,11,0,116,160,0,0,52,13,244,54,152,66,71,15,105,176,64,67,30,28,208,160,6,11,52,156,66,71,159,210,64,111,27,160,0,0,0,176,0,0,0,160,1,41,0,144,191,6,0,0,61,0,0,126,0,0,167,0,128,211,0,192,194,2,208,128,3,160,0,7,240,255,11,52,0,13,44,0,28,29,0,56,14,0,116,253,111,208,1,45,29,128,211,1,56,29,208,209,255,11,29,208,210,1,116,29,64,215,1,116,29,208,211,255,11,0,254,26,180,65,14,11,0,225,0,0,60,0,0,11,0,192,2,0,240,0,0,56,0,0,44,0,8,109,144,3,248,107,253,175,0,29,144,7,29,0,30,29,0,44,29,0,56,29,0,56,29,0,56,29,0,56,29,0,44,29,0,30,29,144,7,253,175,0,253,255,118,0,208,1,64,7,0,29,0,244,255,215,1,64,7,0,29,0,116,0,208,1,64,255,191,253,191,29,0,29,0,29,0,29,0,253,127,29,0,29,0,29,0,29,0,29,0,29,0,0,250,27,208,6,121,176,0,80,56,0,0,60,0,0,44,0,0,44,128,191,60,0,176,56,0,176,176,0,176,208,6,180,0,254,27,29,0,78,7,128,211,1,224,116,0,56,29,0,78,255,255,211,1,224,116,0,56,29,0,78,7,128,211,1,224,116,0,56,93,215,117,93,215,117,93,215,117,208,65,7,29,116,208,65,7,29,116,208,65,7,29,116,208,209,243,2,29,128,75,7,120,208,129,7,116,120,0,221,7,64,127,0,208,46,0,116,45,0,29,45,64,7,61,208,1,61,116,0,61,29,0,116,0,208,1,64,7,0,29,0,116,0,208,1,64,7,0,29,0,116,0,208,1,64,255,127,125,0,248,189,0,252,237,0,237,221,1,234,157,67,231,93,135,227,29,202,225,29,221,224,29,188,224,29,120,224,29,0,224,29,0,224,125,0,78,47,128,211,30,224,116,11,56,93,7,78,135,131,211,209,225,116,224,56,29,176,78,7,184,211,1,252,116,0,61,0,254,6,64,27,180,0,11,64,7,14,0,56,60,0,208,177,0,64,199,2,0,29,15,0,116,56,0,224,192,2,208,1,109,208,2,128,191,1,253,111,116,208,211,1,109,7,176,29,208,118,208,211,255,70,7,0,29,0,116,0,208,1,64,7,0,0,254,6,64,27,180,0,11,64,7,14,0,56,60,0,208,177,0,64,199,2,0,29,15,0,116,56,0,224,192,2,208,2,109,208,2,128,255,1,0,64,11,0,0,180,0,253,111,64,7,57,208,1,45,116,0,11,29,208,66,7,61,208,255,3,116,208,2,29,208,65,7,224,208,1,180,116,0,56,228,111,180,145,227,0,132,3,0,30,0,224,91,0,228,11,0,180,0,192,10,0,235,65,30,249,27,252,255,127,0,56,0,0,56,0,0,56,0,0,56,0,0,56,0,0,56,0,0,56,0,0,56,0,0,56,0,0,56,0,0,56,0,14,0,238,0,224,14,0,238,0,224,14,0,238,0,224,14,0,238,0,224,29,0,222,2,176,120,144,3,249,11,14,0,116,29,0,60,60,0,29,116,0,14,176,0,11,224,64,7,208,129,3,192,210,2,128,231,0,0,187,0,0,126,0,0,61,0,29,128,7,224,176,0,47,192,131,3,237,0,11,14,52,7,29,116,160,44,56,192,194,161,176,0,78,71,195,2,116,13,92,7,208,41,176,14,0,123,128,46,0,248,0,189,0,208,3,240,1,120,0,29,240,0,11,208,130,3,128,215,1,0,190,0,0,61,0,0,126,0,64,235,0,192,194,2,224,64,7,116,0,14,45,0,44,14,0,14,11,208,65,11,44,128,135,3,192,123,0,208,11,0,224,0,0,56,0,0,14,0,128,3,0,224,0,0,56,0,252,255,47,0,128,7,0,184,0,64,15,0,244,0,0,31,0,224,1,0,46,0,208,2,0,61,0,192,7,0,244,255,255,254,14,14,14,14,14,14,14,14,14,14,14,14,14,254,11,224,0,29,192,1,40,64,3,112,0,10,208,0,28,128,2,52,0,7,176,253,65,7,29,116,208,65,7,29,116,208,65,7,29,116,208,65,215,31,0,125,0,0,239,1,192,131,7,224,0,14,56,0,56,253,255,11,29,208,1,13,253,27,0,116,0,160,228,255,30,224,11,224,11,244,30,233,248,230,13,0,52,0,208,0,64,3,0,141,47,180,145,211,2,108,7,176,13,128,119,0,219,1,108,27,57,141,47,0,128,127,192,6,134,3,0,11,0,44,0,176,0,128,3,0,108,96,128,111,0,0,64,7,0,116,0,64,7,0,116,144,95,71,11,122,56,128,199,2,116,44,64,199,2,116,56,128,71,11,121,144,95,7,128,191,0,27,45,56,64,199,2,112,252,255,203,2,0,56,0,0,27,100,128,191,1,144,31,40,0,7,192,1,254,15,28,0,7,192,1,112,0,28,0,7,192,1,112,0,144,95,71,11,121,56,128,199,2,116,44,64,199,2,116,56,128,71,11,121,144,95,7,0,52,0,128,3,6,30,144,111,0,13,0,52,0,208,0,64,3,0,141,47,180,209,210,1,77,7,116,13,208,53,64,215,0,93,3,116,13,208,1,77,3,0,77,211,52,77,211,52,13,208,64,3,0,0,208,64,3,13,52,208,64,3,13,52,208,64,3,13,40,109,0,13,0,52,0,208,0,64,3,0,13,224,52,180,208,180,64,123,0,253,0,116,15,208,224,65,3,30,13,224,1,77,211,52,77,211,52,77,211,52,13,141,47,248,66,27,157,209,210,1,30,224,116,64,7,52,13,208,0,77,3,52,64,211,0,13,208,52,64,3,52,13,208,0,13,141,47,180,209,210,1,77,7,116,13,208,53,64,215,0,93,3,116,13,208,1,144,111,64,11,45,56,128,195,2,116,44,64,199,2,116,56,128,67,11,45,144,111,0,141,47,180,145,211,2,108,7,176,13,128,119,0,219,1,108,27,57,141,47,52,0,208,0,64,3,0,13,0,0,144,95,71,11,122,56,128,199,2,116,44,64,199,2,116,56,128,71,11,121,144,95,7,0,116,0,64,7,0,116,0,64,7,141,223,70,45,208,1,13,208,0,13,208,0,13,0,224,47,224,65,193,2,0,30,0,224,47,0,212,2,0,14,6,45,228,47,0,52,0,13,64,3,248,127,52,0,13,64,3,208,0,52,0,13,64,7,128,127,14,208,57,64,231,0,157,3,116,14,208,57,64,215,1,30,11,122,228,215,1,29,64,199,2,56,56,192,2,7,29,224,160,0,93,7,192,58,0,248,2,64,31,0,28,240,64,195,66,31,40,56,168,194,66,199,41,29,112,92,227,0,218,112,10,224,10,122,0,125,208,3,192,3,61,0,56,128,3,11,30,208,118,0,248,2,0,31,0,248,2,224,181,64,7,29,45,128,3,29,64,199,2,56,52,192,2,11,30,224,176,0,93,7,128,58,0,244,2,0,31,0,240,0,64,7,0,56,0,248,1,0,252,255,1,192,3,128,7,128,7,128,7,64,11,64,11,0,11,0,253,255,1,64,47,176,0,29,64,7,208,1,116,0,14,252,1,224,0,116,0,29,64,7,208,1,116,0,44,0,189,187,187,187,187,187,187,187,187,11,111,0,56,0,13,64,3,208,0,52,0,44,0,189,192,2,116,0,13,64,3,208,0,52,0,14,188,1,0,0,0,224,27,100,252,255,127,25,228,27,0,0,0,93,7,0,77,215,117,93,215,117,0,5,0,5,144,111,120,153,45,5,29,5,14,5,29,5,45,5,120,153,144,111,0,5,0,5,64,127,64,7,2,14,0,44,0,176,0,192,2,224,255,3,44,0,176,0,192,2,0,11,192,255,127,24,0,73,251,122,224,209,1,7,40,112,64,3,7,40,224,209,65,251,122,24,0,9,44,0,10,29,208,0,14,28,0,135,2,252,247,11,192,11,0,208,1,240,255,47,0,29,0,64,7,0,208,1,0,116,0,187,187,187,0,187,187,187,224,63,120,0,56,0,240,1,184,11,28,61,29,176,44,160,180,113,208,43,0,45,0,52,0,56,248,27,29,219,177,64,254,6,128,7,180,64,2,0,6,131,255,48,133,7,64,25,7,0,105,28,0,100,225,1,80,12,254,195,144,0,128,1,30,208,2,144,191,1,248,11,64,7,64,146,191,28,52,71,79,111,3,0,252,63,64,129,208,160,116,40,29,10,29,10,116,40,208,160,64,129,253,255,127,253,255,127,0,0,112,0,0,112,0,0,112,64,254,6,128,7,180,64,2,0,6,195,127,48,5,71,67,25,28,13,105,240,31,100,193,117,80,12,7,199,144,0,128,1,30,208,2,144,191,1,253,11,244,194,161,9,201,161,244,2,0,40,0,0,40,0,0,40,0,253,255,127,253,255,127,0,40,0,0,40,0,0,40,0,253,255,127,253,255,127,253,2,160,0,10,36,144,128,2,253,11,252,2,160,0,10,63,0,10,224,253,6,176,40,10,14,208,225,0,29,14,208,225,0,29,14,208,225,0,29,14,208,225,66,31,222,155,231,0,0,14,0,224,0,0,14,0,0,224,255,252,215,254,215,254,215,254,215,252,215,224,215,0,215,0,215,0,215,0,215,0,215,0,215,0,215,109,11,96,144,126,127,192,1,7,28,112,192,225,63,224,11,40,40,28,52,12,48,28,52,40,40,224,11,0,0,252,63,5,1,116,40,128,135,2,116,56,208,225,224,161,208,161,64,129,0,127,0,112,0,28,0,10,0,7,208,1,192,1,40,0,112,64,3,0,28,112,0,224,63,10,176,0,208,0,42,0,28,144,9,128,2,72,2,52,128,145,0,7,224,255,0,0,0,9,127,0,112,0,28,0,10,0,7,208,1,192,1,40,0,112,64,3,0,28,112,0,224,63,138,127,0,208,0,116,0,28,0,28,128,2,128,2,52,0,40,0,7,128,1,0,0,248,31,252,2,192,1,0,10,160,0,0,10,116,0,240,3,40,0,0,10,13,0,0,14,7,0,253,134,2,44,0,208,0,42,0,112,64,38,0,40,128,36,0,13,96,36,0,7,224,255,0,0,0,36,192,2,176,0,0,0,11,192,2,176,0,30,208,2,45,128,3,224,0,116,144,244,11,0,10,0,0,40,0,0,0,0,0,61,0,0,126,0,0,167,0,128,211,0,192,194,2,208,128,3,160,0,7,240,255,11,52,0,13,44,0,28,29,0,56,14,0,116,0,116,0,0,28,0,0,0,0,0,61,0,0,126,0,0,167,0,128,211,0,192,194,2,208,128,3,160,0,7,240,255,11,52,0,13,44,0,28,29,0,56,14,0,116,0,61,0,64,147,0,0,0,0,0,61,0,0,126,0,0,167,0,128,211,0,192,194,2,208,128,3,160,0,7,240,255,11,52,0,13,44,0,28,29,0,56,14,0,116,64,155,1,192,245,0,0,0,0,0,61,0,0,126,0,0,167,0,128,211,0,192,194,2,208,128,3,160,0,7,240,255,11,52,0,13,44,0,28,29,0,56,14,0,116,128,211,1,128,211,1,0,0,0,0,0,0,0,61,0,0,126,0,0,167,0,128,211,0,192,194,2,208,128,3,160,0,7,240,255,11,52,0,13,44,0,28,29,0,56,14,0,116,0,109,0,64,211,0,64,194,0,64,211,0,0,126,0,0,126,0,64,167,0,128,211,1,192,194,2,208,128,3,160,0,7,240,255,11,56,0,13,44,0,44,29,0,56,14,0,116,0,252,255,127,0,157,7,0,0,138,7,0,64,135,7,0,128,130,7,0,192,129,255,63,224,128,7,0,240,255,7,0,52,128,7,0,44,128,7,0,29,128,7,0,14,128,255,127,0,254,26,180,65,14,11,0,225,0,0,60,0,0,11,0,192,2,0,240,0,0,56,0,0,44,0,8,109,144,3,248,107,0,144,0,0,112,0,192,11,0,192,1,0,28,0,0,64,255,191,29,0,116,0,208,1,64,7,0,253,255,117,0,208,1,64,7,0,29,0,116,0,208,255,47,0,13,0,29,0,0,64,255,191,29,0,116,0,208,1,64,7,0,253,255,117,0,208,1,64,7,0,29,0,116,0,208,255,47,128,11,128,162,0,0,64,255,191,29,0,116,0,208,1,64,7,0,253,255,117,0,208,1,64,7,0,29,0,116,0,208,255,47,176,56,192,226,0,0,0,0,0,253,255,118,0,208,1,64,7,0,29,0,244,255,215,1,64,7,0,29,0,116,0,208,1,64,255,191,28,112,0,116,116,116,116,116,116,116,116,116,116,116,116,52,13,0,29,29,29,29,29,29,29,29,29,29,29,29,184,40,10,0,29,116,208,65,7,29,116,208,65,7,29,116,208,65,7,139,47,14,0,0,116,208,65,7,29,116,208,65,7,29,116,208,65,7,29,244,191,6,208,1,121,64,7,128,7,29,0,44,116,0,224,252,127,128,67,7,0,14,29,0,56,116,0,176,208,1,224,65,7,228,1,253,175,1,128,199,0,36,46,0,0,0,244,1,56,189,0,78,123,128,211,45,224,116,29,56,29,14,78,71,135,211,129,227,116,192,58,29,224,78,7,240,211,1,244,0,0,40,0,0,128,1,0,0,0,0,128,191,1,208,6,45,192,2,208,129,3,0,14,15,0,116,44,0,208,177,0,64,199,3,0,29,14,0,56,176,0,116,64,27,180,0,224,111,0,0,208,1,0,192,1,0,0,0,0,128,191,1,208,6,45,192,2,208,129,3,0,14,15,0,116,44,0,208,177,0,64,199,3,0,29,14,0,56,176,0,116,64,27,180,0,224,111,0,0,248,0,0,36,9,0,0,0,0,128,191,1,208,6,45,192,2,208,129,3,0,14,15,0,116,44,0,208,177,0,64,199,3,0,29,14,0,56,176,0,116,64,27,180,0,224,111,0,0,45,6,0,92,11,0,0,0,0,128,191,1,208,6,45,192,2,208,129,3,0,14,15,0,116,44,0,208,177,0,64,199,3,0,29,14,0,56,176,0,116,64,27,180,0,224,111,0,0,142,7,0,56,30,0,0,0,0,0,0,0,0,254,6,64,27,180,0,11,64,7,14,0,56,60,0,208,177,0,64,199,2,0,29,15,0,116,56,0,224,192,2,208,1,109,208,2,128,191,1,9,0,214,2,120,180,208,2,109,11,64,47,0,244,2,208,182,64,11,45,45,128,151,0,96,0,0,0,0,248,91,7,109,208,7,44,0,47,56,0,234,240,0,138,199,2,10,29,11,13,116,60,29,208,225,29,128,67,31,64,7,188,65,11,104,254,6,0,0,0,0,64,7,0,208,0,0,0,224,0,224,14,0,238,0,224,14,0,238,0,224,14,0,238,0,224,14,0,222,1,224,45,0,139,7,57,144,191,0,0,40,0,160,0,0,0,224,0,224,14,0,238,0,224,14,0,238,0,224,14,0,238,0,224,14,0,222,1,224,45,0,139,7,57,144,191,0,0,31,0,24,6,0,0,224,0,224,14,0,238,0,224,14,0,238,0,224,14,0,238,0,224,14,0,222,1,224,45,0,139,7,57,144,191,0,208,177,0,29,11,0,0,0,0,0,14,0,238,0,224,14,0,238,0,224,14,0,238,0,224,14,0,238,0,224,29,0,222,2,176,120,144,3,249,11,0,40,0,128,2,0,0,0,56,0,56,44,64,7,45,176,0,30,14,0,239,1,64,47,0,128,3,0,224,0,0,56,0,0,14,0,128,3,0,224,0,0,29,0,116,0,208,255,70,7,61,29,208,118,0,219,1,109,7,61,253,111,116,0,208,1,64,7,0,224,27,176,208,209,1,74,3,46,13,11,52,29,208,176,64,131,11,13,248,52,64,219,0,120,3,180,205,191,0,52,0,224,0,128,2,0,0,0,0,253,27,0,116,0,160,228,255,30,224,11,224,11,244,30,233,248,230,0,29,0,7,128,1,0,0,0,0,253,27,0,116,0,160,228,255,30,224,11,224,11,244,30,233,248,230,192,3,160,10,36,28,0,0,0,0,253,27,0,116,0,160,228,255,30,224,11,224,11,244,30,233,248,230,180,40,88,31,0,0,0,0,253,27,0,116,0,160,228,255,30,224,11,224,11,244,30,233,248,230,56,29,56,29,0,0,0,0,253,27,0,116,0,160,228,255,30,224,11,224,11,244,30,233,248,230,208,7,48,13,36,28,48,13,208,7,0,0,253,27,0,116,0,160,228,255,30,224,11,224,11,244,30,233,248,230,253,11,249,2,0,221,129,3,0,30,192,146,255,3,160,30,224,255,239,2,56,0,176,0,31,0,120,164,30,100,248,6,249,6,128,127,192,6,134,3,0,11,0,44,0,176,0,128,3,0,108,96,128,111,0,160,0,64,3,208,11,192,2,0,112,0,0,29,0,0,0,0,0,0,248,11,176,209,130,3,116,44,0,199,255,191,44,0,128,3,0,176,65,6,248,27,0,160,0,128,2,0,13,0,0,0,0,0,0,248,11,176,209,130,3,116,44,0,199,255,191,44,0,128,3,0,176,65,6,248,27,0,30,0,116,3,192,145,0,0,0,0,0,0,248,11,176,209,130,3,116,44,0,199,255,191,44,0,128,3,0,176,65,6,248,27,192,226,0,44,14,0,0,0,0,0,128,191,0,27,45,56,64,199,2,112,252,255,203,2,0,56,0,0,27,100,128,191,1,44,208,1,13,0,0,64,3,13,52,208,64,3,13,52,208,64,3,160,160,208,0,0,0,52,208,64,3,13,52,208,64,3,13,52,0,224,65,55,28,10,0,0,0,13,208,0,13,208,0,13,208,0,13,208,0,13,44,203,178,0,0,0,208,0,13,208,0,13,208,0,13,208,0,13,208,0,192,66,1,244,11,224,46,0,65,7,128,255,1,27,44,56,64,195,2,116,44,64,199,2,116,56,128,3,11,29,128,111,0,224,114,192,180,0,0,0,0,0,141,47,180,209,210,1,77,7,116,13,208,53,64,215,0,93,3,116,13,208,1,208,1,0,116,0,0,13,0,0,0,0,0,0,249,6,180,208,130,3,56,44,64,199,2,116,44,64,135,3,56,180,208,2,249,6,0,176,0,128,2,0,10,0,0,0,0,0,0,249,6,180,208,130,3,56,44,64,199,2,116,44,64,135,3,56,180,208,2,249,6,0,30,0,100,2,192,160,0,0,0,0,0,0,249,6,180,208,130,3,56,44,64,199,2,116,44,64,135,3,56,180,208,2,249,6,192,215,0,137,7,0,0,0,0,0,144,111,64,11,45,56,128,195,2,116,44,64,199,2,116,56,128,67,11,45,144,111,0,208,177,0,29,11,0,0,0,0,0,144,111,64,11,45,56,128,195,2,116,44,64,199,2,116,56,128,67,11,45,144,111,0,0,60,0,0,60,0,0,0,0,253,255,127,253,255,127,0,0,0,0,60,0,0,60,0,0,0,4,249,118,180,208,130,3,62,44,104,199,146,112,108,67,135,31,56,180,208,194,250,6,4,0,0,116,0,64,7,0,52,0,0,0,0,0,56,64,231,0,157,3,116,14,208,57,64,231,0,93,7,120,44,232,145,95,7,0,44,0,40,0,40,0,0,0,0,0,56,64,231,0,157,3,116,14,208,57,64,231,0,93,7,120,44,232,145,95,7,128,7,64,55,0,135,2,0,0,0,0,56,64,231,0,157,3,116,14,208,57,64,231,0,93,7,120,44,232,145,95,7,116,44,208,177,0,0,0,0,0,14,208,57,64,231,0,157,3,116,14,208,57,64,215,1,30,11,122,228,215,1,0,116,0,192,1,0,10,0,0,0,0,0,208,1,116,44,128,67,3,44,176,224,1,14,11,208,117,0,168,3,64,47,0,240,1,0,15,0,116,0,128,3,128,31,0,13,0,52,0,208,0,64,3,0,141,47,180,145,211,2,108,7,176,13,128,119,0,219,1,108,27,57,141,47,52,0,208,0,64,3,0,13,0,0,208,181,0,93,11,0,0,0,0,0,29,64,199,2,56,52,192,2,11,30,224,176,0,93,7,128,58,0,244,2,0,31,0,240,0,64,7,0,56,0,248,1,0,128,255,1,0,0,0,0,0,0,0,0,0,0,61,0,0,126,0,0,167,0,128,211,0,192,194,2,208,128,3,160,0,7,240,255,11,52,0,13,44,0,28,29,0,56,14,0,116,248,31,0,0,0,0,0,0,253,27,0,116,0,160,228,255,30,224,11,224,11,244,30,233,248,230,128,130,1,0,190,0,0,0,0,0,0,0,0,0,0,0,61,0,0,126,0,0,167,0,128,211,0,192,194,2,208,128,3,160,0,7,240,255,11,52,0,13,44,0,28,29,0,56,14,0,116,40,24,224,11,0,0,0,0,0,0,253,27,0,116,0,160,228,255,30,224,11,224,11,244,30,233,248,230,0,61,0,0,126,0,0,167,0,128,211,0,192,194,2,208,128,3,160,0,7,240,255,11,52,0,13,44,0,28,29,0,56,14,0,116,0,0,24,0,0,28,0,0,248,253,27,0,208,1,0,10,249,63,30,224,44,128,179,64,143,71,58,248,230,0,128,0,64,2,0,189,0,208,1,0,28,0,0,0,0,248,107,208,6,57,44,0,132,3,0,240,0,0,44,0,0,11,0,192,3,0,224,0,0,176,0,32,180,65,14,224,175,1,0,160,0,160,0,208,0,0,0,0,0,0,254,1,27,24,14,0,44,0,176,0,192,2,0,14,0,176,129,1,190,1,0,244,1,0,215,0,0,0,0,248,107,208,6,57,44,0,132,3,0,240,0,0,44,0,0,11,0,192,3,0,224,0,0,176,0,32,180,65,14,224,175,1,0,45,0,220,1,40,13,0,0,0,0,0,254,1,27,24,14,0,44,0,176,0,192,2,0,14,0,176,129,1,190,1,0,240,0,0,60,0,0,0,0,0,0,0,254,26,180,65,14,11,0,225,0,0,60,0,0,11,0,192,2,0,240,0,0,56,0,0,44,0,8,109,144,3,248,107,0,29,0,116,0,0,0,0,0,128,127,192,6,134,3,0,11,0,44,0,176,0,128,3,0,108,96,128,111,0,0,73,2,0,61,0,0,0,0,248,107,208,6,57,44,0,132,3,0,240,0,0,44,0,0,11,0,192,3,0,224,0,0,176,0,32,180,65,14,224,175,1,192,161,0,221,0,224,1,0,0,0,0,0,254,1,27,24,14,0,44,0,176,0,192,2,0,14,0,176,129,1,190,1,128,97,0,0,31,0,0,0,0,253,175,0,29,144,7,29,0,30,29,0,44,29,0,56,29,0,56,29,0,56,29,0,56,29,0,44,29,0,30,29,144,7,253,175,0,0,64,215,1,0,157,3,0,116,10,0,208,1,144,95,7,208,130,30,128,3,120,0,11,208,1,44,64,7,176,0,29,128,3,120,0,45,228,1,144,95,7,0,244,191,6,208,1,121,64,7,128,7,29,0,44,116,0,224,252,127,128,67,7,0,14,29,0,56,116,0,176,208,1,224,65,7,228,1,253,175,1,0,64,7,0,208,1,192,255,2,0,29,144,95,7,45,232,129,3,120,176,0,29,44,64,7,11,208,129,3,120,208,66,30,144,95,7,240,63,0,0,0,0,0,0,0,253,255,118,0,208,1,64,7,0,29,0,244,255,215,1,64,7,0,29,0,116,0,208,1,64,255,191,192,255,0,0,0,0,0,0,0,0,128,191,0,27,45,56,64,199,2,112,252,255,203,2,0,56,0,0,27,100,128,191,1,112,52,64,126,0,0,64,255,191,29,0,116,0,208,1,64,7,0,253,255,117,0,208,1,64,7,0,29,0,116,0,208,255,47,192,209,0,244,7,0,0,0,0,0,0,0,0,248,11,176,209,130,3,116,44,0,199,255,191,44,0,128,3,0,176,65,6,248,27,64,7,0,29,0,0,0,0,0,253,255,118,0,208,1,64,7,0,29,0,244,255,215,1,64,7,0,29,0,116,0,208,1,64,255,191,0,29,0,208,1,0,0,0,0,0,128,191,0,27,45,56,64,199,2,112,252,255,203,2,0,56,0,0,27,100,128,191,1,253,255,118,0,208,1,64,7,0,29,0,244,255,215,1,64,7,0,29,0,116,0,208,1,64,255,191,0,32,0,208,0,0,47,128,191,0,27,45,56,64,199,2,112,252,255,203,2,0,56,0,0,27,100,128,191,1,0,6,0,112,0,0,62,144,40,0,46,0,0,64,255,191,29,0,116,0,208,1,64,7,0,253,255,117,0,208,1,64,7,0,29,0,116,0,208,255,47,128,145,0,116,3,0,29,0,0,0,0,0,0,248,11,176,209,130,3,116,44,0,199,255,191,44,0,128,3,0,176,65,6,248,27,0,240,1,0,28,7,0,0,0,0,250,27,208,6,121,176,0,80,56,0,0,60,0,0,44,0,0,44,128,191,60,0,176,56,0,176,176,0,176,208,6,180,0,254,27,0,14,0,168,2,208,96,0,0,0,0,0,0,249,117,180,144,135,3,120,44,64,199,2,116,44,64,135,3,120,180,144,7,249,117,0,64,3,0,56,96,224,1,249,6,0,71,3,0,249,1,0,0,0,0,250,27,208,6,121,176,0,80,56,0,0,60,0,0,44,0,0,44,128,191,60,0,176,56,0,176,176,0,176,208,6,180,0,254,27,192,209,0,244,6,0,0,0,0,0,0,0,0,249,117,180,144,135,3,120,44,64,199,2,116,44,64,135,3,120,180,144,7,249,117,0,64,3,0,56,96,224,1,249,6,0,224,0,0,224,0,0,0,0,0,0,0,0,250,27,208,6,121,176,0,80,56,0,0,60,0,0,44,0,0,44,128,191,60,0,176,56,0,176,176,0,176,208,6,180,0,254,27,0,14,0,224,0,0,0,0,0,0,144,95,71,11,121,56,128,199,2,116,44,64,199,2,116,56,128,71,11,121,144,95,7,0,52,0,128,3,6,30,144,111,0,0,250,27,208,6,121,176,0,80,56,0,0,60,0,0,44,0,0,44,128,191,60,0,176,56,0,176,176,0,176,208,6,180,0,254,27,0,0,0,0,224,0,0,160,0,0,112,0,0,40,0,192,1,0,14,0,0,0,144,95,71,11,121,56,128,199,2,116,44,64,199,2,116,56,128,71,11,121,144,95,7,0,52,0,128,3,6,30,144,111,0,0,46,0,160,24,0,0,0,116,0,56,29,0,78,7,128,211,1,224,116,0,56,253,255,79,7,128,211,1,224,116,0,56,29,0,78,7,128,211,1,224,0,240,2,0,134,1,0,0,0,64,3,0,208,0,0,52,0,0,141,47,64,27,45,208,1,13,116,64,7,13,208,65,3,116,208,0,29,52,64,7,13,208,1,176,0,180,192,2,208,210,255,255,63,44,0,45,176,0,180,192,255,255,2,11,64,11,44,0,45,176,0,180,192,2,208,2,11,64,11,44,0,45,44,0,176,0,240,127,0,11,0,108,126,176,130,199,3,44,11,160,44,128,178,0,202,2,40,11,160,44,128,2,184,12,227,2,0,64,7,208,1,116,0,29,64,7,208,1,116,0,29,64,7,208,1,116,0,29,0,120,76,226,2,0,0,0,208,0,52,0,13,64,3,208,0,52,0,13,64,3,208,0,255,3,0,0,0,116,208,65,7,29,116,208,65,7,29,116,208,65,7,29,252,15,0,0,0,0,208,0,13,208,0,13,208,0,13,208,0,13,208,0,28,13,253,1,0,64,7,208,1,116,0,29,64,7,208,1,116,0,29,64,7,208,1,116,0,29,0,28,73,111,0,0,0,0,0,13,208,0,13,208,0,13,208,0,13,208,0,13,29,29,29,29,29,29,29,29,29,29,29,29,8,9,189,13,13,0,0,13,13,13,13,13,13,13,13,13,9,10,125,93,7,0,93,215,117,93,215,117,93,215,117,77,211,52,77,211,52,13,29,116,29,116,29,116,29,116,29,116,29,116,29,116,29,116,29,116,29,116,29,116,29,116,0,116,0,61,192,11,13,120,3,14,0,0,0,13,120,3,222,128,55,224,13,120,3,222,128,55,224,13,56,0,14,128,2,176,128,11,224,130,162,0,0,29,208,1,29,208,1,29,208,1,29,208,1,29,208,1,29,208,1,29,244,240,2,224,65,55,28,10,0,0,0,13,208,0,13,208,0,13,208,0,13,208,0,13,208,0,13,160,208,6,29,128,75,7,120,208,129,7,116,120,0,221,7,64,127,0,208,46,0,116,45,0,29,45,64,7,61,208,1,61,116,0,61,0,0,0,0,11,0,208,0,0,40,0,13,0,52,0,208,0,64,3,0,13,224,52,180,208,180,64,123,0,253,0,116,15,208,224,65,3,30,13,224,1,0,0,176,0,208,1,64,2,0,13,224,52,180,208,180,64,187,0,253,0,116,15,208,224,65,3,30,13,224,1,176,0,160,0,0,0,64,7,0,29,0,116,0,208,1,64,7,0,29,0,116,0,208,1,64,7,0,29,0,116,0,208,255,31,112,28,0,13,13,13,13,13,13,13,13,13,13,13,13,13,29,0,116,0,208,1,64,7,0,29,0,116,0,208,1,64,7,0,29,0,116,0,208,1,64,255,127,0,0,0,28,0,52,0,160,0,77,211,52,77,211,52,77,211,52,13,208,57,6,0,14,116,40,208,113,64,7,0,29,0,116,0,208,1,64,7,0,29,0,116,0,208,1,64,7,0,253,255,1,77,215,56,141,210,0,13,208,0,13,208,0,13,208,0,13,208,0,13,0,29,0,116,0,208,1,64,7,0,29,120,116,224,209,1,64,7,0,29,0,116,0,208,1,64,255,127,13,52,208,64,3,13,180,215,94,3,13,52,208,64,3,13,0,208,1,0,116,0,0,29,0,64,71,1,208,121,0,244,2,0,46,0,224,7,0,212,1,0,116,0,0,29,0,64,255,127,116,208,65,7,29,116,209,135,135,30,116,208,65,7,29,116,0,0,28,0,128,1,0,0,0,244,1,56,189,0,78,123,128,211,45,224,116,29,56,29,14,78,71,135,211,129,227,116,192,58,29,224,78,7,240,211,1,244,0,0,29,0,29,0,28,0,0,0,0,0,52,190,208,70,75,7,52,29,208,53,64,215,0,93,3,116,13,208,53,64,7,125,0,78,47,128,211,30,224,116,11,56,93,7,78,135,131,211,209,225,116,224,56,29,176,78,7,184,211,1,252,116,0,61,0,0,0,64,7,0,224,0,0,24,0,141,47,180,209,210,1,77,7,116,13,208,53,64,215,0,93,3,116,13,208,1,0,0,116,0,208,0,128,2,0,128,97,0,192,7,0,0,0,244,1,56,189,0,78,123,128,211,45,224,116,29,56,29,14,78,71,135,211,129,227,116,192,58,29,224,78,7,240,211,1,244,0,112,36,64,55,0,120,0,0,0,0,0,52,190,208,70,75,7,52,29,208,53,64,215,0,93,3,116,13,208,53,64,7,56,0,0,56,0,0,44,0,0,141,227,11,128,27,45,128,7,56,128,3,52,128,3,52,128,3,52,128,3,52,128,3,52,128,3,52,93,190,209,26,57,61,64,215,2,176,29,0,219,1,160,29,0,218,1,160,29,0,218,1,160,29,0,218,1,160,0,0,11,0,180,0,224,2,141,47,180,209,210,1,77,7,116,13,208,53,64,215,0,93,3,116,13,208,1,64,7,0,29,0,56,128,111,0,0,254,7,0,0,0,0,0,0,0,0,0,0,0,254,6,64,27,180,0,11,64,7,14,0,56,60,0,208,177,0,64,199,2,0,29,15,0,116,56,0,224,192,2,208,1,109,208,2,128,191,1,208,191,0,0,0,0,0,0,0,0,144,111,64,11,45,56,128,195,2,116,44,64,199,2,116,56,128,67,11,45,144,111,0,0,6,3,0,228,7,0,0,0,0,128,191,1,208,6,45,192,2,208,129,3,0,14,15,0,116,44,0,208,177,0,64,199,3,0,29,14,0,56,176,0,116,64,27,180,0,224,111,0,144,160,0,248,2,0,0,0,0,0,0,0,0,249,6,180,208,130,3,56,44,64,199,2,116,44,64,135,3,56,180,208,2,249,6,0,52,10,0,116,9,0,0,0,0,128,191,1,208,6,45,192,2,208,129,3,0,14,15,0,116,44,0,208,177,0,64,199,3,0,29,14,0,56,176,0,116,64,27,180,0,224,111,0,0,141,2,112,13,64,98,0,0,0,0,0,0,249,6,180,208,130,3,56,44,64,199,2,116,44,64,135,3,56,180,208,2,249,6,0,249,255,255,3,125,192,2,0,176,0,44,0,128,7,192,2,0,60,0,44,0,192,2,192,255,47,44,0,44,0,192,3,192,2,0,120,0,44,0,0,11,192,2,0,208,7,44,0,0,144,255,255,63,144,111,224,31,208,66,183,209,130,3,248,0,29,11,208,2,112,44,64,255,255,177,0,45,0,128,3,248,0,0,45,116,26,36,144,111,224,111,0,0,13,0,208,0,0,0,0,244,191,1,29,228,64,7,180,208,1,44,116,64,11,29,244,64,255,15,208,65,11,116,64,7,29,128,67,7,208,210,1,224,0,0,29,208,1,28,0,0,0,64,227,211,70,180,0,29,64,3,208,0,52,0,13,64,3,0,253,111,64,7,57,208,1,45,116,0,11,29,208,66,7,61,208,255,3,116,208,2,29,208,65,7,224,208,1,180,116,0,56,0,0,0,0,7,0,208,0,0,40,0,141,223,70,45,208,1,13,208,0,13,208,0,13,0,0,29,160,0,6,0,96,24,0,240,1,0,0,0,244,191,1,29,228,64,7,180,208,1,44,116,64,11,29,244,64,255,15,208,65,11,116,64,7,29,128,67,7,208,210,1,224,0,24,9,221,0,29,0,0,0,64,227,211,70,180,0,29,64,3,208,0,52,0,13,64,3,0,0,13,0,13,0,0,0,249,27,109,228,56,0,225,0,128,7,0,248,22,0,249,2,0,45,0,176,2,192,122,144,71,254,6,0,116,0,116,0,112,0,0,0,0,0,128,191,128,7,5,11,0,120,0,128,191,0,80,11,0,56,24,180,144,191,0,128,11,128,162,0,0,0,249,27,109,228,56,0,225,0,128,7,0,248,22,0,249,2,0,45,0,176,2,192,122,144,71,254,6,64,11,0,119,0,70,2,0,0,0,0,128,191,128,7,5,11,0,120,0,128,191,0,80,11,0,56,24,180,144,191,0,228,111,180,145,227,0,132,3,0,30,0,224,91,0,228,11,0,180,0,192,10,0,235,65,30,249,27,0,6,0,52,0,189,0,224,47,224,65,193,2,0,30,0,224,47,0,212,2,0,14,6,45,228,47,0,40,0,208,0,244,2,160,24,0,46,0,0,0,249,27,109,228,56,0,225,0,128,7,0,248,22,0,249,2,0,45,0,176,2,192,122,144,71,254,6,160,52,0,119,0,180,0,0,0,0,0,128,191,128,7,5,11,0,120,0,128,191,0,80,11,0,56,24,180,144,191,0,252,255,127,0,56,0,0,56,0,0,56,0,0,56,0,0,56,0,0,56,0,0,56,0,0,56,0,0,56,0,0,56,0,0,56,0,0,48,0,0,96,0,0,126,0,52,0,13,64,3,248,127,52,0,13,64,3,208,0,52,0,13,64,7,128,127,0,3,128,2,126,0,0,134,1,0,124,0,0,0,0,252,255,127,0,56,0,0,56,0,0,56,0,0,56,0,0,56,0,0,56,0,0,56,0,0,56,0,0,56,0,0,56,0,0,56,0,0,29,128,67,163,208,0,52,128,255,71,3,208,0,52,0,13,64,3,208,0,116,0,248,7,252,255,127,0,56,0,0,56,0,0,56,0,0,56,0,0,56,0,192,255,7,0,56,0,0,56,0,0,56,0,0,56,0,0,56,0,52,0,13,64,3,248,127,52,0,13,224,255,209,0,52,0,13,64,7,64,127,128,215,0,137,7,0,0,224,0,224,14,0,238,0,224,14,0,238,0,224,14,0,238,0,224,14,0,222,1,224,45,0,139,7,57,144,191,0,224,49,144,184,0,0,0,0,0,14,208,57,64,231,0,157,3,116,14,208,57,64,215,1,30,11,122,228,215,1,208,191,0,0,0,0,0,0,0,0,14,0,238,0,224,14,0,238,0,224,14,0,238,0,224,14,0,238,0,224,29,0,222,2,176,120,144,3,249,11,240,47,0,0,0,0,0,0,0,14,208,57,64,231,0,157,3,116,14,208,57,64,215,1,30,11,122,228,215,1,208,160,0,248,2,0,0,224,0,224,14,0,238,0,224,14,0,238,0,224,14,0,238,0,224,14,0,222,1,224,45,0,139,7,57,144,191,0,48,36,64,111,0,0,0,0,0,0,0,56,64,231,0,157,3,116,14,208,57,64,231,0,93,7,120,44,232,145,95,7,64,46,0,24,6,192,96,0,24,6,78,46,238,0,224,14,0,238,0,224,14,0,238,0,224,14,0,238,0,224,29,0,222,2,176,120,144,3,249,11,128,11,128,97,0,67,2,24,6,128,11,0,0,224,0,157,3,116,14,208,57,64,231,0,157,3,116,29,224,177,160,71,126,29,0,219,1,40,7,0,0,224,0,224,14,0,238,0,224,14,0,238,0,224,14,0,238,0,224,14,0,222,1,224,45,0,139,7,57,144,191,0,64,211,0,202,1,141,2,0,0,0,0,56,64,231,0,157,3,116,14,208,57,64,231,0,93,7,120,44,232,145,95,7,14,0,238,0,224,14,0,238,0,224,14,0,238,0,224,14,0,238,0,224,29,0,222,2,176,120,144,3,249,11,0,6,0,48,0,0,62,0,14,208,225,0,29,14,208,225,0,29,14,208,225,0,29,29,224,193,130,30,228,215,1,0,9,0,160,0,0,125,0,128,11,0,0,128,98,0,0,0,0,0,64,7,224,1,56,44,192,11,240,224,64,59,192,130,3,205,65,7,29,40,11,14,176,112,40,44,128,211,209,176,0,93,3,215,1,116,10,172,3,192,30,160,11,0,62,64,47,0,244,0,124,0,0,240,0,0,128,42,0,0,9,7,0,0,0,0,0,0,0,192,1,15,52,44,244,129,130,131,42,44,116,156,210,1,199,53,14,160,13,167,0,174,160,7,208,7,61,0,60,208,3,0,31,0,96,24,0,0,0,56,0,56,44,64,7,45,176,0,30,14,0,239,1,64,47,0,128,3,0,224,0,0,56,0,0,14,0,128,3,0,224,0,0,0,15,0,168,2,208,96,0,0,0,0,0,208,1,116,44,128,67,3,44,176,224,1,14,11,208,117,0,168,3,64,47,0,240,1,0,15,0,116,0,128,3,128,31,0,208,177,0,116,44,0,0,0,0,0,0,14,0,14,11,208,65,11,44,128,135,3,192,123,0,208,11,0,224,0,0,56,0,0,14,0,128,3,0,224,0,0,56,0,0,52,0,64,3,0,0,0,240,255,191,0,0,30,0,224,2,0,61,0,208,3,0,124,0,128,7,0,184,0,64,11,0,244,0,0,31,0,208,255,255,3,0,116,0,116,0,112,0,0,0,0,0,240,255,7,0,15,0,30,0,30,0,30,0,45,0,45,0,44,0,244,255,7,0,44,0,0,11,0,0,0,0,0,0,252,255,47,0,128,7,0,184,0,64,15,0,244,0,0,31,0,224,1,0,46,0,208,2,0,61,0,192,7,0,244,255,255,64,7,0,29,0,0,0,0,0,252,255,1,192,3,128,7,128,7,128,7,64,11,64,11,0,11,0,253,255,1,64,147,0,64,15,0,0,0,240,255,191,0,0,30,0,224,2,0,61,0,208,3,0,124,0,128,7,0,184,0,64,11,0,244,0,0,31,0,208,255,255,3,96,36,64,55,0,116,0,0,0,0,0,240,255,7,0,15,0,30,0,30,0,30,0,45,0,45,0,44,0,244,255,7,128,31,40,0,7,192,1,126,0,28,0,7,192,1,112,0,28,0,7,192,1,112,0,0,0,0,3,249,91,13,109,224,47,45,0,29,56,0,240,176,0,128,199,2,0,29,11,0,116,44,0,224,225,0,192,67,11,64,7,180,129,11,64,254,6,0,0,0,7,254,114,108,244,226,0,14,11,208,177,0,28,11,208,225,0,14,44,180,64,254,1,0,0,128,57,0,56,230,0,224,159,3,128,3,14,0,14,56,0,56,224,0,224,128,3,128,3,14,0,14,116,0,60,208,1,176,0,30,228,0,144,191,0,0,0,0,152,3,116,230,0,253,56,64,7,14,208,129,3,116,208,0,29,116,128,7,44,232,1,249,117,0,0,61,0,0,126,0,0,167,0,128,211,0,192,194,2,208,128,3,160,0,7,240,255,11,52,0,13,44,0,28,29,0,56,14,0,116,0,0,0,0,24,0,0,44,0,0,0,0,253,27,0,116,0,160,228,255,30,224,11,224,11,244,30,233,248,230,0,0,144,1,208,1,0,0,0,126,0,0,145,0,0,36,0,0,0,0,0,0,0,0,61,0,0,126,0,0,167,0,128,211,0,192,194,2,208,128,3,160,0,7,240,255,11,52,0,13,44,0,28,29,0,56,14,0,116,208,11,16,9,64,2,0,0,0,0,253,27,0,116,0,160,228,255,30,224,11,224,11,244,30,233,248,230,0,0,29,0,0,7,0,61,0,64,147,0,0,0,0,0,61,0,0,126,0,0,167,0,128,211,0,192,194,2,208,128,3,160,0,7,240,255,11,52,0,13,44,0,28,29,0,56,14,0,116,0,192,1,128,2,125,0,77,3,0,0,244,111,0,64,7,0,40,228,255,120,128,179,0,206,2,61,30,233,224,155,3,0,208,1,0,64,3,0,61,0,64,147,0,0,0,0,0,61,0,0,126,0,0,167,0,128,211,0,192,194,2,208,128,3,160,0,7,240,255,11,52,0,13,44,0,28,29,0,56,14,0,116,0,29,0,52,208,7,52,13,0,0,253,27,0,116,0,160,228,255,30,224,11,224,11,244,30,233,248,230,0,64,40,0,0,10,0,61,0,64,147,0,0,0,0,0,61,0,0,126,0,0,167,0,128,211,0,192,194,2,208,128,3,160,0,7,240,255,11,52,0,13,44,0,28,29,0,56,14,0,116,0,248,1,16,9,0,9,244,1,52,13,0,0,208,191,1,0,29,0,160,144,255,227,1,206,2,56,11,244,120,164,131,111,14,64,155,1,128,245,0,0,61,0,64,147,0,0,0,0,0,61,0,0,126,0,0,167,0,128,211,0,192,194,2,208,128,3,160,0,7,240,255,11,52,0,13,44,0,28,29,0,56,14,0,116,180,37,88,31,208,7,52,13,0,0,253,27,0,116,0,160,228,255,30,224,11,224,11,244,30,233,248,230,0,61,0,64,147,0,0,0,0,0,61,0,0,126,0,0,167,0,128,211,0,192,194,2,208,128,3,160,0,7,240,255,11,52,0,13,44,0,28,29,0,56,14,0,116,0,0,0,0,24,0,0,28,0,0,0,0,192,3,160,10,36,28,0,0,0,0,253,27,0,116,0,160,228,255,30,224,11,224,11,244,30,233,248,230,0,0,144,1,208,1,0,0,0,160,0,0,40,0,128,130,1,0,190,0,0,0,0,0,61,0,0,126,0,0,167,0,128,211,0,192,194,2,208,128,3,160,0,7,240,255,11,52,0,13,44,0,28,29,0,56,14,0,116,0,10,64,2,40,24,224,11,0,0,253,27,0,116,0,160,228,255,30,224,11,224,11,244,30,233,248,230,64,7,0,0,29,0,128,130,1,0,190,0,0,0,0,0,61,0,0,126,0,0,167,0,128,211,0,192,194,2,208,128,3,160,0,7,240,255,11,52,0,13,44,0,28,29,0,56,14,0,116,112,0,208,1,40,24,224,11,0,0,253,27,0,116,0,160,228,255,30,224,11,224,11,244,30,233,248,230,0,161,0,0,40,0,128,130,1,0,190,0,0,0,0,0,61,0,0,126,0,0,167,0,128,211,0,192,194,2,208,128,3,160,0,7,240,255,11,52,0,13,44,0,28,29,0,56,14,0,116,224,7,16,9,64,2,40,24,224,11,0,0,253,27,0,116,0,160,228,255,30,224,11,224,11,244,30,233,248,230,64,155,1,128,245,0,128,130,1,0,190,0,0,0,0,0,61,0,0,126,0,0,167,0,128,211,0,192,194,2,208,128,3,160,0,7,240,255,11,52,0,13,44,0,28,29,0,56,14,0,116,180,41,88,31,40,24,224,11,0,0,253,27,0,116,0,160,228,255,30,224,11,224,11,244,30,233,248,230,128,130,1,0,190,0,0,0,0,0,0,0,0,0,0,0,61,0,0,126,0,0,167,0,128,211,0,192,194,2,208,128,3,160,0,7,240,255,11,52,0,13,44,0,28,29,0,56,14,0,116,0,0,0,0,24,0,0,44,0,0,0,0,40,24,224,11,0,0,0,0,0,0,253,27,0,116,0,160,228,255,30,224,11,224,11,244,30,233,248,230,0,0,128,1,192,1,0,0,253,255,118,0,208,1,64,7,0,29,0,244,255,215,1,64,7,0,29,0,116,0,208,1,64,255,191,0,0,0,25,0,116,0,0,0,128,191,0,27,45,56,64,199,2,112,252,255,203,2,0,56,0,0,27,100,128,191,1,0,0,0,9,0,208,0,0,0,0,128,31,0,97,0,96,0,0,0,0,0,244,255,219,1,64,7,0,29,0,116,0,208,255,95,7,0,29,0,116,0,208,1,64,7,0,253,255,2,0,46,0,0,6,0,24,0,0,0,0,0,0,248,11,176,209,130,3,116,44,0,199,255,191,44,0,128,3,0,176,65,6,248,27,224,114,192,184,0,0,64,255,191,29,0,116,0,208,1,64,7,0,253,255,117,0,208,1,64,7,0,29,0,116,0,208,255,47,128,203,0,140,11,0,0,0,0,0,128,191,0,27,45,56,64,199,2,112,252,255,203,2,0,56,0,0,27,100,128,191,1,0,64,7,0,28,64,15,0,77,2,0,0,208,255,47,29,0,208,1,0,29,0,208,1,0,253,255,209,1,0,29,0,208,1,0,29,0,208,1,0,253,255,2,0,0,14,0,208,0,224,2,0,138,1,0,0,0,224,47,0,27,45,224,0,29,44,0,7,255,255,194,2,0,224,0,0,176,65,6,224,111,0,0,52,0,64,2,184,0,36,9,0,0,244,255,219,1,64,7,0,29,0,116,0,208,255,95,7,0,29,0,116,0,208,1,64,7,0,253,255,2,0,160,0,0,40,0,46,0,40,6,0,0,0,248,11,176,209,130,3,116,44,0,199,255,191,44,0,128,3,0,176,65,6,248,27,0,16,6,0,24,128,11,0,73,2,0,0,208,255,47,29,0,208,1,0,29,0,208,1,0,253,255,209,1,0,29,0,208,1,0,29,0,208,1,0,253,255,2,0,144,11,0,0,3,0,96,0,184,0,128,98,0,0,0,0,248,11,192,70,11,56,64,7,11,192,193,255,191,176,0,0,56,0,0,108,144,1,248,27,0,224,98,192,180,0,184,0,36,10,0,0,244,255,219,1,64,7,0,29,0,116,0,208,255,95,7,0,29,0,116,0,208,1,64,7,0,253,255,2,128,203,0,141,11,0,46,0,40,10,0,0,0,248,11,176,209,130,3,116,44,0,199,255,191,44,0,128,3,0,176,65,6,248,27,128,11,128,162,0,0,64,255,191,29,0,116,0,208,1,64,7,0,253,255,117,0,208,1,64,7,0,29,0,116,0,208,255,47,0,0,64,6,0,29,0,0,0,0,30,0,116,3,192,145,0,0,0,0,0,0,248,11,176,209,130,3,116,44,0,199,255,191,44,0,128,3,0,176,65,6,248,27,0,0,0,224,1,0,30,0,64,0,184,0,6,6,0,0,208,65,7,29,116,208,65,7,29,116,208,65,7,29,116,0,185,0,3,6,0,0,208,64,3,13,52,208,64,3,13,52,208,0,93,215,117,93,215,117,93,215,117,64,214,1,77,3,0,77,211,52,77,211,52,13,144,52,0,0,254,6,64,27,180,0,11,64,7,14,0,56,60,0,208,177,0,64,199,2,0,29,15,0,116,56,0,224,192,2,208,1,109,208,2,128,191,1,0,0,0,0,128,1,0,0,7,0,0,0,0,144,111,64,11,45,56,128,195,2,116,44,64,199,2,116,56,128,67,11,45,144,111,0,0,0,0,9,0,224,0,0,0,0,0,248,1,0,16,10,0,0,9,0,0,0,0,0,0,0,0,248,27,0,109,208,2,44,0,29,56,0,224,240,0,64,199,2,0,29,11,0,116,60,0,208,225,0,128,3,11,64,7,180,65,11,0,254,6,0,64,46,0,0,7,0,24,0,0,0,0,0,0,249,6,180,208,130,3,56,44,64,199,2,116,44,64,135,3,56,180,208,2,249,6,0,0,116,0,0,112,0,128,15,0,64,146,0,0,0,0,0,248,27,0,109,208,2,44,0,29,56,0,224,240,0,64,199,2,0,29,11,0,116,60,0,208,225,0,128,3,11,64,7,180,65,11,0,254,6,0,0,0,10,0,160,0,240,1,0,134,1,0,0,0,228,27,64,11,45,224,0,14,44,64,7,11,208,193,2,116,224,0,14,180,208,2,228,27,0,0,64,3,0,0,36,0,128,15,0,64,146,0,0,0,0,0,248,27,0,109,208,2,44,0,29,56,0,224,240,0,64,199,2,0,29,11,0,116,60,0,208,225,0,128,3,11,64,7,180,65,11,0,254,6,0,0,176,0,0,28,0,31,0,24,6,0,0,0,249,6,180,208,130,3,56,44,64,199,2,116,44,64,135,3,56,180,208,2,249,6,0,0,97,0,0,96,0,128,15,0,64,146,0,0,0,0,0,248,27,0,109,208,2,44,0,29,56,0,224,240,0,64,199,2,0,29,11,0,116,60,0,208,225,0,128,3,11,64,7,180,65,11,0,254,6,0,0,208,11,0,68,3,0,36,0,124,0,128,97,0,0,0,0,249,6,208,66,11,56,128,3,11,208,193,2,116,176,0,29,56,128,3,45,180,0,249,6,0,0,45,6,0,76,11,0,128,11,0,64,146,0,0,0,0,0,248,27,0,109,208,2,44,0,29,56,0,224,240,0,64,199,2,0,29,11,0,116,60,0,208,225,0,128,3,11,64,7,180,65,11,0,254,6,0,128,215,0,137,7,0,31,0,24,6,0,0,0,249,6,180,208,130,3,56,44,64,199,2,116,44,64,135,3,56,180,208,2,249,6,0,248,0,0,36,9,0,0,0,0,128,191,1,208,6,45,192,2,208,129,3,0,14,15,0,116,44,0,208,177,0,64,199,3,0,29,14,0,56,176,0,116,64,27,180,0,224,111,0,0,0,0,0,96,0,0,192,1,0,0,0,0,0,30,0,100,2,192,160,0,0,0,0,0,0,249,6,180,208,130,3,56,44,64,199,2,116,44,64,135,3,56,180,208,2,249,6,0,0,0,240,0,0,15,0,64,0,0,208,1,0,192,1,0,0,0,48,144,191,213,208,6,254,210,2,208,129,3,0,15,11,0,120,44,0,208,177,0,64,199,2,0,30,14,0,60,180,0,116,64,27,184,0,228,111,0,0,44,0,160,0,128,2,0,0,0,0,0,7,254,114,108,244,226,0,14,11,208,177,0,28,11,208,225,0,14,44,180,64,254,1,0,40,0,0,128,1,0,0,0,48,144,191,213,208,6,254,210,2,208,129,3,0,15,11,0,120,44,0,208,177,0,64,199,2,0,30,14,0,60,180,0,116,64,27,184,0,228,111,0,116,0,0,29,0,64,3,0,0,0,0,0,7,254,114,108,244,226,0,14,11,208,177,0,28,11,208,225,0,14,44,180,64,254,1,0,248,1,0,16,10,0,0,9,0,0,0,0,0,0,0,3,249,91,13,109,224,47,45,0,29,56,0,240,176,0,128,199,2,0,29,11,0,116,44,0,224,225,0,192,67,11,64,7,180,129,11,64,254,6,0,144,11,0,192,1,0,6,0,0,0,0,0,7,254,114,108,244,226,0,14,11,208,177,0,28,11,208,225,0,14,44,180,64,254,1,0,45,6,0,92,11,0,0,0,48,144,191,213,208,6,254,210,2,208,129,3,0,15,11,0,120,44,0,208,177,0,64,199,2,0,30,14,0,60,180,0,116,64,27,184,0,228,111,0,240,53,64,226,1,0,0,0,0,112,224,47,199,70,47,14,224,176,0,29,11,192,177,0,29,14,224,192,66,11,228,31,0,0,0,0,3,249,91,13,109,224,47,45,0,29,56,0,240,176,0,128,199,2,0,29,11,0,116,44,0,224,225,0,192,67,11,64,7,180,129,11,64,254,6,0,0,0,0,0,6,0,0,28,0,0,0,0,0,0,0,7,254,114,108,244,226,0,14,11,208,177,0,28,11,208,225,0,14,44,180,64,254,1,0,0,0,36,0,128,3,0,0,0,14,0,238,0,224,14,0,238,0,224,14,0,238,0,224,14,0,238,0,224,29,0,222,2,176,120,144,3,249,11,0,0,0,144,0,0,14,0,0,0,14,208,57,64,231,0,157,3,116,14,208,57,64,215,1,30,11,122,228,215,1,0,0,36,0,224,0,0,0,0,64,46,0,0,3,0,24,0,0,0,0,0,224,0,224,14,0,238,0,224,14,0,238,0,224,14,0,238,0,224,14,0,222,1,224,45,0,139,7,57,144,191,0,144,11,0,112,0,96,0,0,0,0,0,56,64,231,0,157,3,116,14,208,57,64,231,0,93,7,120,44,232,145,95,7,0,40,0,0,40,0,0,0,0,152,3,128,99,14,0,254,57,0,56,224,0,224,128,3,128,3,14,0,14,56,0,56,224,0,224,64,7,192,3,29,0,11,224,65,14,0,249,11,0,0,44,0,128,2,0,40,0,0,0,0,0,0,152,3,116,230,0,253,56,64,7,14,208,129,3,116,208,0,29,116,128,7,44,232,1,249,117,0,64,7,0,0,52,0,0,0,0,152,3,128,99,14,0,254,57,0,56,224,0,224,128,3,128,3,14,0,14,56,0,56,224,0,224,64,7,192,3,29,0,11,224,65,14,0,249,11,0,116,0,0,116,0,0,52,0,0,0,0,0,0,152,3,116,230,0,253,56,64,7,14,208,129,3,116,208,0,29,116,128,7,44,232,1,249,117,0,64,46,0,0,192,0,0,128,1,0,0,0,0,0,0,128,57,0,56,230,0,224,159,3,128,3,14,0,14,56,0,56,224,0,224,128,3,128,3,14,0,14,116,0,60,208,1,176,0,30,228,0,144,191,0,0,144,11,0,0,7,0,96,0,0,0,0,0,0,152,3,116,230,0,253,56,64,7,14,208,129,3,116,208,0,29,116,128,7,44,232,1,249,117,0,128,215,0,64,226,1,0,0,0,152,3,128,99,14,0,254,57,0,56,224,0,224,128,3,128,3,14,0,14,56,0,56,224,0,224,64,7,192,3,29,0,11,224,65,14,0,249,11,0,224,49,0,137,7,0,0,0,0,0,96,14,208,153,3,244,227,0,29,56,64,7,14,208,65,3,116,208,1,30,176,160,7,228,215,1,0,0,128,57,0,56,230,0,224,159,3,128,3,14,0,14,56,0,56,224,0,224,128,3,128,3,14,0,14,116,0,60,208,1,176,0,30,228,0,144,191,0,0,0,0,0,144,0,0,128,3,0,0,0,0,0,0,0,152,3,116,230,0,253,56,64,7,14,208,129,3,116,208,0,29,116,128,7,44,232,1,249,117,0,0,0,0,9,0,128,3,0,0,0,0,64,7,0,64,3,0,0,0,56,0,56,44,64,7,45,176,0,30,14,0,239,1,64,47,0,128,3,0,224,0,0,56,0,0,14,0,128,3,0,224,0,0,160,0,0,28,0,0,7,0,0,0,0,0,208,1,116,44,128,67,3,44,176,224,1,14,11,208,117,0,168,3,64,47,0,240,1,0,15,0,116,0,128,3,128,31,0,14,0,14,11,208,65,11,44,128,135,3,192,123,0,208,11,0,224,0,0,56,0,0,14,0,128,3,0,224,0,0,56,0,0,0,0,64,2,0,224,0,0,0,0,29,64,199,2,56,52,192,2,11,30,224,176,0,93,7,128,58,0,244,2,0,31,0,240,0,64,151,0,56,13,248,1,0,64,46,0,0,12,0,128,0,0,0,0,0,0,128,3,128,195,2,116,208,2,11,224,225,0,240,30,0,244,2,0,56,0,0,14,0,128,3,0,224,0,0,56,0,0,14,0,64,47,0,68,3,0,9,0,0,0,0,0,208,1,116,44,128,67,3,44,176,224,1,14,11,208,117,0,168,3,64,47,0,240,1,0,15,0,116,0,128,3,128,31,0,192,215,0,100,30,0,0,0,56,0,56,44,64,7,45,176,0,30,14,0,239,1,64,47,0,128,3,0,224,0,0,56,0,0,14,0,128,3,0,224,0,0,128,215,0,137,7,0,0,0,0,0,29,64,199,2,56,52,192,2,11,30,224,176,0,93,7,128,58,0,244,2,0,31,0,240,0,64,7,0,56,0,248,1,0,253,191,253,255,255,255,1,36,215,121,60,203,37,36,12,135,211,177,120,44,60,29,139,215,161,36,28,44,208,1,14,11,116,128,3,0,64,7,0,208,1,192,255,2,0,29,144,95,7,45,232,129,3,120,176,0,29,44,64,7,11,208,129,3,120,208,66,30,144,95,7,0,0,0,252,15,0
};
#define LYB_ASC 16
#define LYB_N 421
static const LyGlyph LYB_G[LYB_N] PROGMEM = {
{0x0020,6,0,0,0,0,0},{0x0021,8,4,12,2,12,0},{0x0022,9,7,5,1,12,12},{0x0023,14,13,12,1,12,21},{0x0024,12,10,16,1,13,60},{0x0025,17,17,12,0,12,100},{0x0026,15,14,12,1,12,151},{0x0027,5,3,5,1,12,193},{0x0028,8,6,15,1,13,197},{0x0029,8,6,15,1,13,220},{0x002A,9,9,8,0,12,243},{0x002B,14,12,10,1,10,261},{0x002C,6,5,6,0,3,291},{0x002D,7,7,2,0,6,299},{0x002E,6,4,3,1,3,303},{0x002F,6,7,14,0,12,306},{0x0030,12,11,12,0,12,331},{0x0031,12,10,12,1,12,364},{0x0032,12,10,12,1,12,394},{0x0033,12,10,12,1,12,424},{0x0034,12,12,12,0,12,454},{0x0035,12,10,12,1,12,490},{0x0036,12,10,12,1,12,520},{0x0037,12,10,12,1,12,550},{0x0038,12,10,12,1,12,580},{0x0039,12,11,12,0,12,610},{0x003A,7,4,9,1,9,643},{0x003B,7,4,12,1,9,652},{0x003C,14,12,10,1,10,664},{0x003D,14,12,6,1,8,694},{0x003E,14,12,10,1,10,712},{0x003F,10,8,12,1,12,742},{0x0040,17,15,15,1,12,766},{0x0041,13,14,12,0,12,823},{0x0042,13,11,12,1,12,865},{0x0043,12,12,12,0,12,898},{0x0044,14,13,12,1,12,934},{0x0045,12,10,12,1,12,973},{0x0046,12,10,12,1,12,1003},{0x0047,14,13,12,0,12,1033},{0x0048,14,12,12,1,12,1072},{0x0049,6,4,12,1,12,1108},{0x004A,6,6,15,-1,12,1120},{0x004B,13,13,12,1,12,1143},{0x004C,11,10,12,1,12,1182},{0x004D,17,15,12,1,12,1212},{0x004E,14,12,12,1,12,1257},{0x004F,14,14,12,0,12,1293},{0x0050,12,11,12,1,12,1335},{0x0051,14,14,14,0,12,1368},{0x0052,13,12,12,1,12,1417},{0x0053,12,10,12,1,12,1453},{0x0054,12,12,12,0,12,1483},{0x0055,14,12,12,1,12,1519},{0x0056,13,14,12,0,12,1555},{0x0057,19,19,12,0,12,1597},{0x0058,13,13,12,0,12,1654},{0x0059,12,14,12,-1,12,1693},{0x005A,12,12,12,0,12,1735},{0x005B,8,6,15,1,13,1771},{0x005C,6,7,14,0,12,1794},{0x005D,8,6,15,1,13,1819},{0x005E,14,12,5,1,12,1842},{0x005F,8,9,2,0,-2,1857},{0x0060,8,6,3,0,14,1862},{0x0061,11,11,9,0,9,1867},{0x0062,12,11,13,1,13,1892},{0x0063,10,9,9,0,9,1928},{0x0064,12,11,13,0,13,1949},{0x0065,12,11,9,0,9,1985},{0x0066,7,8,13,0,13,2010},{0x0067,12,11,13,0,9,2036},{0x0068,12,10,13,1,13,2072},{0x0069,6,4,13,1,13,2105},{0x006A,6,6,17,-1,13,2118},{0x006B,11,11,13,1,13,2144},{0x006C,6,4,13,1,13,2180},{0x006D,18,16,9,1,9,2193},{0x006E,12,10,9,1,9,2229},{0x006F,12,11,9,0,9,2252},{0x0070,12,11,13,1,9,2277},{0x0071,12,11,13,0,9,2313},{0x0072,8,8,9,1,9,2349},{0x0073,10,10,9,0,9,2367},{0x0074,8,8,12,0,12,2390},{0x0075,12,10,9,1,9,2414},{0x0076,11,11,9,0,9,2437},{0x0077,16,16,9,0,9,2462},{0x0078,11,11,9,0,9,2498},{0x0079,11,11,13,0,9,2523},{0x007A,10,10,9,0,9,2559},{0x007B,12,8,16,2,13,2582},{0x007C,6,3,17,2,13,2614},{0x007D,12,8,16,2,13,2627},{0x007E,14,12,5,1,8,2659},{0x00A0,6,0,0,0,0,2674},{0x00A1,8,4,12,2,9,2674},{0x00A2,12,9,14,1,11,2686},{0x00A3,12,10,12,1,12,2718},{0x00A4,11,11,9,0,10,2748},{0x00A5,12,12,12,0,12,2773},{0x00A6,6,3,15,2,12,2809},{0x00A7,8,9,14,0,12,2821},{0x00A8,8,6,2,1,13,2853},{0x00A9,17,13,12,2,12,2856},{0x00AA,10,8,10,1,12,2895},{0x00AB,11,9,8,1,9,2915},{0x00AC,14,12,5,1,8,2933},{0x00AD,0,0,0,0,0,2948},{0x00AE,17,13,12,2,12,2948},{0x00AF,8,6,2,1,13,2987},{0x00B0,8,6,6,1,13,2990},{0x00B1,14,12,11,1,11,2999},{0x00B2,7,7,7,0,12,3032},{0x00B3,7,7,7,0,12,3045},{0x00B4,8,5,3,3,14,3058},{0x00B5,13,11,13,1,9,3062},{0x00B6,11,9,14,1,12,3098},{0x00B7,6,4,3,1,8,3130},{0x00B8,8,4,3,2,0,3133},{0x00B9,7,6,7,1,12,3136},{0x00BA,10,9,10,0,12,3147},{0x00BB,11,9,8,1,9,3170},{0x00BC,18,17,13,0,12,3188},{0x00BD,18,17,13,0,12,3244},{0x00BE,18,17,13,0,12,3300},{0x00BF,10,8,13,1,9,3356},{0x00C0,13,14,15,0,15,3382},{0x00C1,13,14,15,0,15,3435},{0x00C2,13,14,15,0,15,3488},{0x00C3,13,14,16,0,16,3541},{0x00C4,13,14,16,0,16,3597},{0x00C5,13,14,16,0,16,3653},{0x00C6,18,18,12,0,12,3709},{0x00C7,12,12,15,0,12,3763},{0x00C8,12,10,15,1,15,3808},{0x00C9,12,10,15,1,15,3846},{0x00CA,12,10,15,1,15,3884},{0x00CB,12,10,16,1,16,3922},{0x00CC,6,5,15,0,15,3962},{0x00CD,6,5,15,1,15,3981},{0x00CE,6,7,15,0,15,4000},{0x00CF,6,6,16,0,16,4027},{0x00D0,14,14,12,0,12,4051},{0x00D1,14,12,16,1,16,4093},{0x00D2,14,14,15,0,15,4141},{0x00D3,14,14,15,0,15,4194},{0x00D4,14,14,15,0,15,4247},{0x00D5,14,14,16,0,16,4300},{0x00D6,14,14,16,0,16,4356},{0x00D7,14,11,10,2,10,4412},{0x00D8,14,14,14,0,13,4440},{0x00D9,14,12,15,1,15,4489},{0x00DA,14,12,15,1,15,4534},{0x00DB,14,12,15,1,15,4579},{0x00DC,14,12,16,1,16,4624},{0x00DD,12,14,15,-1,15,4672},{0x00DE,13,11,12,1,12,4725},{0x00DF,12,11,13,1,13,4758},{0x00E0,11,11,14,0,14,4794},{0x00E1,11,11,14,0,14,4833},{0x00E2,11,11,14,0,14,4872},{0x00E3,11,11,14,0,14,4911},{0x00E4,11,11,13,0,13,4950},{0x00E5,11,11,15,0,15,4986},{0x00E6,18,17,9,0,9,5028},{0x00E7,10,9,12,0,9,5067},{0x00E8,12,11,14,0,14,5094},{0x00E9,12,11,14,0,14,5133},{0x00EA,12,11,14,0,14,5172},{0x00EB,12,11,13,0,13,5211},{0x00EC,6,6,14,-1,14,5247},{0x00ED,6,6,14,1,14,5268},{0x00EE,6,7,14,-1,14,5289},{0x00EF,6,6,13,0,13,5314},{0x00F0,12,11,13,0,13,5334},{0x00F1,12,10,14,1,14,5370},{0x00F2,12,11,14,0,14,5405},{0x00F3,12,11,14,0,14,5444},{0x00F4,12,11,14,0,14,5483},{0x00F5,12,11,14,0,14,5522},{0x00F6,12,11,13,0,13,5561},{0x00F7,14,12,10,1,10,5597},{0x00F8,12,11,11,0,10,5627},{0x00F9,12,10,14,1,14,5658},{0x00FA,12,10,14,1,14,5693},{0x00FB,12,10,14,1,14,5728},{0x00FC,12,10,13,1,13,5763},{0x00FD,11,11,18,0,14,5796},{0x00FE,12,11,17,1,13,5846},{0x00FF,11,11,17,0,13,5893},{0x0100,13,14,16,0,16,5940},{0x0101,11,11,13,0,13,5996},{0x0102,13,14,16,0,16,6032},{0x0103,11,11,13,0,13,6088},{0x0104,13,14,15,0,12,6124},{0x0105,11,11,12,0,9,6177},{0x0106,12,12,15,0,15,6210},{0x0107,10,10,14,0,14,6255},{0x0108,12,12,15,0,15,6290},{0x0109,10,10,14,0,14,6335},{0x010A,12,12,16,0,16,6370},{0x010B,10,9,14,0,14,6418},{0x010C,12,12,15,0,15,6450},{0x010D,10,10,14,0,14,6495},{0x010E,14,13,15,1,15,6530},{0x010F,12,15,13,0,13,6579},{0x0110,14,14,12,0,12,6628},{0x0111,12,13,13,0,13,6670},{0x0112,12,10,16,1,16,6713},{0x0113,12,11,13,0,13,6753},{0x0114,12,10,15,1,15,6789},{0x0115,12,11,13,0,13,6827},{0x0116,12,10,16,1,16,6863},{0x0117,12,11,14,0,14,6903},{0x0118,12,10,15,1,12,6942},{0x0119,12,11,12,0,9,6980},{0x011A,12,10,15,1,15,7013},{0x011B,12,11,14,0,14,7051},{0x011C,14,13,15,0,15,7090},{0x011D,12,11,18,0,14,7139},{0x011E,14,13,15,0,15,7189},{0x011F,12,11,17,0,13,7238},{0x0120,14,13,16,0,16,7285},{0x0121,12,11,18,0,14,7337},{0x0122,14,13,16,0,12,7387},{0x0123,12,11,16,0,12,7439},{0x0124,14,12,15,1,15,7483},{0x0125,12,12,15,-1,15,7528},{0x0126,17,14,12,1,12,7573},{0x0127,13,12,13,1,13,7615},{0x0128,6,7,16,0,16,7654},{0x0129,6,6,14,0,14,7682},{0x012A,6,6,16,0,16,7703},{0x012B,6,6,13,0,13,7727},{0x012C,6,6,15,0,15,7747},{0x012D,6,6,13,0,13,7770},{0x012E,6,6,15,1,12,7790},{0x012F,6,5,16,1,13,7813},{0x0130,6,4,16,1,16,7833},{0x0131,6,4,9,1,9,7849},{0x0132,13,11,15,1,12,7858},{0x0133,12,10,17,1,13,7900},{0x0134,6,8,18,-1,15,7943},{0x0135,6,7,18,-1,14,7979},{0x0136,13,13,15,1,12,8011},{0x0137,11,11,16,1,13,8060},{0x0138,11,11,9,1,9,8104},{0x0139,11,10,15,1,15,8129},{0x013A,6,5,16,1,16,8167},{0x013B,11,10,15,1,12,8187},{0x013C,6,4,16,1,13,8225},{0x013D,11,10,12,1,12,8241},{0x013E,8,8,13,1,13,8271},{0x013F,11,10,12,1,12,8297},{0x0140,9,8,13,1,13,8327},{0x0141,11,12,12,-1,12,8353},{0x0142,6,8,13,-1,13,8389},{0x0143,14,12,15,1,15,8415},{0x0144,12,10,14,1,14,8460},{0x0145,14,12,15,1,12,8495},{0x0146,12,10,12,1,9,8540},{0x0147,14,12,15,1,15,8570},{0x0148,12,10,14,1,14,8615},{0x0149,17,16,12,0,12,8650},{0x014A,14,12,15,1,12,8698},{0x014B,12,10,13,1,9,8743},{0x014C,14,14,16,0,16,8776},{0x014D,12,11,13,0,13,8832},{0x014E,14,14,15,0,15,8868},{0x014F,12,11,13,0,13,8921},{0x0150,14,14,15,0,15,8957},{0x0151,12,11,13,0,13,9010},{0x0152,20,19,14,0,13,9046},{0x0153,19,18,9,0,9,9113},{0x0154,13,12,15,1,15,9154},{0x0155,8,8,14,1,14,9199},{0x0156,13,12,15,1,12,9227},{0x0157,8,8,12,1,9,9272},{0x0158,13,12,15,1,15,9296},{0x0159,8,8,14,1,14,9341},{0x015A,12,10,15,1,15,9369},{0x015B,10,10,14,0,14,9407},{0x015C,12,10,15,1,15,9442},{0x015D,10,10,14,0,14,9480},{0x015E,12,10,15,1,12,9515},{0x015F,10,10,12,0,9,9553},{0x0160,12,10,15,1,15,9583},{0x0161,10,10,14,0,14,9621},{0x0162,12,12,15,0,12,9656},{0x0163,8,8,15,0,12,9701},{0x0164,12,12,15,0,15,9731},{0x0165,8,9,13,0,13,9776},{0x0166,12,12,12,0,12,9806},{0x0167,8,8,12,0,12,9842},{0x0168,14,12,16,1,16,9866},{0x0169,12,10,14,1,14,9914},{0x016A,14,12,16,1,16,9949},{0x016B,12,10,13,1,13,9997},{0x016C,14,12,15,1,15,10030},{0x016D,12,10,13,1,13,10075},{0x016E,14,12,16,1,16,10108},{0x016F,12,10,15,1,15,10156},{0x0170,14,12,15,1,15,10194},{0x0171,12,10,13,1,13,10239},{0x0172,14,12,15,1,12,10272},{0x0173,12,12,12,1,9,10317},{0x0174,19,19,15,0,15,10353},{0x0175,16,16,14,0,14,10425},{0x0176,12,14,15,-1,15,10481},{0x0177,11,11,18,0,14,10534},{0x0178,12,14,16,-1,16,10584},{0x0179,12,12,15,0,15,10640},{0x017A,10,10,14,0,14,10685},{0x017B,12,12,16,0,16,10720},{0x017C,10,10,14,0,14,10768},{0x017D,12,12,15,0,15,10803},{0x017E,10,10,14,0,14,10848},{0x017F,7,8,13,0,13,10883},{0x01A0,15,15,14,0,14,10909},{0x01A1,12,13,11,0,11,10962},{0x01AF,14,14,14,1,14,10998},{0x01B0,12,12,11,1,11,11047},{0x1EA0,13,14,16,0,12,11080},{0x1EA1,11,11,13,0,9,11136},{0x1EA2,13,14,17,0,17,11172},{0x1EA3,11,11,15,0,15,11232},{0x1EA4,13,14,17,0,17,11274},{0x1EA5,11,11,14,0,14,11334},{0x1EA6,13,14,17,0,17,11373},{0x1EA7,11,11,14,0,14,11433},{0x1EA8,13,14,17,0,17,11472},{0x1EA9,11,12,16,0,16,11532},{0x1EAA,13,14,17,0,17,11580},{0x1EAB,11,11,15,0,15,11640},{0x1EAC,13,14,19,0,15,11682},{0x1EAD,11,11,18,0,14,11749},{0x1EAE,13,14,17,0,17,11799},{0x1EAF,11,11,14,0,14,11859},{0x1EB0,13,14,17,0,17,11898},{0x1EB1,11,11,14,0,14,11958},{0x1EB2,13,14,17,0,17,11997},{0x1EB3,11,11,17,0,17,12057},{0x1EB4,13,14,17,0,17,12104},{0x1EB5,11,11,15,0,15,12164},{0x1EB6,13,14,20,0,16,12206},{0x1EB7,11,11,17,0,13,12276},{0x1EB8,12,10,16,1,12,12323},{0x1EB9,12,11,13,0,9,12363},{0x1EBA,12,10,17,1,17,12399},{0x1EBB,12,11,15,0,15,12442},{0x1EBC,12,10,16,1,16,12484},{0x1EBD,12,11,14,0,14,12524},{0x1EBE,12,11,17,1,17,12563},{0x1EBF,12,12,14,0,14,12610},{0x1EC0,12,10,17,1,17,12652},{0x1EC1,12,11,14,0,14,12695},{0x1EC2,12,11,17,1,17,12734},{0x1EC3,12,12,16,0,16,12781},{0x1EC4,12,10,17,1,17,12829},{0x1EC5,12,11,15,0,15,12872},{0x1EC6,12,10,19,1,15,12914},{0x1EC7,12,11,18,0,14,12962},{0x1EC8,6,5,17,1,17,13012},{0x1EC9,6,6,15,0,15,13034},{0x1ECA,6,4,16,1,12,13057},{0x1ECB,6,4,17,1,13,13073},{0x1ECC,14,14,16,0,12,13090},{0x1ECD,12,11,13,0,9,13146},{0x1ECE,14,14,17,0,17,13182},{0x1ECF,12,11,15,0,15,13242},{0x1ED0,14,14,17,0,17,13284},{0x1ED1,12,12,14,0,14,13344},{0x1ED2,14,14,17,0,17,13386},{0x1ED3,12,11,14,0,14,13446},{0x1ED4,14,14,17,0,17,13485},{0x1ED5,12,12,16,0,16,13545},{0x1ED6,14,14,17,0,17,13593},{0x1ED7,12,11,15,0,15,13653},{0x1ED8,14,14,19,0,15,13695},{0x1ED9,12,11,18,0,14,13762},{0x1EDA,15,15,15,0,15,13812},{0x1EDB,12,13,14,0,14,13869},{0x1EDC,15,15,15,0,15,13915},{0x1EDD,12,13,14,0,14,13972},{0x1EDE,15,15,17,0,17,14018},{0x1EDF,12,13,15,0,15,14082},{0x1EE0,15,15,16,0,16,14131},{0x1EE1,12,13,14,0,14,14191},{0x1EE2,15,15,18,0,14,14237},{0x1EE3,12,13,15,0,11,14305},{0x1EE4,14,12,16,1,12,14354},{0x1EE5,12,10,13,1,9,14402},{0x1EE6,14,12,17,1,17,14435},{0x1EE7,12,10,15,1,15,14486},{0x1EE8,14,14,15,1,15,14524},{0x1EE9,12,12,14,1,14,14577},{0x1EEA,14,14,15,1,15,14619},{0x1EEB,12,12,14,1,14,14672},{0x1EEC,14,14,17,1,17,14714},{0x1EED,12,12,15,1,15,14774},{0x1EEE,14,14,16,1,16,14819},{0x1EEF,12,12,14,1,14,14875},{0x1EF0,14,14,18,1,14,14917},{0x1EF1,12,12,15,1,11,14980},{0x1EF2,12,14,15,-1,15,15025},{0x1EF3,11,11,18,0,14,15078},{0x1EF4,12,14,16,-1,12,15128},{0x1EF5,11,11,13,0,9,15184},{0x1EF6,12,14,17,-1,17,15220},{0x1EF7,11,11,19,0,15,15280},{0x1EF8,12,14,16,-1,16,15333},{0x1EF9,11,11,18,0,14,15389},{0x2013,8,8,2,0,6,15439},{0x2014,17,17,2,0,6,15443},{0x2018,6,5,5,1,12,15452},{0x2019,6,4,5,1,12,15459},{0x201C,11,9,5,1,12,15464},{0x201D,11,9,5,1,12,15476},{0x2026,17,15,3,1,3,15488},{0x20AB,12,12,16,0,13,15500},
};
static const uint8_t LYB_D[15548] PROGMEM = {
126,126,126,126,126,126,61,61,0,126,126,126,45,94,139,215,226,181,120,45,30,0,29,29,0,56,120,0,240,240,0,255,255,63,252,255,255,0,14,30,0,60,60,192,255,255,15,255,255,63,128,135,7,0,15,15,0,45,44,0,0,10,0,160,0,160,175,192,255,63,126,74,226,163,0,253,27,128,255,47,64,255,7,160,188,26,218,235,255,127,228,191,1,160,0,0,10,0,160,0,224,11,128,3,240,180,128,7,208,194,67,11,64,11,15,14,0,45,60,29,0,240,180,44,190,0,190,56,30,15,0,116,60,120,0,176,240,224,1,224,193,131,7,208,2,30,15,192,3,224,11,64,191,1,0,254,63,0,240,67,2,0,63,0,0,224,11,0,128,255,2,31,189,190,244,241,131,239,15,63,224,127,224,11,253,3,252,255,191,0,254,154,47,109,219,182,45,208,7,47,244,129,15,188,208,7,125,224,7,125,208,7,188,128,15,244,1,47,208,7,61,192,11,248,0,47,240,3,62,224,7,126,224,7,62,240,3,47,248,192,11,61,0,64,3,36,13,210,187,31,248,11,224,47,244,238,151,52,8,208,0,0,60,0,0,60,0,0,60,0,0,60,0,253,255,127,253,255,127,0,60,0,0,60,0,0,60,0,0,60,0,244,210,75,47,125,184,240,0,252,15,255,3,189,189,189,0,14,192,2,116,0,14,192,2,116,0,30,192,3,180,0,30,192,3,180,0,30,192,3,0,64,190,1,248,255,66,47,253,241,7,189,252,64,63,63,208,207,15,244,243,3,253,252,65,47,189,244,7,254,191,0,249,6,228,63,192,255,3,88,63,0,244,3,64,63,0,244,3,64,63,0,244,3,64,63,0,244,3,252,255,203,255,191,228,111,224,255,31,30,248,19,0,127,0,240,3,64,47,0,253,0,244,3,224,11,192,47,0,254,255,231,255,127,228,111,208,255,47,25,248,3,0,63,0,248,2,254,11,224,255,1,64,127,0,224,103,64,127,255,255,130,254,6,0,248,7,0,253,7,64,255,7,192,231,7,224,226,7,244,224,7,124,224,7,253,255,63,253,255,63,0,224,7,0,224,7,0,224,7,253,255,210,255,47,125,0,208,7,0,253,111,208,255,47,25,244,7,0,190,0,224,171,65,127,254,255,66,254,6,128,191,65,255,63,252,65,226,7,0,190,190,240,255,127,255,224,251,11,253,190,208,223,15,190,248,255,3,249,11,255,255,247,255,127,0,240,3,128,47,0,252,1,208,11,0,127,0,244,2,192,31,0,189,0,224,7,64,63,0,228,191,208,255,63,190,240,231,7,126,189,240,71,255,31,248,255,225,11,126,63,208,251,11,190,253,255,71,254,27,128,191,1,253,255,129,31,253,240,3,126,252,128,47,127,244,75,255,255,66,190,190,0,128,31,25,248,66,255,63,64,190,1,252,252,252,0,0,0,252,252,252,252,252,252,0,0,0,252,252,252,125,46,30,0,0,100,0,128,127,0,249,31,228,191,1,253,6,0,253,6,0,228,191,1,0,249,31,0,128,127,0,0,100,253,255,127,253,255,127,0,0,0,0,0,0,253,255,127,253,255,127,25,0,0,253,6,0,228,127,0,0,253,27,0,144,127,0,144,127,0,249,27,228,127,0,253,6,0,25,0,0,232,27,254,127,6,190,0,189,0,127,192,47,224,7,240,3,0,0,240,3,240,3,240,3,0,249,27,0,224,255,127,0,111,64,126,224,2,0,61,45,244,58,157,67,255,15,171,240,209,131,46,60,240,176,10,31,125,158,67,255,255,210,66,175,27,224,2,0,0,240,6,164,0,224,255,47,0,144,191,1,0,0,254,2,0,240,63,0,64,255,7,0,248,189,0,192,143,31,0,125,244,2,224,3,63,64,255,255,7,248,255,191,192,15,128,15,189,0,248,226,7,64,63,253,191,65,255,255,210,11,253,244,2,127,189,208,79,255,255,209,255,191,244,2,126,189,64,111,47,224,219,255,255,245,255,27,0,249,27,208,255,127,240,27,100,248,3,0,252,1,0,252,1,0,252,1,0,252,1,0,248,3,0,240,27,100,208,255,127,0,249,27,253,191,1,244,255,127,208,11,249,71,47,128,47,189,0,253,244,2,240,215,11,192,95,47,64,63,189,0,190,244,66,254,209,255,255,65,255,111,0,253,255,215,255,127,189,0,208,11,0,189,0,208,255,63,253,255,211,11,0,189,0,208,11,0,253,255,215,255,127,253,255,215,255,127,189,0,208,11,0,189,0,208,255,63,253,255,211,11,0,189,0,208,11,0,189,0,208,11,0,0,249,111,64,255,255,7,191,65,25,190,0,0,252,1,0,240,7,253,203,31,244,47,127,0,189,248,3,244,194,111,208,11,253,255,47,64,254,26,189,0,190,189,0,190,189,0,190,189,0,190,189,0,190,253,255,191,253,255,191,189,0,190,189,0,190,189,0,190,189,0,190,189,0,190,189,189,189,189,189,189,189,189,189,189,189,189,208,11,189,208,11,189,208,11,189,208,11,189,208,11,189,208,11,190,244,247,63,175,0,189,64,191,244,66,191,208,75,127,64,111,127,0,253,127,0,244,127,0,208,255,3,64,255,63,0,189,252,3,244,130,127,208,11,248,71,47,128,127,189,0,208,11,0,189,0,208,11,0,189,0,208,11,0,189,0,208,11,0,189,0,208,11,0,253,255,215,255,127,253,3,240,95,255,1,253,215,191,128,255,245,63,244,127,189,47,174,95,111,207,231,215,203,255,248,245,226,47,126,189,244,131,95,47,184,224,215,11,0,248,245,2,0,126,253,1,189,253,3,189,253,7,189,253,15,189,189,47,189,189,61,189,189,188,189,189,244,190,189,224,191,189,208,191,189,128,191,189,64,191,0,250,27,0,253,255,11,244,11,253,130,47,64,63,252,1,240,199,31,0,190,252,1,224,203,31,0,127,248,2,244,67,191,208,47,208,255,191,0,160,191,1,253,191,66,255,255,211,11,253,245,2,190,189,128,111,47,244,215,255,255,244,255,11,189,0,64,47,0,208,11,0,244,2,0,0,250,27,0,253,255,11,244,11,253,130,47,64,63,252,1,240,199,31,0,190,252,1,224,203,31,0,127,248,2,244,67,191,208,47,208,255,191,0,160,255,1,0,0,127,0,0,128,31,253,191,1,253,255,11,189,224,15,189,192,15,189,192,15,189,224,11,253,255,2,253,255,2,189,224,11,189,192,31,189,128,63,189,0,127,224,191,194,255,127,190,64,230,7,0,254,5,208,255,27,228,255,7,144,255,0,208,175,1,190,254,255,151,254,27,255,255,191,255,255,191,0,126,0,0,126,0,0,126,0,0,126,0,0,126,0,0,126,0,0,126,0,0,126,0,0,126,0,0,126,0,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,253,0,63,252,129,47,244,255,31,144,255,2,126,0,244,211,15,128,47,252,1,252,128,47,208,11,244,3,126,0,126,244,3,208,139,47,0,252,252,1,128,239,11,0,244,127,0,0,255,3,0,224,47,0,189,64,63,192,15,63,224,31,244,195,31,248,11,189,224,7,239,130,31,244,210,247,240,3,252,180,124,252,0,127,30,110,47,128,223,135,235,7,208,255,208,255,0,240,47,240,63,0,252,11,248,11,0,254,1,254,1,253,1,252,209,15,248,2,190,248,2,240,247,7,64,255,7,0,248,11,0,224,63,0,224,255,2,208,223,31,192,31,253,128,47,224,75,63,0,127,248,2,244,67,127,192,31,208,15,190,0,248,246,3,0,255,31,0,208,191,0,0,248,3,0,64,47,0,0,244,2,0,64,47,0,0,244,2,0,64,47,0,252,255,127,252,255,127,0,192,63,0,224,15,0,248,7,0,253,1,64,191,0,208,47,0,240,15,0,248,7,0,253,255,191,253,255,191,254,235,191,126,224,7,126,224,7,126,224,7,126,224,7,126,224,7,126,224,191,254,11,15,128,7,208,2,240,0,120,0,45,0,15,128,7,208,1,176,0,56,0,29,0,11,128,3,255,247,127,224,7,126,224,7,126,224,7,126,224,7,126,224,7,126,224,247,127,255,7,0,189,0,64,255,1,192,235,7,240,66,31,120,0,61,255,255,254,255,11,184,0,30,128,3,244,191,1,253,255,2,0,253,128,255,63,248,255,79,127,240,211,15,254,240,191,63,224,203,15,126,0,128,31,0,224,7,0,248,1,0,126,249,129,239,255,225,31,253,248,2,126,126,128,159,47,224,231,31,253,248,254,31,126,249,1,128,191,209,255,143,111,36,63,0,253,0,240,3,128,111,36,253,255,128,191,1,0,64,47,0,208,11,0,244,2,0,189,144,95,47,253,239,203,47,253,242,3,189,253,64,47,63,208,203,47,253,210,255,190,144,95,47,128,191,1,253,255,130,31,248,241,255,191,253,255,47,63,0,192,47,144,209,255,127,128,191,6,128,191,224,191,240,3,244,2,254,127,254,127,244,2,244,2,244,2,244,2,244,2,244,2,244,2,144,95,47,253,239,203,47,253,242,3,189,253,64,47,63,208,203,47,253,210,255,190,144,95,47,0,224,11,6,253,192,255,31,144,191,1,126,0,224,7,0,126,0,224,7,0,126,249,225,251,127,254,225,235,11,189,126,208,235,7,189,126,208,235,7,189,126,208,11,126,126,126,0,126,126,126,126,126,126,126,126,126,224,7,126,224,7,0,224,7,126,224,7,126,224,7,126,224,7,126,224,7,126,240,231,47,190,0,126,0,128,31,0,224,7,0,248,1,0,126,224,139,31,190,224,231,11,248,127,0,254,31,128,239,31,224,215,31,248,209,31,126,208,31,126,126,126,126,126,126,126,126,126,126,126,126,126,126,189,224,11,190,255,250,63,254,241,31,127,190,224,11,126,126,224,7,126,126,224,7,126,126,224,7,126,126,224,7,126,126,224,7,126,126,249,225,251,127,254,225,235,11,189,126,208,235,7,189,126,208,235,7,189,126,208,11,128,191,1,253,255,194,47,248,242,3,253,253,64,63,63,208,207,47,248,210,255,47,128,191,1,126,249,129,239,255,225,31,253,248,2,126,126,128,159,47,224,231,31,253,248,254,31,126,249,129,31,0,224,7,0,248,1,0,126,0,0,144,95,47,253,239,203,47,253,242,3,189,253,64,47,63,208,203,47,253,210,255,190,144,95,47,0,208,11,0,244,2,0,189,0,64,47,126,121,190,127,254,1,190,0,126,0,126,0,126,0,126,0,126,0,224,111,192,255,47,188,144,194,95,0,228,255,1,80,63,24,224,199,255,63,164,191,0,244,2,244,2,244,2,254,191,254,191,244,2,244,2,244,2,244,2,244,2,240,127,144,127,126,208,235,7,189,126,208,235,7,189,126,208,235,7,189,190,244,219,255,190,228,215,11,126,64,47,47,224,135,15,188,208,75,31,240,227,3,248,189,0,252,31,0,254,2,64,127,0,189,224,7,63,252,224,7,47,248,240,75,31,244,181,143,15,244,122,222,15,240,123,237,11,224,63,253,7,208,47,252,3,192,31,248,2,253,192,31,189,248,1,190,47,0,255,2,64,127,0,240,63,0,190,47,224,135,47,189,128,31,126,64,47,47,224,135,31,188,208,75,31,224,227,3,244,190,0,252,31,0,254,3,0,127,0,128,15,0,244,2,208,127,0,244,6,0,252,255,195,255,63,0,248,2,224,11,128,47,0,190,0,248,2,208,255,63,253,255,3,64,254,192,255,208,11,208,11,208,11,208,11,224,7,255,2,255,2,224,7,208,11,208,11,208,11,208,11,192,255,64,254,207,243,60,207,243,60,207,243,60,207,243,60,15,191,1,255,3,224,7,208,7,208,7,208,7,208,11,128,255,128,255,208,11,208,7,208,7,208,7,224,7,255,3,191,1,0,0,0,228,27,100,253,255,127,25,228,27,0,0,0,126,126,126,0,61,61,126,126,126,126,126,126,0,29,0,116,0,249,11,254,191,253,94,246,118,224,219,65,111,7,252,94,210,255,11,249,11,64,7,0,29,0,116,0,64,190,1,253,127,240,11,5,63,0,240,3,224,255,15,254,255,0,63,0,240,3,0,63,0,255,255,247,255,127,24,0,10,175,235,2,255,63,192,71,11,176,128,3,124,180,0,255,63,240,190,46,24,0,10,189,0,127,248,130,47,240,215,15,208,255,7,253,255,127,253,255,127,0,190,0,253,255,127,253,255,127,0,190,0,0,190,0,0,190,0,207,243,60,207,3,0,192,243,60,207,243,0,224,47,224,255,193,75,6,63,0,244,27,244,254,226,66,159,31,124,253,186,128,255,0,208,11,70,47,252,127,160,111,0,45,223,242,64,254,6,128,7,180,64,3,0,7,71,254,52,141,11,194,41,31,0,170,124,0,104,227,130,112,28,249,210,208,0,192,1,30,208,2,144,191,1,248,11,0,45,0,124,248,127,46,124,46,125,248,122,0,0,254,127,254,127,64,65,129,135,135,155,139,139,11,46,46,224,230,2,30,30,80,80,253,255,127,253,255,127,0,0,120,0,0,120,0,0,120,64,254,6,128,7,180,64,3,0,7,199,127,52,13,203,195,41,44,15,170,240,31,104,195,118,112,28,139,215,208,0,192,1,30,208,2,144,191,1,253,223,255,244,194,161,13,221,208,28,74,47,0,60,0,0,60,0,0,60,0,253,255,127,253,255,127,0,60,0,0,60,0,0,60,0,0,0,0,253,255,127,253,255,127,248,11,134,7,224,1,61,208,3,62,192,255,1,252,11,192,7,240,193,47,0,94,129,215,191,0,240,225,225,1,126,208,139,31,244,226,7,189,248,65,47,126,208,139,31,244,226,11,254,248,255,255,190,111,174,31,0,224,7,0,248,1,0,126,0,0,228,255,245,95,231,127,221,255,117,254,215,245,95,71,126,29,208,117,64,215,1,93,7,116,29,208,117,64,215,1,93,7,189,189,189,96,224,126,187,0,11,176,0,11,176,0,11,254,7,144,47,208,211,195,7,31,31,184,124,240,209,211,3,249,2,0,0,248,255,225,255,7,5,5,180,116,128,155,11,184,184,224,226,226,230,210,210,66,65,1,237,2,64,11,64,11,0,15,0,45,0,30,0,180,0,45,0,208,2,60,0,64,11,120,80,192,255,181,224,3,0,240,208,15,0,224,193,57,0,208,130,230,1,128,3,255,31,64,7,0,30,0,0,0,20,0,237,2,64,11,64,11,0,15,0,45,0,30,0,180,0,45,0,208,2,60,0,64,11,120,0,192,255,181,248,11,0,240,96,184,0,224,1,208,2,208,2,192,7,128,3,208,7,64,7,208,7,0,0,128,255,2,248,11,64,11,0,120,0,15,0,224,1,30,0,248,2,45,0,0,30,60,0,32,184,120,80,128,191,180,224,3,0,240,208,15,0,224,193,57,0,208,130,230,1,128,3,255,31,64,7,0,30,0,0,0,20,0,192,15,192,15,192,15,0,0,192,15,208,15,244,7,252,2,190,0,126,0,190,144,253,191,228,43,0,30,0,0,128,7,0,0,0,0,0,224,47,0,0,255,3,0,244,127,0,128,223,11,0,252,248,1,208,71,47,0,62,240,3,244,255,127,128,255,255,11,252,0,248,208,11,128,47,126,0,244,3,0,224,2,0,64,7,0,0,0,0,0,224,47,0,0,255,3,0,244,127,0,128,223,11,0,252,248,1,208,71,47,0,62,240,3,244,255,127,128,255,255,11,252,0,248,208,11,128,47,126,0,244,3,0,253,1,0,176,116,0,0,0,0,0,224,47,0,0,255,3,0,244,127,0,128,223,11,0,252,248,1,208,71,47,0,62,240,3,244,255,127,128,255,255,11,252,0,248,208,11,128,47,126,0,244,3,0,46,6,0,240,127,0,64,227,2,0,0,0,0,0,254,2,0,240,63,0,64,255,7,0,248,189,0,192,143,31,0,125,244,2,224,3,63,64,255,255,7,248,255,191,192,15,128,15,189,0,248,226,7,64,63,0,143,3,0,240,56,0,0,0,0,0,0,0,0,0,254,2,0,240,63,0,64,255,7,0,248,189,0,192,143,31,0,125,244,2,224,3,63,64,255,255,7,248,255,191,192,15,128,15,189,0,248,226,7,64,63,0,184,0,0,144,40,0,0,74,3,0,160,40,0,0,254,2,0,240,63,0,64,255,7,0,248,253,0,192,143,31,0,125,244,2,224,3,63,64,255,255,7,248,255,191,192,15,128,15,189,0,248,226,7,64,63,0,252,255,255,3,208,255,255,63,0,63,190,0,0,244,226,11,0,128,31,190,0,0,253,224,255,47,224,7,254,255,2,255,255,11,0,244,255,191,0,192,15,224,11,0,189,0,254,255,231,7,224,255,127,0,249,27,208,255,127,240,27,100,248,3,0,252,1,0,252,1,0,252,1,0,252,1,0,248,3,0,240,27,100,208,255,127,0,249,27,0,128,2,0,128,3,0,248,2,208,2,0,180,0,0,0,208,255,127,253,255,215,11,0,189,0,208,11,0,253,255,211,255,63,189,0,208,11,0,189,0,208,255,127,253,255,7,0,45,0,176,0,0,0,208,255,127,253,255,215,11,0,189,0,208,11,0,253,255,211,255,63,189,0,208,11,0,189,0,208,255,127,253,255,7,192,31,0,75,7,0,0,208,255,127,253,255,215,11,0,189,0,208,11,0,253,255,211,255,63,189,0,208,11,0,189,0,208,255,127,253,255,7,240,120,0,143,7,0,0,0,0,0,253,255,215,255,127,189,0,208,11,0,189,0,208,255,63,253,255,211,11,0,189,0,208,11,0,253,255,215,255,127,61,208,2,0,189,244,210,75,47,189,244,210,75,47,189,244,210,75,47,240,161,0,64,47,189,244,210,75,47,189,244,210,75,47,189,244,210,11,248,130,135,2,0,208,11,244,2,189,64,47,208,11,244,2,189,64,47,208,11,244,2,189,64,47,0,93,219,181,0,0,0,244,66,47,244,66,47,244,66,47,244,66,47,244,66,47,244,66,47,244,255,10,64,255,255,7,244,67,254,65,63,128,63,244,3,240,231,255,3,127,254,63,240,71,63,0,127,244,3,248,67,63,228,31,244,255,127,64,255,175,0,64,139,2,192,255,2,192,245,0,0,0,0,253,1,189,253,3,189,253,7,189,253,15,189,189,47,189,189,61,189,189,188,189,189,244,190,189,224,191,189,208,191,189,128,191,189,64,191,0,61,0,0,0,11,0,0,0,0,0,160,191,1,208,255,191,64,191,208,47,248,2,244,195,31,0,127,252,1,224,203,31,0,190,252,1,240,135,47,64,63,244,11,253,2,253,255,11,0,250,27,0,0,192,7,0,0,14,0,0,0,0,0,160,191,1,208,255,191,64,191,208,47,248,2,244,195,31,0,127,252,1,224,203,31,0,190,252,1,240,135,47,64,63,244,11,253,2,253,255,11,0,250,27,0,0,248,2,0,224,181,0,0,0,0,0,160,191,1,208,255,191,64,191,208,47,248,2,244,195,31,0,127,252,1,224,203,31,0,190,252,1,240,135,47,64,63,244,11,253,2,253,255,11,0,250,27,0,0,120,13,0,208,255,0,0,154,7,0,0,0,0,0,250,27,0,253,255,11,244,11,253,130,47,64,63,252,1,240,199,31,0,190,252,1,224,203,31,0,127,248,2,244,67,191,208,47,208,255,191,0,160,191,1,0,45,11,0,208,178,0,0,0,0,0,0,0,0,0,250,27,0,253,255,11,244,11,253,130,47,64,63,252,1,240,199,31,0,190,252,1,224,203,31,0,127,248,2,244,67,191,208,47,208,255,191,0,160,191,1,8,0,134,15,224,131,15,62,128,239,3,128,63,0,224,15,0,190,15,224,131,15,62,128,15,2,128,1,0,0,0,0,160,191,161,208,255,255,66,191,208,47,248,2,253,199,31,180,127,252,209,226,203,95,11,190,252,46,240,135,191,64,63,244,11,253,66,255,255,11,93,254,27,0,0,0,0,64,11,0,0,45,0,0,0,0,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,253,0,63,252,129,47,244,255,31,144,255,2,0,180,0,0,44,0,0,0,0,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,253,0,63,252,129,47,244,255,31,144,255,2,0,190,0,128,210,2,0,0,0,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,253,0,63,252,129,47,244,255,31,144,255,2,128,215,2,128,215,2,0,0,0,0,0,0,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,253,0,63,252,129,47,244,255,31,144,255,2,0,192,7,0,0,10,0,0,0,0,128,47,64,63,244,7,252,1,253,224,11,128,111,63,0,240,255,1,0,253,11,0,128,63,0,0,244,2,0,64,47,0,0,244,2,0,64,47,0,0,244,2,0,189,0,64,47,0,208,255,43,244,255,63,189,208,95,47,224,219,11,248,246,66,127,253,255,79,255,191,208,11,0,244,2,0,224,111,0,255,191,208,11,62,248,129,31,126,188,129,159,15,224,231,7,248,245,11,126,244,143,31,224,231,7,248,249,249,63,126,254,6,208,3,0,208,2,0,208,2,0,0,0,0,0,0,253,111,64,255,191,0,64,63,224,255,15,254,255,211,31,252,244,131,63,252,239,15,248,242,3,0,208,2,0,45,0,192,2,0,0,0,0,0,0,253,111,64,255,191,0,64,63,224,255,15,254,255,211,31,252,244,131,63,252,239,15,248,242,3,0,126,0,208,46,0,44,44,0,0,0,0,0,0,253,111,64,255,191,0,64,63,224,255,15,254,255,211,31,252,244,131,63,252,239,15,248,242,3,64,139,2,240,127,0,92,15,0,0,0,0,0,0,253,111,64,255,191,0,64,63,224,255,15,254,255,211,31,252,244,131,63,252,239,15,248,242,3,128,227,1,224,120,0,0,0,0,0,0,244,191,1,253,255,2,0,253,128,255,63,248,255,79,127,240,211,15,254,240,191,63,224,203,15,0,126,0,208,52,0,40,12,0,77,3,0,126,0,0,0,64,255,27,208,255,47,0,208,15,248,255,131,255,255,244,7,63,253,224,15,255,251,3,190,252,0,244,191,229,47,208,255,255,255,3,0,253,66,47,248,255,255,255,248,255,255,255,247,7,127,0,208,15,254,6,41,254,175,255,191,224,27,228,111,0,128,191,209,255,143,111,36,63,0,253,0,240,3,128,111,36,253,255,128,191,1,208,0,0,7,208,11,128,7,0,128,3,0,128,2,0,0,0,0,0,0,224,111,64,255,191,224,7,126,252,255,111,255,255,203,15,0,240,11,100,244,255,31,224,175,1,0,208,3,0,60,0,128,3,0,0,0,0,0,0,224,111,64,255,191,224,7,126,252,255,111,255,255,203,15,0,240,11,100,244,255,31,224,175,1,0,125,0,192,58,0,40,40,0,0,0,0,0,0,224,111,64,255,191,224,7,126,252,255,111,255,255,203,15,0,240,11,100,244,255,31,224,175,1,128,215,2,224,181,0,0,0,0,0,0,128,191,1,253,255,130,31,248,241,255,191,253,255,47,63,0,192,47,144,209,255,127,128,191,6,120,0,30,128,3,0,0,0,126,224,7,126,224,7,126,224,7,126,224,7,126,208,3,15,56,0,0,0,224,7,126,224,7,126,224,7,126,224,7,126,224,7,208,7,173,131,130,2,0,0,0,248,1,126,128,31,224,7,248,1,126,128,31,224,7,248,1,94,235,181,0,0,0,248,129,31,248,129,31,248,129,31,248,129,31,248,1,128,95,10,208,127,1,175,15,64,128,15,144,255,11,253,255,199,47,248,246,3,253,253,64,63,63,208,139,47,252,193,255,47,128,191,1,128,215,0,253,15,160,120,0,0,0,0,0,224,151,31,190,255,231,31,190,190,208,235,7,189,126,208,235,7,189,126,208,235,7,189,192,7,0,128,3,0,128,2,0,0,0,0,0,0,224,111,64,255,191,240,11,190,252,64,127,63,208,207,15,244,243,11,190,244,255,11,224,111,0,0,208,3,0,60,0,128,3,0,0,0,0,0,0,224,111,64,255,191,240,11,190,252,64,127,63,208,207,15,244,243,11,190,244,255,11,224,111,0,0,126,0,208,58,0,44,44,0,0,0,0,0,0,224,111,64,255,191,240,11,190,252,64,127,63,208,207,15,244,243,11,190,244,255,11,224,111,0,64,139,2,240,191,0,92,15,0,0,0,0,0,0,224,111,64,255,191,240,11,190,252,64,127,63,208,207,15,244,243,11,190,244,255,11,224,111,0,128,231,1,224,121,0,0,0,0,0,0,128,191,1,253,255,194,47,248,242,3,253,253,64,63,63,208,207,47,248,210,255,47,128,191,1,0,124,0,0,124,0,0,124,0,0,0,0,253,255,127,253,255,127,0,0,0,0,124,0,0,124,0,0,124,0,0,0,16,224,111,75,255,255,240,75,191,252,176,127,63,219,207,191,244,243,15,190,244,255,11,235,111,64,0,0,0,224,2,0,120,0,0,14,0,0,0,0,0,224,7,189,126,208,235,7,189,126,208,235,7,189,126,208,235,75,191,253,239,75,126,189,0,240,1,128,7,0,30,0,0,0,0,0,224,7,189,126,208,235,7,189,126,208,235,7,189,126,208,235,75,191,253,239,75,126,189,64,31,0,172,3,160,160,0,0,0,0,0,224,7,189,126,208,235,7,189,126,208,235,7,189,126,208,235,75,191,253,239,75,126,189,224,181,0,94,11,0,0,0,0,0,126,208,235,7,189,126,208,235,7,189,126,208,235,7,189,190,244,219,255,190,228,215,11,0,224,2,0,30,0,208,1,0,0,0,0,0,128,31,208,203,11,248,225,7,47,244,210,7,248,248,0,189,47,0,255,7,128,255,0,192,31,0,224,3,0,189,0,244,31,0,189,1,0,126,0,128,31,0,224,7,0,248,1,0,126,249,129,239,255,225,31,253,248,2,126,126,128,159,47,224,231,31,253,248,254,31,126,249,129,31,0,224,7,0,248,1,0,126,0,0,192,227,0,240,56,0,0,0,0,0,0,126,64,47,47,224,135,31,188,208,75,31,224,227,3,244,190,0,252,31,0,254,3,0,127,0,128,15,0,244,2,208,127,0,244,6,0,0,255,7,0,240,127,0,0,0,0,0,0,0,0,0,254,2,0,240,63,0,64,255,7,0,248,189,0,192,143,31,0,125,244,2,224,3,63,64,255,255,7,248,255,191,192,15,128,15,189,0,248,226,7,64,63,208,255,0,244,63,0,0,0,0,0,0,244,191,1,253,255,2,0,253,128,255,63,248,255,79,127,240,211,15,254,240,191,63,224,203,15,0,71,7,0,208,31,0,0,0,0,0,0,0,0,0,254,2,0,240,63,0,64,255,7,0,248,189,0,192,143,31,0,125,244,2,224,3,63,64,255,255,7,248,255,191,192,15,128,15,189,0,248,226,7,64,63,128,130,2,128,47,0,0,0,0,0,0,244,191,1,253,255,2,0,253,128,255,63,248,255,79,127,240,211,15,254,240,191,63,224,203,15,0,254,2,0,240,63,0,64,255,7,0,248,189,0,192,143,31,0,125,244,2,224,3,63,64,255,255,7,248,255,191,192,15,128,15,189,0,248,226,7,64,63,0,0,40,0,0,192,1,0,0,248,1,244,191,1,253,255,2,0,253,128,255,63,248,255,79,127,240,211,15,254,240,191,63,224,203,15,0,52,0,0,10,0,64,47,0,128,7,0,224,1,0,0,0,0,249,27,208,255,127,240,27,100,248,3,0,252,1,0,252,1,0,252,1,0,252,1,0,248,3,0,240,27,100,208,255,127,0,249,27,0,208,3,0,15,0,40,0,0,0,0,0,0,248,27,244,255,131,111,36,252,0,208,15,0,252,0,128,111,36,244,255,3,248,27,0,244,7,0,45,29,0,0,0,0,249,27,208,255,127,240,27,100,248,3,0,252,1,0,252,1,0,252,1,0,252,1,0,248,3,0,240,27,100,208,255,127,0,249,27,0,125,0,176,30,128,130,2,0,0,0,0,0,248,27,244,255,131,111,36,252,0,208,15,0,252,0,128,111,36,244,255,3,248,27,0,224,2,0,224,2,0,0,0,0,0,0,0,249,27,208,255,127,240,27,100,248,3,0,252,1,0,252,1,0,252,1,0,252,1,0,248,3,0,240,27,100,208,255,127,0,249,27,0,189,0,244,2,208,11,0,0,0,0,0,254,70,255,63,190,145,252,0,244,3,192,15,0,190,145,244,255,3,254,6,0,29,10,0,248,3,0,0,0,0,249,27,208,255,127,240,27,100,248,3,0,252,1,0,252,1,0,252,1,0,252,1,0,248,3,0,240,27,100,208,255,127,0,249,27,128,130,2,176,14,0,125,0,0,0,0,0,0,248,27,244,255,131,111,36,252,0,208,15,0,252,0,128,111,36,244,255,3,248,27,208,225,1,0,253,1,0,0,0,64,255,111,0,253,255,31,244,66,254,209,11,224,75,47,64,63,189,0,252,245,2,240,215,11,208,79,47,128,47,189,144,127,244,255,127,208,255,27,0,0,64,47,0,0,208,139,11,0,244,242,0,0,189,44,144,95,47,0,253,239,11,192,47,253,2,240,3,189,0,253,64,47,0,63,208,11,192,47,253,2,208,255,190,0,144,95,47,0,244,255,10,64,255,255,7,244,67,254,65,63,128,63,244,3,240,231,255,3,127,254,63,240,71,63,0,127,244,3,248,67,63,228,31,244,255,127,64,255,175,0,0,64,47,0,240,255,3,192,255,15,0,208,11,144,95,47,208,255,190,192,47,253,2,63,208,11,253,64,47,240,3,189,192,47,253,2,253,239,11,144,95,47,0,224,127,0,254,7,0,0,0,0,0,253,255,215,255,127,189,0,208,11,0,189,0,208,255,63,253,255,211,11,0,189,0,208,11,0,253,255,215,255,127,192,255,1,240,127,0,0,0,0,0,0,128,191,1,253,255,130,31,248,241,255,191,253,255,47,63,0,192,47,144,209,255,127,128,191,6,176,116,0,249,2,0,0,208,255,127,253,255,215,11,0,189,0,208,11,0,253,255,211,255,63,189,0,208,11,0,189,0,208,255,127,253,255,7,128,130,2,128,47,0,0,0,0,0,0,128,191,1,253,255,130,31,248,241,255,191,253,255,47,63,0,192,47,144,209,255,127,128,191,6,64,15,0,244,0,0,0,0,0,0,253,255,215,255,127,189,0,208,11,0,189,0,208,255,63,253,255,211,11,0,189,0,208,11,0,253,255,215,255,127,0,189,0,64,47,0,208,11,0,0,0,0,0,0,224,111,64,255,191,224,7,126,252,255,111,255,255,203,15,0,240,11,100,244,255,31,224,175,1,253,255,215,255,127,189,0,208,11,0,189,0,208,255,63,253,255,211,11,0,189,0,208,11,0,253,255,215,255,127,0,160,0,0,7,0,224,7,128,191,1,253,255,130,31,248,241,255,191,253,255,47,63,0,192,47,144,209,255,127,128,191,6,0,52,0,0,10,0,64,47,160,180,0,248,2,0,0,208,255,127,253,255,215,11,0,189,0,208,11,0,253,255,211,255,63,189,0,208,11,0,189,0,208,255,127,253,255,7,128,130,2,192,58,0,208,7,0,0,0,0,0,0,224,111,64,255,191,224,7,126,252,255,111,255,255,203,15,0,240,11,100,244,255,31,224,175,1,0,240,7,0,176,116,0,0,0,0,64,254,27,208,255,255,193,111,80,134,47,0,0,127,0,0,252,65,255,242,7,253,203,31,64,47,254,0,189,240,27,244,66,255,255,11,144,191,6,0,126,0,208,46,0,44,44,0,0,0,0,0,0,228,215,75,255,251,242,75,191,252,64,111,63,208,203,15,244,242,75,191,244,191,47,228,215,11,0,248,130,65,63,240,255,7,228,111,0,0,75,7,0,228,11,0,0,0,0,64,254,27,208,255,255,193,111,80,134,47,0,0,127,0,0,252,65,255,242,7,253,203,31,64,47,254,0,189,240,27,244,66,255,255,11,144,191,6,128,130,2,128,47,0,0,0,0,0,0,144,95,47,253,239,203,47,253,242,3,189,253,64,47,63,208,203,47,253,210,255,190,144,95,47,0,224,11,6,253,192,255,31,144,191,1,0,208,3,0,64,15,0,0,0,0,0,0,0,0,249,111,64,255,255,7,191,65,25,190,0,0,252,1,0,240,7,253,203,31,244,47,127,0,189,248,3,244,194,111,208,11,253,255,47,64,254,26,0,126,0,128,31,0,224,7,0,0,0,0,0,0,228,215,75,255,251,242,75,191,252,64,111,63,208,203,15,244,242,75,191,244,191,47,228,215,11,0,248,130,65,63,240,255,7,228,111,0,0,249,111,64,255,255,7,191,65,25,190,0,0,252,1,0,240,7,253,203,31,244,47,127,0,189,248,3,244,194,111,208,11,253,255,47,64,254,26,0,0,0,0,0,0,0,0,46,0,0,44,0,0,180,0,0,31,0,0,0,64,126,189,244,191,47,191,244,203,15,244,246,3,189,252,64,47,191,244,75,255,251,66,126,189,0,128,47,24,244,3,255,127,64,254,6,0,190,0,128,135,2,0,0,0,189,0,190,189,0,190,189,0,190,189,0,190,189,0,190,253,255,191,253,255,191,189,0,190,189,0,190,189,0,190,189,0,190,189,0,190,224,11,0,40,45,0,0,0,0,224,7,0,224,7,0,224,7,0,224,151,31,224,251,127,224,31,190,224,11,189,224,7,189,224,7,189,224,7,189,224,7,189,224,7,189,244,3,244,210,255,255,255,253,255,255,79,63,64,47,244,3,244,66,255,255,47,244,255,255,66,63,64,47,244,3,244,66,63,64,47,244,3,244,66,63,64,47,244,2,0,254,191,0,254,191,0,244,2,0,244,226,11,244,254,47,244,71,63,244,2,63,244,2,63,244,2,63,244,2,63,244,2,63,244,2,63,124,141,255,163,121,0,0,244,2,189,64,47,208,11,244,2,189,64,47,208,11,244,2,189,64,47,208,11,109,234,191,151,3,0,0,128,31,248,129,31,248,129,31,248,129,31,248,129,31,253,219,191,0,0,0,244,66,47,244,66,47,244,66,47,244,66,47,244,66,47,244,66,47,254,235,191,0,0,0,248,129,31,248,129,31,248,129,31,248,129,31,248,1,13,138,47,0,64,47,244,66,47,244,66,47,244,66,47,244,66,47,244,66,47,244,2,10,138,47,0,0,0,248,129,31,248,129,31,248,129,31,248,129,31,248,1,189,208,11,189,208,11,189,208,11,189,208,11,189,208,11,189,208,11,96,64,7,224,7,126,248,225,7,0,126,248,225,135,31,126,248,225,135,31,126,208,128,2,253,124,124,0,0,189,189,189,189,189,189,189,189,189,189,189,189,126,126,126,126,126,126,126,126,126,189,192,79,47,240,211,11,252,244,2,63,189,192,79,47,240,211,11,252,244,2,63,189,192,79,47,240,211,11,252,244,66,63,0,224,11,128,255,1,224,27,0,126,224,231,7,126,126,224,7,0,0,126,224,231,7,126,126,224,231,7,126,126,224,231,7,126,126,224,231,7,126,126,224,7,0,126,0,240,3,224,47,0,190,0,224,11,120,40,0,0,208,11,208,11,208,11,208,11,208,11,208,11,208,11,208,11,208,11,208,11,208,11,224,11,244,7,255,3,175,0,208,7,173,131,130,2,0,0,0,248,1,126,128,31,224,7,248,1,126,128,31,224,7,248,1,126,192,31,254,130,47,0,189,64,191,244,66,191,208,75,127,64,111,127,0,253,127,0,244,127,0,208,255,3,64,255,63,0,189,252,3,244,130,127,208,11,248,71,47,128,127,0,0,0,0,224,2,0,192,3,0,126,0,128,31,0,224,7,0,248,1,0,126,224,139,31,190,224,231,11,248,127,0,254,31,128,239,31,224,215,31,248,209,31,126,208,31,0,0,0,224,2,0,44,0,126,224,139,31,190,224,231,11,248,127,0,254,31,128,239,31,224,215,31,248,209,31,126,208,31,208,2,0,11,0,0,0,208,11,0,189,0,208,11,0,189,0,208,11,0,189,0,208,11,0,189,0,208,11,0,189,0,208,255,127,253,255,7,224,225,1,128,31,126,248,225,135,31,126,248,225,135,31,126,248,225,135,31,189,0,208,11,0,189,0,208,11,0,189,0,208,11,0,189,0,208,11,0,189,0,208,11,0,253,255,215,255,127,0,0,0,244,1,128,7,0,126,126,126,126,126,126,126,126,126,126,126,126,126,0,125,30,189,192,211,11,45,189,224,209,11,0,189,0,208,11,0,189,0,208,11,0,189,0,208,11,0,253,255,215,255,127,126,0,126,61,126,30,126,14,126,0,126,0,126,0,126,0,126,0,126,0,126,0,126,0,126,0,189,0,208,11,0,189,240,211,11,63,189,240,211,11,0,189,0,208,11,0,189,0,208,11,0,253,255,215,255,127,126,0,126,0,126,0,126,126,126,126,126,126,126,0,126,0,126,0,126,0,126,0,126,0,126,0,208,15,0,208,15,0,208,143,1,208,255,3,208,191,0,208,31,0,244,15,0,254,15,0,232,15,0,208,15,0,208,255,127,208,255,127,208,11,208,11,208,11,208,27,208,127,208,47,244,11,252,11,208,11,208,11,208,11,208,11,208,11,0,180,0,0,44,0,0,0,0,253,1,189,253,3,189,253,7,189,253,15,189,189,47,189,189,61,189,189,188,189,189,244,190,189,224,191,189,208,191,189,128,191,189,64,191,0,124,0,224,1,128,7,0,0,0,0,0,224,151,31,190,255,231,31,190,190,208,235,7,189,126,208,235,7,189,126,208,235,7,189,253,1,189,253,3,189,253,7,189,253,15,189,189,47,189,189,61,189,189,188,189,189,244,190,189,224,191,189,208,191,189,128,191,189,64,191,0,0,0,0,124,0,0,29,0,126,249,225,251,127,254,225,235,11,189,126,208,235,7,189,126,208,235,7,189,126,208,11,0,0,0,31,0,116,0,64,135,3,0,253,0,0,0,0,253,1,189,253,3,189,253,7,189,253,15,189,189,47,189,189,61,189,189,188,189,189,244,190,189,224,191,189,208,191,189,128,191,189,64,191,112,116,0,221,2,128,15,0,0,0,0,0,224,151,31,190,255,231,31,190,190,208,235,7,189,126,208,235,7,189,126,208,235,7,189,244,2,0,0,244,2,0,0,244,1,0,0,184,244,226,11,60,244,250,47,0,244,75,63,0,244,3,63,0,244,2,63,0,244,2,63,0,244,2,63,0,244,2,63,0,244,2,63,190,248,11,190,255,47,254,70,63,254,0,126,190,0,126,190,0,126,126,0,126,126,0,126,126,0,126,126,0,126,126,0,126,126,0,126,0,64,63,0,240,47,0,240,6,126,185,225,251,127,254,225,235,11,189,126,208,235,7,189,126,208,235,7,189,126,208,11,0,189,0,224,11,240,127,0,191,1,0,253,11,0,208,191,0,0,0,0,0,0,0,0,0,250,27,0,253,255,11,244,11,253,130,47,64,63,252,1,240,199,31,0,190,252,1,224,203,31,0,127,248,2,244,67,191,208,47,208,255,191,0,160,191,1,128,255,1,224,127,0,0,0,0,0,0,128,191,1,253,255,194,47,248,242,3,253,253,64,63,63,208,207,47,248,210,255,47,128,191,1,0,29,10,0,128,111,0,0,0,0,0,160,191,1,208,255,191,64,191,208,47,248,2,244,195,31,0,127,252,1,224,203,31,0,190,252,1,240,135,47,64,63,244,11,253,2,253,255,11,0,250,27,0,128,130,1,144,47,0,0,0,0,0,0,128,191,1,253,255,194,47,248,242,3,253,253,64,63,63,208,207,47,248,210,255,47,128,191,1,0,184,46,0,208,117,0,0,0,0,0,160,191,1,208,255,191,64,191,208,47,248,2,244,195,31,0,127,252,1,224,203,31,0,190,252,1,240,135,47,64,63,244,11,253,2,253,255,11,0,250,27,0,0,93,11,128,178,0,52,13,0,0,0,128,191,1,253,255,194,47,248,242,3,253,253,64,63,63,208,207,47,248,210,255,47,128,191,1,0,0,0,0,0,64,254,255,255,7,253,255,255,255,193,127,208,15,0,248,3,244,3,0,127,0,253,0,192,31,64,255,255,240,7,208,255,63,252,1,244,3,0,254,0,253,0,0,255,65,63,0,64,255,255,255,191,0,249,255,255,47,0,0,0,0,0,128,191,209,111,64,255,191,255,47,252,130,127,224,199,15,244,255,191,253,64,255,255,203,15,244,3,0,252,130,191,64,70,255,191,255,127,128,191,145,191,1,0,45,0,0,11,0,0,0,0,253,191,1,253,255,11,189,224,15,189,192,15,189,192,15,189,224,11,253,255,2,253,255,2,189,224,11,189,192,31,189,128,63,189,0,127,0,124,0,30,128,7,0,0,0,0,126,121,190,127,254,1,190,0,126,0,126,0,126,0,126,0,126,0,253,191,1,253,255,11,189,224,15,189,192,15,189,192,15,189,224,11,253,255,2,253,255,2,189,224,11,189,192,31,189,128,63,189,0,127,0,0,0,0,124,0,0,29,0,126,121,190,127,254,1,190,0,126,0,126,0,126,0,126,0,126,0,0,0,125,0,30,0,160,180,0,128,47,0,0,0,0,253,191,1,253,255,11,189,224,15,189,192,15,189,192,15,189,224,11,253,255,2,253,255,2,189,224,11,189,192,31,189,128,63,189,0,127,40,40,176,14,208,7,0,0,0,0,126,121,190,127,254,1,190,0,126,0,126,0,126,0,126,0,126,0,0,45,0,176,0,0,0,0,254,43,252,255,231,11,100,126,0,224,95,0,253,191,65,254,127,0,249,15,0,253,26,224,235,255,127,233,191,1,0,240,1,128,7,0,30,0,0,0,0,0,0,254,6,252,255,194,11,41,252,5,64,254,31,0,245,131,1,126,252,255,67,250,11,128,47,0,74,11,0,0,0,254,43,252,255,231,11,100,126,0,224,95,0,253,191,65,254,127,0,249,15,0,253,26,224,235,255,127,233,191,1,64,31,0,172,3,160,160,0,0,0,0,0,0,254,6,252,255,194,11,41,252,5,64,254,31,0,245,131,1,126,252,255,67,250,11,224,191,194,255,127,190,64,230,7,0,254,5,208,255,27,228,255,7,144,255,0,208,175,1,190,254,255,151,254,27,0,28,0,128,2,192,31,0,224,111,192,255,47,188,144,194,95,0,228,255,1,80,63,24,224,199,255,63,164,191,0,192,1,0,40,0,252,1,160,180,0,248,2,0,0,0,254,43,252,255,231,11,100,126,0,224,95,0,253,191,65,254,127,0,249,15,0,253,26,224,235,255,127,233,191,1,160,160,0,172,3,64,31,0,0,0,0,0,0,254,6,252,255,194,11,41,252,5,64,254,31,0,245,131,1,126,252,255,67,250,11,255,255,191,255,255,191,0,126,0,0,126,0,0,126,0,0,126,0,0,126,0,0,126,0,0,126,0,0,126,0,0,126,0,0,126,0,0,52,0,0,112,0,64,63,0,244,2,244,2,244,2,254,191,254,191,244,2,244,2,244,2,244,2,244,2,240,127,144,127,0,6,0,14,224,7,128,210,1,0,191,0,0,0,0,255,255,191,255,255,191,0,126,0,0,126,0,0,126,0,0,126,0,0,126,0,0,126,0,0,126,0,0,126,0,0,126,0,0,126,0,0,240,209,203,67,111,7,189,0,254,191,248,255,66,47,0,189,0,244,2,208,11,64,47,0,252,31,144,127,0,255,255,191,255,255,191,0,126,0,0,126,0,0,126,0,0,126,0,240,255,7,240,255,7,0,126,0,0,126,0,0,126,0,0,126,0,244,2,244,2,244,2,254,191,254,191,244,2,254,191,254,191,244,2,244,3,240,127,144,127,64,155,2,128,255,2,192,245,0,0,0,0,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,253,0,63,252,129,47,244,255,31,144,255,2,128,215,0,253,15,160,120,0,0,0,0,0,224,7,189,126,208,235,7,189,126,208,235,7,189,126,208,235,75,191,253,239,75,126,189,128,255,2,128,255,2,0,0,0,0,0,0,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,253,0,63,252,129,47,244,255,31,144,255,2,224,191,0,254,11,0,0,0,0,0,126,208,235,7,189,126,208,235,7,189,126,208,235,7,189,190,244,219,255,190,228,215,11,128,130,2,0,190,0,0,0,0,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,253,0,63,252,129,47,244,255,31,144,255,2,208,208,0,248,6,0,0,0,0,0,126,208,235,7,189,126,208,235,7,189,126,208,235,7,189,190,244,219,255,190,228,215,11,0,125,0,64,215,0,64,195,1,64,215,0,189,125,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,253,0,63,252,129,47,244,255,31,144,255,2,64,31,0,92,7,208,112,0,92,7,64,31,0,0,0,126,208,235,7,189,126,208,235,7,189,126,208,235,7,189,190,244,219,255,190,228,215,11,0,159,7,128,227,1,0,0,0,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,253,0,63,252,129,47,244,255,31,144,255,2,0,203,2,56,14,192,117,0,0,0,126,208,235,7,189,126,208,235,7,189,126,208,235,7,189,190,244,219,255,190,228,215,11,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,253,0,63,252,129,47,244,255,31,144,255,2,0,28,0,0,14,0,0,253,0,126,208,11,126,208,11,126,208,11,126,208,11,126,208,11,126,208,11,190,244,11,253,239,11,228,215,11,0,0,6,0,64,3,0,0,126,0,64,127,0,0,0,116,56,0,0,0,0,0,0,244,2,253,0,63,252,128,127,208,15,127,224,47,244,130,31,188,11,126,208,75,223,195,15,240,211,242,241,3,252,121,184,189,0,126,31,174,31,64,255,67,255,3,192,191,192,255,0,240,47,224,47,0,248,7,248,7,0,0,208,7,0,0,180,14,0,0,44,44,0,0,0,0,0,0,0,0,0,189,224,7,63,252,224,7,47,248,240,75,31,244,181,143,15,244,122,222,15,240,123,237,11,224,63,253,7,208,47,252,3,192,31,248,2,0,248,2,0,224,161,0,0,0,0,128,47,64,63,244,7,252,1,253,224,11,128,111,63,0,240,255,1,0,253,11,0,128,63,0,0,244,2,0,64,47,0,0,244,2,0,64,47,0,0,244,2,0,0,47,0,224,45,0,29,29,0,0,0,0,0,128,31,208,203,11,248,225,7,47,244,210,7,248,248,0,189,47,0,255,7,128,255,0,192,31,0,224,3,0,189,0,244,31,0,189,1,0,0,93,11,0,208,181,0,0,0,0,0,0,0,0,248,2,244,67,127,192,31,208,15,190,0,248,246,3,0,255,31,0,208,191,0,0,248,3,0,64,47,0,0,244,2,0,64,47,0,0,244,2,0,64,47,0,0,180,0,0,44,0,0,0,0,252,255,127,252,255,127,0,192,63,0,224,15,0,248,7,0,253,1,64,191,0,208,47,0,240,15,0,248,7,0,253,255,191,253,255,191,0,240,1,128,7,0,30,0,0,0,0,0,192,255,63,252,255,3,128,47,0,190,0,248,2,224,11,128,47,0,253,255,211,255,63,0,60,0,0,60,0,0,0,0,0,0,0,252,255,127,252,255,127,0,192,63,0,224,15,0,248,7,0,253,1,64,191,0,208,47,0,240,15,0,248,7,0,253,255,191,253,255,191,128,31,0,248,1,128,31,0,0,0,0,0,192,255,63,252,255,3,128,47,0,190,0,248,2,224,11,128,47,0,253,255,211,255,63,128,210,2,0,190,0,0,0,0,252,255,127,252,255,127,0,192,63,0,224,15,0,248,7,0,253,1,64,191,0,208,47,0,240,15,0,248,7,0,253,255,191,253,255,191,160,160,0,172,3,64,31,0,0,0,0,0,192,255,63,252,255,3,128,47,0,190,0,248,2,224,11,128,47,0,253,255,211,255,63,128,191,224,191,240,3,244,2,254,2,254,2,244,2,244,2,244,2,244,2,244,2,244,2,244,2,0,0,0,4,0,0,0,6,160,191,217,65,255,255,127,244,11,253,2,190,0,253,193,31,0,127,240,7,128,47,252,1,224,11,127,0,252,129,47,64,127,208,47,244,11,208,255,191,0,128,254,6,0,0,0,64,0,0,64,3,248,107,14,253,255,47,248,130,47,240,3,253,208,15,240,3,63,208,15,248,130,47,208,255,63,0,248,43,0,0,0,0,1,0,0,48,189,0,191,211,11,240,47,189,0,127,208,11,240,7,189,0,127,208,11,240,7,189,0,127,208,11,240,7,253,0,63,192,31,248,2,244,255,31,0,249,47,0,0,0,16,0,0,96,126,208,127,126,208,63,126,208,11,126,208,11,126,208,11,126,224,11,190,244,11,253,239,11,228,214,11,0,254,2,0,240,63,0,64,255,7,0,248,189,0,192,143,31,0,125,244,2,224,3,63,64,255,255,7,248,255,191,192,15,128,15,189,0,248,226,7,64,63,0,0,0,0,128,26,0,0,248,1,0,64,26,0,244,191,1,253,255,2,0,253,128,255,63,248,255,79,127,240,211,15,254,240,191,63,224,203,15,0,0,0,160,2,0,188,0,0,26,0,0,233,1,0,0,40,0,0,160,0,0,0,6,0,0,0,0,0,224,47,0,0,255,3,0,244,127,0,128,223,11,0,252,248,1,208,71,47,0,62,240,3,244,255,127,128,255,255,11,252,0,248,208,11,128,47,126,0,244,3,0,20,0,144,42,0,0,14,0,208,1,0,20,0,0,0,64,255,27,208,255,47,0,208,15,248,255,131,255,255,244,7,63,253,224,15,255,251,3,190,252,0,0,0,180,0,0,208,2,0,253,1,0,176,116,0,0,0,0,0,224,47,0,0,255,3,0,244,127,0,128,223,11,0,252,248,1,208,71,47,0,62,240,3,244,255,127,128,255,255,11,252,0,248,208,11,128,47,126,0,244,3,0,0,30,0,208,1,244,3,64,135,3,0,0,0,253,111,64,255,191,0,64,63,224,255,15,254,255,211,31,252,244,131,63,252,239,15,248,242,3,0,64,11,0,0,208,2,0,253,1,0,116,56,0,0,0,0,0,224,47,0,0,255,3,0,244,127,0,128,223,11,0,252,248,1,208,71,47,0,62,240,3,244,255,127,128,255,255,11,252,0,248,208,11,128,47,126,0,244,3,0,208,3,0,208,2,244,7,64,75,7,0,0,0,253,111,64,255,191,0,64,63,224,255,15,254,255,211,31,252,244,131,63,252,239,15,248,242,3,0,0,192,1,0,0,11,0,253,37,0,176,116,0,0,0,0,0,224,47,0,0,255,3,0,244,127,0,128,223,11,0,252,248,1,208,71,47,0,62,240,3,244,255,127,128,255,255,11,252,0,248,208,11,128,47,126,0,244,3,0,0,5,0,128,122,0,0,112,0,0,44,64,127,9,192,210,1,0,0,0,244,191,1,244,255,11,0,208,15,224,255,15,248,255,15,253,193,15,253,224,15,252,239,15,224,203,15,64,255,3,0,52,46,0,0,253,1,0,116,120,0,0,0,0,0,224,47,0,0,255,3,0,244,127,0,128,223,11,0,252,248,1,208,71,47,0,62,240,3,244,255,127,128,255,255,11,252,0,248,208,11,128,47,126,0,244,3,64,139,2,240,127,0,92,11,0,252,1,192,210,1,0,0,64,255,27,208,255,47,0,208,15,248,255,131,255,255,244,7,63,253,224,15,255,251,3,190,252,0,0,253,1,0,176,116,0,0,0,0,0,224,47,0,0,255,3,0,244,127,0,128,223,11,0,252,248,1,208,71,47,0,62,240,3,244,255,127,128,255,255,11,252,0,248,208,11,128,47,126,0,244,3,0,0,0,0,168,0,0,192,15,0,0,168,0,0,0,126,0,208,46,0,44,44,0,0,0,0,0,0,253,111,64,255,191,0,64,63,224,255,15,254,255,211,31,252,244,131,63,252,239,15,248,242,3,0,0,0,169,0,64,47,0,128,6,0,0,192,7,0,0,30,0,0,75,7,0,144,47,0,0,0,0,0,224,47,0,0,255,3,0,244,127,0,128,223,11,0,252,248,1,208,71,47,0,62,240,3,244,255,127,128,255,255,11,252,0,248,208,11,128,47,126,0,244,3,0,180,0,0,11,0,29,13,0,189,1,0,0,0,253,111,64,255,191,0,64,63,224,255,15,254,255,211,31,252,244,131,63,252,239,15,248,242,3,0,30,0,0,128,7,0,0,75,7,0,144,47,0,0,0,0,0,224,47,0,0,255,3,0,244,127,0,128,223,11,0,252,248,1,208,71,47,0,62,240,3,244,255,127,128,255,255,11,252,0,248,208,11,128,47,126,0,244,3,192,7,0,128,3,0,29,13,0,253,1,0,0,0,253,111,64,255,191,0,64,63,224,255,15,254,255,211,31,252,244,131,63,252,239,15,248,242,3,0,224,0,0,0,6,0,0,71,7,0,144,31,0,0,0,0,0,224,47,0,0,255,3,0,244,127,0,128,223,11,0,252,248,1,208,71,47,0,62,240,3,244,255,127,128,255,255,11,252,0,248,208,11,128,47,126,0,244,3,0,5,0,144,30,0,0,10,0,160,0,0,8,0,112,52,0,244,7,0,0,0,244,191,1,253,255,2,0,253,128,255,63,248,255,79,127,240,211,15,254,240,191,63,224,203,15,0,255,7,0,48,45,0,0,75,7,0,144,47,0,0,0,0,0,224,47,0,0,255,3,0,244,127,0,128,223,11,0,252,248,1,208,71,47,0,62,240,3,244,255,127,128,255,255,11,252,0,248,208,11,128,47,126,0,244,3,128,203,1,240,127,0,141,11,0,71,3,64,127,0,0,0,64,255,27,208,255,47,0,208,15,248,255,131,255,255,244,7,63,253,224,15,255,251,3,190,252,0,0,71,7,0,208,31,0,0,0,0,0,0,0,0,0,254,2,0,240,63,0,64,255,7,0,248,189,0,192,143,31,0,125,244,2,224,3,63,64,255,255,7,248,255,191,192,15,128,15,189,0,248,226,7,64,63,0,0,0,0,128,10,0,0,252,0,0,128,10,0,128,130,2,128,47,0,0,0,0,0,0,244,191,1,253,255,2,0,253,128,255,63,248,255,79,127,240,211,15,254,240,191,63,224,203,15,0,0,0,164,1,0,189,0,64,26,0,253,255,215,255,127,189,0,208,11,0,189,0,208,255,63,253,255,211,11,0,189,0,208,11,0,253,255,215,255,127,0,0,0,168,1,128,31,0,164,0,128,191,1,253,255,130,31,248,241,255,191,253,255,47,63,0,192,47,144,209,255,127,128,191,6,0,0,0,144,6,0,244,2,0,105,0,144,42,0,128,2,0,30,0,80,0,0,0,208,255,127,253,255,215,11,0,189,0,208,11,0,253,255,211,255,63,189,0,208,11,0,189,0,208,255,127,253,255,7,0,20,0,128,58,0,0,13,0,208,1,0,20,0,0,0,0,248,27,208,255,47,248,129,31,255,255,219,255,255,242,3,0,252,2,25,253,255,7,248,107,0,208,162,0,255,7,112,45,0,0,0,253,255,215,255,127,189,0,208,11,0,189,0,208,255,63,253,255,211,11,0,189,0,208,11,0,253,255,215,255,127,64,139,2,240,127,0,92,11,0,0,0,0,0,0,224,111,64,255,191,224,7,126,252,255,111,255,255,203,15,0,240,11,100,244,255,31,224,175,1,0,64,15,0,176,0,248,2,128,210,2,0,0,64,255,255,209,255,127,244,2,0,189,0,64,47,0,208,255,63,244,255,15,189,0,64,47,0,208,11,0,244,255,31,253,255,7,0,0,124,0,0,11,0,190,0,128,210,2,0,0,0,128,191,1,244,255,11,248,129,31,252,255,47,253,255,47,252,0,0,252,2,25,244,255,31,128,191,6,0,224,1,0,120,128,47,0,74,11,0,0,208,255,127,253,255,215,11,0,189,0,208,11,0,253,255,211,255,63,189,0,208,11,0,189,0,208,255,127,253,255,7,0,208,3,0,208,2,244,7,0,75,7,0,0,0,224,111,64,255,191,224,7,126,252,255,111,255,255,203,15,0,240,11,100,244,255,31,224,175,1,0,0,40,0,128,2,248,34,128,210,2,0,0,64,255,255,209,255,127,244,2,0,189,0,64,47,0,208,255,63,244,255,15,189,0,64,47,0,208,11,0,244,255,31,253,255,7,0,0,5,0,128,122,0,0,112,0,0,44,0,191,8,128,210,1,0,0,0,128,191,1,244,255,11,248,129,31,252,255,47,253,255,47,252,0,0,252,2,25,244,255,31,128,191,6,240,127,64,211,2,192,31,0,75,7,0,0,208,255,127,253,255,215,11,0,189,0,208,11,0,253,255,211,255,63,189,0,208,11,0,189,0,208,255,127,253,255,7,64,139,2,240,127,0,92,11,0,252,1,192,210,1,0,0,0,248,27,208,255,47,248,129,31,255,255,219,255,255,242,3,0,252,2,25,253,255,7,248,107,0,192,31,0,75,7,0,0,208,255,127,253,255,215,11,0,189,0,208,11,0,253,255,211,255,63,189,0,208,11,0,189,0,208,255,127,253,255,7,0,0,128,26,0,248,1,64,10,0,0,125,0,192,58,0,40,40,0,0,0,0,0,0,224,111,64,255,191,224,7,126,252,255,111,255,255,203,15,0,240,11,100,244,255,31,224,175,1,0,0,0,164,1,0,189,0,64,26,0,234,64,71,7,5,0,244,210,75,47,189,244,210,75,47,189,244,210,75,47,189,0,80,128,42,64,3,29,80,0,0,248,129,31,248,129,31,248,129,31,248,129,31,248,1,189,189,189,189,189,189,189,189,189,189,189,189,0,169,189,105,126,126,126,0,126,126,126,126,126,126,126,126,126,0,105,126,105,0,250,27,0,253,255,11,244,11,253,130,47,64,63,252,1,240,199,31,0,190,252,1,224,203,31,0,127,248,2,244,67,191,208,47,208,255,191,0,160,191,1,0,0,0,0,64,42,0,0,244,2,0,64,26,0,128,191,1,253,255,194,47,248,242,3,253,253,64,63,63,208,207,47,248,210,255,47,128,191,1,0,0,0,160,6,0,248,1,0,105,0,0,168,7,0,0,112,0,0,192,2,0,0,9,0,0,0,0,0,160,191,1,208,255,191,64,191,208,47,248,2,244,195,31,0,127,252,1,224,203,31,0,190,252,1,240,135,47,64,63,244,11,253,2,253,255,11,0,250,27,0,0,20,0,128,42,0,0,13,0,208,1,0,20,0,0,0,0,248,27,208,255,47,252,130,47,63,208,223,15,244,243,3,253,252,130,47,253,255,2,248,27,0,0,0,224,1,0,128,7,0,244,3,0,208,225,0,0,0,0,0,160,191,1,208,255,191,64,191,208,47,248,2,244,195,31,0,127,252,1,224,203,31,0,190,252,1,240,135,47,64,63,244,11,253,2,253,255,11,0,250,27,0,0,0,45,0,0,11,0,191,0,128,210,1,0,0,0,128,191,1,244,255,11,252,130,47,252,64,63,253,64,63,252,64,63,252,130,47,244,255,11,128,191,1,0,0,46,0,0,64,7,0,244,3,0,208,225,0,0,0,0,0,160,191,1,208,255,191,64,191,208,47,248,2,244,195,31,0,127,252,1,224,203,31,0,190,252,1,240,135,47,64,63,244,11,253,2,253,255,11,0,250,27,0,0,192,7,0,128,3,240,11,0,74,7,0,0,0,224,111,64,255,191,240,11,190,252,64,127,63,208,207,15,244,243,11,190,244,255,11,224,111,0,0,0,128,3,0,0,29,0,248,83,0,208,161,0,0,0,0,0,160,191,1,208,255,191,64,191,208,47,248,2,244,195,31,0,127,252,1,224,203,31,0,190,252,1,240,135,47,64,63,244,11,253,2,253,255,11,0,250,27,0,0,0,5,0,64,122,0,0,160,0,0,40,0,190,8,128,210,2,0,0,0,128,191,1,244,255,11,252,130,47,252,64,63,253,64,63,252,64,63,252,130,47,244,255,11,128,191,1,0,253,15,0,160,121,0,0,248,3,0,208,161,0,0,0,0,0,160,191,1,208,255,191,64,191,208,47,248,2,244,195,31,0,127,252,1,224,203,31,0,190,252,1,240,135,47,64,63,244,11,253,2,253,255,11,0,250,27,0,64,139,2,240,191,0,92,15,0,252,2,128,210,1,0,0,0,248,27,208,255,47,252,130,47,63,208,223,15,244,243,3,253,252,130,47,253,255,2,248,27,0,0,248,2,0,224,181,0,0,0,0,0,160,191,1,208,255,191,64,191,208,47,248,2,244,195,31,0,127,252,1,224,203,31,0,190,252,1,240,135,47,64,63,244,11,253,2,253,255,11,0,250,27,0,0,0,0,0,164,2,0,64,47,0,0,164,1,0,0,126,0,208,58,0,44,44,0,0,0,0,0,0,224,111,64,255,191,240,11,190,252,64,127,63,208,207,15,244,243,11,190,244,255,11,224,111,0,0,0,0,168,1,0,126,0,64,26,0,0,192,7,0,0,56,0,1,0,0,128,1,232,111,118,208,255,255,31,253,66,191,128,47,64,127,240,7,192,31,252,1,224,11,127,0,248,194,31,0,127,224,11,208,31,244,11,253,2,244,255,47,0,160,191,1,0,0,208,3,0,192,3,0,128,3,0,0,0,16,0,0,208,0,254,154,67,255,255,11,190,224,11,252,64,63,244,3,252,192,15,244,3,190,224,11,244,255,15,0,254,10,0,0,61,0,0,0,44,0,1,0,0,128,1,232,111,118,208,255,255,31,253,66,191,128,47,64,127,240,7,192,31,252,1,224,11,127,0,248,194,31,0,127,224,11,208,31,244,11,253,2,244,255,47,0,160,191,1,0,192,7,0,0,56,0,0,128,2,0,0,0,16,0,0,208,0,254,154,67,255,255,11,190,224,11,252,64,63,244,3,252,192,15,244,3,190,224,11,244,255,15,0,254,10,0,0,168,7,0,0,192,1,0,0,44,0,0,64,2,16,0,0,0,24,128,254,102,7,253,255,255,209,47,244,11,248,2,244,7,127,0,252,193,31,0,190,240,7,128,47,252,1,240,7,190,0,253,65,191,208,47,64,255,255,2,0,250,27,0,0,20,0,0,168,2,0,0,13,0,0,29,0,0,20,64,0,0,64,3,248,107,14,253,255,47,248,130,47,240,3,253,208,15,240,3,63,208,15,248,130,47,208,255,63,0,248,43,0,0,120,13,0,64,255,3,0,160,121,64,0,0,0,96,0,250,155,29,244,255,255,71,191,208,47,224,11,208,31,252,1,240,7,127,0,248,194,31,0,190,240,7,192,31,248,2,244,7,253,66,191,0,253,255,11,0,232,111,0,64,139,2,0,255,7,0,92,11,0,0,0,16,0,0,208,0,254,154,67,255,255,11,190,224,11,252,64,63,244,3,252,192,15,244,3,190,224,11,244,255,15,0,254,10,0,0,0,0,4,0,0,0,6,160,191,217,65,255,255,127,244,11,253,2,190,0,253,193,31,0,127,240,7,128,47,252,1,224,11,127,0,252,129,47,64,127,208,47,244,11,208,255,191,0,128,254,6,0,0,0,0,0,144,10,0,0,244,2,0,0,105,0,0,0,0,64,0,0,64,3,248,107,14,253,255,47,248,130,47,240,3,253,208,15,240,3,63,208,15,248,130,47,208,255,63,0,248,43,0,0,0,0,0,106,0,0,248,1,0,144,6,0,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,253,0,63,252,129,47,244,255,31,144,255,2,0,0,0,0,105,0,0,126,0,0,105,0,126,208,235,7,189,126,208,235,7,189,126,208,235,7,189,190,244,219,255,190,228,215,11,0,0,64,26,0,244,1,64,26,0,0,170,0,0,208,0,0,116,0,0,20,0,0,0,0,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,189,0,127,253,0,63,252,129,47,244,255,31,144,255,2,0,5,0,168,3,0,52,0,208,1,0,5,0,0,0,126,208,235,7,189,126,208,235,7,189,126,208,235,7,189,190,244,219,255,190,228,215,11,0,180,0,0,192,2,16,0,0,0,211,11,240,59,189,0,255,210,11,240,7,189,0,127,208,11,240,7,189,0,127,208,11,240,7,189,0,127,208,15,240,3,252,129,47,64,255,255,1,144,255,2,0,0,240,1,0,120,0,0,30,0,0,0,16,0,0,96,126,208,127,126,208,63,126,208,11,126,208,11,126,208,11,126,224,11,190,244,11,253,239,11,228,214,11,64,11,0,0,208,2,16,0,0,0,211,11,240,59,189,0,255,210,11,240,7,189,0,127,208,11,240,7,189,0,127,208,11,240,7,189,0,127,208,15,240,3,252,129,47,64,255,255,1,144,255,2,0,224,2,0,128,7,0,0,14,0,0,0,16,0,0,96,126,208,127,126,208,63,126,208,11,126,208,11,126,208,11,126,224,11,190,244,11,253,239,11,228,214,11,0,170,0,0,0,13,0,0,116,0,0,64,1,16,0,0,0,211,11,240,59,189,0,255,210,11,240,7,189,0,127,208,11,240,7,189,0,127,208,11,240,7,189,0,127,208,15,240,3,252,129,47,64,255,255,1,144,255,2,0,0,5,0,128,58,0,0,52,0,0,29,0,0,5,16,0,0,96,126,208,127,126,208,63,126,208,11,126,208,11,126,208,11,126,224,11,190,244,11,253,239,11,228,214,11,64,155,2,0,248,47,0,192,245,0,1,0,0,48,189,0,191,211,11,240,47,189,0,127,208,11,240,7,189,0,127,208,11,240,7,189,0,127,208,11,240,7,253,0,63,192,31,248,2,244,255,31,0,249,47,0,208,214,0,224,191,0,96,121,0,0,0,16,0,0,96,126,208,127,126,208,63,126,208,11,126,208,11,126,208,11,126,224,11,190,244,11,253,239,11,228,214,11,0,0,0,1,0,0,48,189,0,191,211,11,240,47,189,0,127,208,11,240,7,189,0,127,208,11,240,7,189,0,127,208,11,240,7,253,0,63,192,31,248,2,244,255,31,0,249,47,0,0,0,0,0,144,6,0,0,126,0,0,144,6,0,0,0,16,0,0,96,126,208,127,126,208,63,126,208,11,126,208,11,126,208,11,126,224,11,190,244,11,253,239,11,228,214,11,0,0,0,64,26,0,64,31,0,64,26,0,0,124,0,0,0,14,0,0,0,0,128,47,64,63,244,7,252,1,253,224,11,128,111,63,0,240,255,1,0,253,11,0,128,63,0,0,244,2,0,64,47,0,0,244,2,0,64,47,0,0,244,2,0,224,1,0,224,0,0,224,0,0,0,0,0,0,128,31,208,203,11,248,225,7,47,244,210,7,248,248,0,189,47,0,255,7,128,255,0,192,31,0,224,3,0,189,0,244,31,0,189,1,0,248,2,244,67,127,192,31,208,15,190,0,248,246,3,0,255,31,0,208,191,0,0,248,3,0,64,47,0,0,244,2,0,64,47,0,0,244,2,0,64,47,0,0,0,0,0,64,26,0,0,244,2,0,64,26,0,126,64,47,47,224,135,31,188,208,75,31,224,227,3,244,190,0,252,31,0,254,3,0,127,0,128,15,0,244,170,209,127,126,244,70,10,0,168,3,0,0,116,0,0,208,2,0,0,5,0,0,0,0,128,47,64,63,244,7,252,1,253,224,11,128,111,63,0,240,255,1,0,253,11,0,128,63,0,0,244,2,0,64,47,0,0,244,2,0,64,47,0,0,244,2,0,0,5,0,144,30,0,0,10,0,160,0,0,8,0,0,0,224,7,244,242,2,126,248,193,11,189,244,1,62,62,64,239,11,192,255,1,224,63,0,240,7,0,248,0,64,47,0,253,7,64,111,0,0,0,124,13,0,224,255,0,0,154,7,0,0,0,0,248,2,244,67,127,192,31,208,15,190,0,248,246,3,0,255,31,0,208,191,0,0,248,3,0,64,47,0,0,244,2,0,64,47,0,0,244,2,0,64,47,0,128,139,1,240,127,0,77,11,0,0,0,0,0,128,31,208,203,11,248,225,7,47,244,210,7,248,248,0,189,47,0,255,7,128,255,0,192,31,0,224,3,0,189,0,244,31,0,189,1,0,252,191,252,191,252,255,255,255,240,255,255,255,3,224,209,195,75,47,189,0,188,188,189,45,30,224,225,209,211,195,139,79,47,47,189,188,0,248,245,225,215,135,79,31,31,46,45,60,0,126,240,67,175,31,252,208,235,7,63,244,2,0,128,31,0,253,191,0,253,191,0,128,31,208,155,31,248,191,31,252,209,31,189,128,31,189,128,31,189,128,31,252,209,31,248,191,31,208,155,31,0,0,0,192,255,1,192,255,1
};

static int lyCurIdx();
// ---- LYRICS (loi bai hat chay theo nhac): trang thai + nhan qua BLE (0x40 xoa, 0x41 dau, 0x42 dong, 0x43 dong bo vi tri) ----
#define LYR_MAXL   220
#define LYR_POOL   36000
#define LYR_NONE   0xFFFFFFFFu
static uint8_t  *lyrPool = nullptr;
static uint32_t  lyrPoolUsed = 0;
static uint32_t  lyrT[LYR_MAXL];
static uint32_t  lyrOff[LYR_MAXL];
volatile int     lyrN = 0, lyrGot = 0;           // tong so dong / so dong da nhan
volatile uint8_t lyrSong = 0;
volatile bool    lyrAvail = false;               // co loi day du de hien chip "Lyrics"
volatile uint32_t lyrGen = 0;                    // tang khi loi doi => ve lai
bool             lyrOn = false;                  // nguoi dung dang xem loi
// Dong bo vi tri tu app: callback ghi vao cho, loop xu ly (lam tron sai so nho, khong giat lui)
static volatile bool     lyrSyncNew = false, lyrClockReset = false;
static volatile uint32_t lyrSyncPos = 0, lyrSyncMs = 0;
static volatile bool     lyrSyncPlay = false;
volatile uint32_t coverGen = 0;                  // tang khi anh bia doi
static uint8_t   lyrLn[200];
static int       lyrLnLen = 0, lyrLnIdx = -1;
// Thoi gian tung chu (v8.40, goi 0x44, chi khi nguon co): moi chu ket thuc o byte `end` cua dong, bat dau `st` ms sau dau dong, dai `dur` ms
#define LYW_MAX 48
struct LyW { uint8_t end; uint16_t st, dur; };
static LyW      *lyrW = nullptr;                  // LYR_MAXL x LYW_MAX (PSRAM)
static uint8_t   lyrWN[LYR_MAXL];

static void lyrClear(uint8_t song) {
  lyrAvail = false; lyrN = 0; lyrGot = 0; lyrPoolUsed = 0; lyrSong = song; lyrLnIdx = -1; lyrGen = lyrGen + 1; dirty = true;
  memset(lyrWN, 0, sizeof(lyrWN));
  portENTER_CRITICAL(&mux);
  lyrSyncNew = false; lyrClockReset = true;
  portEXIT_CRITICAL(&mux);
}

class LyrCB : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *c, NimBLEConnInfo &info) override {
    if (!fromMusicSrc(info.getConnHandle())) return;          // desktop mode: loi bai hat tu laptop
    std::string v = c->getValue();
    const uint8_t *d = (const uint8_t *)v.data();
    size_t n = v.size();
    if (n < 2 || !lyrPool) return;
    if (d[0] == 0x40) { lyrClear(d[1]); return; }
    if (d[0] == 0x41 && n >= 5) {
      lyrClear(d[1]);
      int tot = d[2] | (d[3] << 8);
      lyrN = tot > LYR_MAXL ? LYR_MAXL : tot;
      for (int i = 0; i < LYR_MAXL; i++) { lyrOff[i] = LYR_NONE; lyrT[i] = 0; }
      return;
    }
    if (d[1] != lyrSong) return;                          // goi cua bai cu
    if (d[0] == 0x42 && n >= 6) {
      int idx = d[2] | (d[3] << 8), part = d[4], parts = d[5];
      if (idx >= lyrN) return;
      size_t len = n - 6;
      if (part == 0) { lyrLnIdx = idx; lyrLnLen = 0; }
      if (idx != lyrLnIdx) return;
      if (lyrLnLen + len <= sizeof(lyrLn)) { memcpy(lyrLn + lyrLnLen, d + 6, len); lyrLnLen += (int)len; }
      if (part == parts - 1 && lyrLnLen >= 4) {
        int tl = lyrLnLen - 4;
        if (lyrPoolUsed + tl + 1 <= LYR_POOL) {
          lyrT[idx] = (uint32_t)lyrLn[0] | ((uint32_t)lyrLn[1] << 8) | ((uint32_t)lyrLn[2] << 16) | ((uint32_t)lyrLn[3] << 24);
          memcpy(lyrPool + lyrPoolUsed, lyrLn + 4, tl); lyrPool[lyrPoolUsed + tl] = 0;
          lyrOff[idx] = lyrPoolUsed; lyrPoolUsed += tl + 1;
          lyrGot = lyrGot + 1;
          if (lyrGot >= lyrN && lyrN > 0) { lyrAvail = true; lyrGen = lyrGen + 1; dirty = true; }
        }
        lyrLnIdx = -1;
      }
    } else if (d[0] == 0x44 && n >= 6 && lyrW) {          // thoi gian tung chu cua 1 dong
      int idx = d[2] | (d[3] << 8), first = d[4], cnt = d[5];
      if (idx >= lyrN || (size_t)(6 + cnt * 5) > n) return;
      for (int k = 0; k < cnt && first + k < LYW_MAX; k++) {
        const uint8_t *e = d + 6 + k * 5;
        LyW &w = lyrW[idx * LYW_MAX + first + k];
        w.end = e[0]; w.st = e[1] | (e[2] << 8); w.dur = e[3] | (e[4] << 8);
        if (first + k + 1 > lyrWN[idx]) lyrWN[idx] = first + k + 1;
      }
    } else if (d[0] == 0x43 && n >= 7) {
      uint32_t p = (uint32_t)d[2] | ((uint32_t)d[3] << 8) | ((uint32_t)d[4] << 16) | ((uint32_t)d[5] << 24);
      bool play = d[6] != 0;
      portENTER_CRITICAL(&mux);
      lyrSyncPos = p; lyrSyncMs = millis(); lyrSyncPlay = play; lyrSyncNew = true;
      portEXIT_CRITICAL(&mux);
      if (!lyrAvail && lyrGot > 0 && lyrGot >= lyrN * 9 / 10) { lyrAvail = true; lyrGen = lyrGen + 1; dirty = true; }   // mat vai goi van hien
    }
  }
};

class NotifCB : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *c, NimBLEConnInfo &info) override {
    std::string v = c->getValue();
    const uint8_t *d = (const uint8_t *)v.data();
    size_t n = v.size();
    if (n < 5) return;
    if (d[0] == 0x30) {                                   // tin nhan, co the chia nhieu goi
      int part = d[2], parts = d[3];
      if (part == 0) nrxLen = 0;
      size_t len = n - 4;
      if (nrxLen + len < sizeof(nrx)) { memcpy(nrx + nrxLen, d + 4, len); nrxLen += (int)len; }
      if (part == parts - 1) {
        int nh = (nqHead + 1) % 4;
        if (nh != nqTail) { memcpy(nq[nqHead], nrx, nrxLen); nq[nqHead][nrxLen] = 0; nqHead = nh; }
      }
    } else if (d[0] == 0x32 && n >= 6 && iconPx) {        // icon app
      uint16_t key = le16(d + 1), off = le16(d + 3);
      size_t len = n - 5;
      if (off == 0) {                                      // chon o: o cu cung key, hoac o it dung nhat
        int sl = -1;
        for (int i = 0; i < NICON_SLOTS; i++) if (iconMeta[i].key == key) { sl = i; break; }
        if (sl < 0) { uint32_t best = 0xFFFFFFFF; for (int i = 0; i < NICON_SLOTS; i++) { uint32_t u = iconMeta[i].valid ? iconMeta[i].use : 0; if (u < best) { best = u; sl = i; } } }
        iconMeta[sl].key = key; iconMeta[sl].valid = false; iconMeta[sl].use = millis();
        iconRxSlot = sl;
      }
      if (iconRxSlot >= 0 && iconMeta[iconRxSlot].key == key && (size_t)off + len <= 2048) {
        memcpy((uint8_t *)(iconPx + iconRxSlot * 1024) + off, d + 5, len);
        if ((size_t)off + len >= 2048) { iconMeta[iconRxSlot].valid = true; dirty = true; }
      }
    }
  }
};

// ---- Den nen man hinh: PWM tren GPIO1 (do sang) ----
#if ESP_ARDUINO_VERSION_MAJOR >= 3
static void blInit() { ledcAttach(PIN_BL, 5000, 8); ledcWrite(PIN_BL, 255); }
static void blSet(uint8_t duty) { ledcWrite(PIN_BL, duty); }
#else
static void blInit() { ledcSetup(0, 5000, 8); ledcAttachPin(PIN_BL, 0); ledcWrite(0, 255); }
static void blSet(uint8_t duty) { ledcWrite(0, duty); }
#endif

// "k,d,v;k,d,v|avg,avgL" -> toi da 3 canh bao + vung cam vuot
static void parseWA(const char *src, HAlert *t, int &n, int &av, int &al) {
  char b[160]; strncpy(b, src, sizeof(b) - 1); b[sizeof(b) - 1] = 0;
  n = 0; av = 0; al = 0;
  char *bar = strchr(b, '|');
  if (bar) { *bar = 0; sscanf(bar + 1, "%d,%d", &av, &al); }
  char *save = nullptr;
  for (char *tok = strtok_r(b, ";", &save); tok && n < 3; tok = strtok_r(nullptr, ";", &save)) {
    int k = 0, vv = 0; long d = -1;
    if (sscanf(tok, "%d,%ld,%d", &k, &d, &vv) >= 2 && k > 0) { t[n].k = (int16_t)k; t[n].d = (int32_t)d; t[n].v = (int16_t)vv; n++; }
  }
}

class CfgCB : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *c, NimBLEConnInfo &info) override {
    std::string v = c->getValue();
    if (v == "PC1") { pcConn = info.getConnHandle(); deskReq = true; dirty = true; return; }   // app Windows
    if (v == "FV") { helloAt = (millis() - 2001) | 1; return; }   // app hoi phien ban (sau khi da dang ky nhan CTRL) => tra FWV ngay
    if (v == "PC0") { if (info.getConnHandle() == pcConn) { pcConn = 0xFFFF; deskOffReq = true; } return; }   // app Windows thoat
    if (v.size() >= 2 && v[0] == 'D' && v[1] == 'S') {                // DS<cpu %>|<ram %>|<pin %, -1 = khong co pin>|<dang sac 0/1>
      int a = -1, b = -1, cc = -1, d = 0;
      sscanf(v.c_str() + 2, "%d|%d|%d|%d", &a, &b, &cc, &d);
      pcCpu = a; pcRam = b; pcBat = cc; pcChg = (d != 0); aodNeedDraw = true; dirty = true;
      return;
    }
    if (v.size() >= 3 && v[0] == 'D' && v[1] == 'K') { deskKind = (v[2] == '0') ? 0 : 1; aodNeedDraw = true; return; }
    if (v.size() >= 3 && v[0] == 'R' && v[1] == 'R') {     // RR<i>|<n>|<ten bai>|<ca si>|<app>
      std::string f[5]; int k = 0;
      for (size_t j = 2; j < v.size(); j++) { if (v[j] == '|') { if (++k >= 5) break; } else f[k] += v[j]; }
      int i = atoi(f[0].c_str()), n = atoi(f[1].c_str());
      if (n < 0) n = 0; if (n > 4) n = 4;
      if (i >= 0 && i < 4 && n > 0) {
        cleanCopy(rec[i].t, sizeof(rec[i].t), f[2], true);
        cleanCopy(rec[i].a, sizeof(rec[i].a), f[3], false);
        cleanCopy(rec[i].app, sizeof(rec[i].app), f[4], false);
      }
      recN = n; dirty = true;
      return;
    }
    if (v.size() >= 2 && v[0] == 'A') {                    // ---- AOD ----
      const char *a = v.c_str() + 2;
      switch (v[1]) {
        case 'X': pendingAodFree = true; break;               // giai phong bo nho AOD + thoat AOD
        case '1': pendingAod = 1; break;
        case '0': pendingAod = 0; break;
        case 'I': aodIdleSec = (uint32_t)atoi(a); aodSaveDirty = true; break;
        case 'P': aodMusicSec = (uint32_t)atoi(a); aodSaveDirty = true; break;
        case 'S': { int s = atoi(a); aodSwitchSec = (uint32_t)(s < 3 ? 3 : s); aodSaveDirty = true; } break;
        case 'R': aodRandom = (a[0] == '1'); aodSaveDirty = true; break;
        case 'M': if (deskOn) { deskPrevMode = (a[0] == '1') ? 1 : 0; break; }   // desktop mode giu kieu 2, nho lua chon cho luc thoat
                  aodMode = (a[0] == '1') ? 1 : 0; aodSaveDirty = true; aodNeedDraw = true; aodStateDirty = true; break;
        case 'C': {                                         // AC<epoch UTC>|<lech mui gio (phut)>
          long long ep = atoll(a);
          const char *bar = strchr(a, '|');
          int tz = bar ? atoi(bar + 1) : 0;
          aodBase = (int64_t)ep + (int64_t)tz * 60; aodBaseMs = millis(); aodTimeOk = true; aodNeedDraw = true;
        } break;
      }
      return;
    }
    if (v.size() >= 2 && v[0] == 'Q') {                    // ---- POPUP / DO SANG ----
      const char *a = v.c_str() + 2; int n = atoi(a);
      switch (v[1]) {
        case 'P': popOn = (a[0] == '1'); if (!popOn && pop.on && pop.kind == 0) { pop.on = false; dirty = true; aodNeedDraw = true; } break;
        case 'D': popSec = (uint16_t)(n < 5 ? 5 : (n > 600 ? 600 : n)); break;
        case 'B': brightPct = (uint8_t)(n < 20 ? 20 : (n > 100 ? 100 : n)); break;
        case 'T': { int c = 0; for (int i = 0; i < 7; i++) if (n & (1 << i)) c++; if (c == 4 && n < 128) tileMask = (uint8_t)n; dirty = true; aodNeedDraw = true; } break;   // 4 nut chinh cua bang
      }
      cfgSaveDirty = true; popDirty = true;
      return;
    }
    if (v.size() >= 2 && v[0] == 'B') {                    // ---- PIN ----
      const char *a = v.c_str() + 2; int n = atoi(a);
      switch (v[1]) {
        case 'E': batEn = (a[0] == '1'); break;
        case 'C': batCells = (uint8_t)(n < 1 ? 1 : (n > 4 ? 4 : n)); break;
        case 'L': if (n >= 2500 && n <= 3800) batEmptyMv = (uint16_t)n; break;
        case 'H': if (n >= 3700 && n <= 4400) batFullMv = (uint16_t)n; break;
        case 'D': if (n >= 1000 && n <= 6000) batDivX1000 = (uint16_t)n; break;
        case 'K': pendingBatCal = n; break;
      }
      batFilterReset = true; cfgSaveDirty = true; batDirty = true; dirty = true; aodNeedDraw = true;
      return;
    }
    if (v.size() >= 2 && v[0] == 'W' && v[1] == 'A') {      // WA<k,d,v;k,d,v;...>|<vung cam vuot 0/1>,<met con lai> (Waze Mod, gan -> xa)
      HAlert t[3]; int n = 0, av = 0, al = 0;
      parseWA(v.c_str() + 2, t, n, av, al);
      portENTER_CRITICAL(&mux);
      for (int i = 0; i < n; i++) hal[i] = t[i];
      halN = n; halAvg = av; halAvgL = al; halAt = millis();
      portEXIT_CRITICAL(&mux);
      dirty = true;
      return;
    }
    if (v.size() >= 2 && v[0] == 'Z') {                    // ---- NGU NHE ----
      const char *a = v.c_str() + 2; int n = atoi(a);
      switch (v[1]) {
        case 'E': sleepEn = (a[0] == '1'); cfgSaveDirty = true; break;
        case 'D': if (n >= 1 && n <= 60) { sleepDiscMin = (uint8_t)n; cfgSaveDirty = true; } break;
        case 'I': if (n >= 0 && n <= 120) { sleepIdleMin = (uint8_t)n; cfgSaveDirty = true; } break;
        case 'S': sleepReq = true; break;          // ngu ngay (widget / app)
        case 'W': wakeReq = true; break;           // danh thuc
      }
      return;
    }
    if (v.size() >= 2 && v[0] == 'V' && v[1] >= '0' && v[1] <= '9' && fromMusicSrc(info.getConnHandle())) {   // V<0..100> = am luong hien tai (app bao sau khi vuot)
      volPct = atoi(v.c_str() + 1); if (volPct > 100) volPct = 100;
      volFlashUntil = millis() + 1200; dirty = true;
      return;
    }
    if (v.size() >= 2 && v[0] == 'L') {                    // L<km/h> = gioi han co dinh (0 = tat canh bao)
      if (v[1] == 'R') { limRoad = (v.size() > 2 && v[2] == '1'); dirty = true; return; }
      if (v[1] == 'M') { limCapMoto = (v.size() > 2 && v[2] == '1'); dirty = true; return; }
      if (v[1] == 'H') { hudMask = (uint8_t)atoi(v.c_str() + 2); dirty = true; return; }
      if (v[1] == 'W') { int n = atoi(v.c_str() + 2); appWzLim = (n > 0 && n <= 150) ? n : 0; dirty = true; return; }
      int n = atoi(v.c_str() + 1); spdLimit = (n > 0 && n <= 250) ? n : 0; if (!spdLimit) spdOver = false; dirty = true;
      return;
    }
    if (v.size() >= 2 && v[0] == 'G') { langEn = (v[1] == '1'); cfgSaveDirty = true; viewDirty = true; dirty = true; aodNeedDraw = true; return; }   // G0 = Viet, G1 = English
    if (v.size() >= 2 && v[0] == 'M') { mapEnabled = (v[1] == '1'); viewDirty = true; dirty = true; }
    if (v.size() >= 2 && v[0] == 'D') { routeOn = (v[1] == '1'); viewDirty = true; dirty = true; }   // da chon diem den
    if (v[0] == 'P') { viewDirty = true; rotDirty = true; }
    if (v.size() >= 2 && v[0] == 'X') pendingReset = (v[1] == '1') ? 2 : 1;   // X0 = reset ket noi, X1 = khoi dong lai                                          // dien thoai hoi lai trang thai
    if (v.size() >= 2 && v[0] == 'R' && v[1] >= '0' && v[1] <= '3') pendingRot = v[1] - '0';   // xu ly trong loop()
    if (!v.empty() && v[0] == 'I') pendingIntro = 2000;                                           // xem thu intro
    if (!v.empty() && v[0] == 'N') {                      // N<ten>|<tinh nang 1>|<tinh nang 2>
      std::string body = v.substr(1);
      size_t a = body.find('|');
      size_t b = (a == std::string::npos) ? std::string::npos : body.find('|', a + 1);
      std::string n = body.substr(0, a);
      std::string f1 = (a == std::string::npos) ? "" : body.substr(a + 1, (b == std::string::npos) ? std::string::npos : b - a - 1);
      std::string f2 = (b == std::string::npos) ? "" : body.substr(b + 1);
      cleanCopy(uName, sizeof(uName), n, false);
      if (!f1.empty()) cleanCopy(uF1, sizeof(uF1), f1, false);
      if (!f2.empty()) cleanCopy(uF2, sizeof(uF2), f2, false);
      namesDirty = true;
    }
  }
};

// Gui kem gia tri (thu vien chep ngay tung tin). notify() khong doi so chi bao "da doi" va doc gia tri luc gui that:
// 2 lenh lien tiep (vd FWV roi PC:1) thi tin dau bi tin sau de mat => app khong nhan duoc phien ban.
void sendCmd(const char *cmd) {
  if (!bleConnected || !ctrlChar) return;
  size_t n = strlen(cmd);
  ctrlChar->setValue((const uint8_t *)cmd, n);
  ctrlChar->notify((const uint8_t *)cmd, n);
}

// Lenh dieu khien nhac: desktop mode => chi gui cho laptop (dien thoai khong bi dung / doi bai theo)
void sendMusicCmd(const char *cmd) {
  if (!bleConnected || !ctrlChar) return;
  if (pcConn == 0xFFFF) { sendCmd(cmd); return; }
  ctrlChar->notify((const uint8_t *)cmd, strlen(cmd), pcConn);
}

// Bao cho dien thoai biet man hinh dang hien (de no chi tai ban do / anh bia khi can)
void sendView() {
  const char *v = !viewMap ? "VIEW_MUSIC" : (MAP_SOURCE == 0 ? "VIEW_MAPSD" : "VIEW_MAP");
  sendCmd(v);
}

// =====================================================================
//     WAZE HUD LINK (HLP/1): Waze ban co HUD Link noi BLE toi ESP32
// =====================================================================
// Theo tai lieu HudLink: TX (Android ghi, write with response), RX (notify, CCCD 0x2902), JSON moi dong ket thuc '\n', <= 512 byte.
// ESP32 gui "dev" ngay khi Android bat notify; tra "pong" cho "ping" (5 s/lan); doc "lim"/"spd" tu tin "s".
#define HLP_SVC_UUID  "8a7e0001-4d6e-4c48-9a9d-484c504c0001"
#define HLP_TX_UUID   "8a7e0002-4d6e-4c48-9a9d-484c504c0001"
#define HLP_RX_UUID   "8a7e0003-4d6e-4c48-9a9d-484c504c0001"
#define HLP_CAP_UUID  "8a7e0004-4d6e-4c48-9a9d-484c504c0001"
#define HLP_RING 2048
NimBLECharacteristic *hlpRx = nullptr;
static uint8_t hlpRing[HLP_RING];
static volatile uint16_t hlpHead = 0, hlpTail = 0;
static volatile bool hlpDevPending = false;

class HlpTxCB : public NimBLECharacteristicCallbacks {        // chi chep vao vong dem roi thoat nhanh (xu ly trong loop)
  void onWrite(NimBLECharacteristic *c, NimBLEConnInfo &info) override {
    std::string v = c->getValue();
    hlpConn = info.getConnHandle();
    for (size_t i = 0; i < v.size(); i++) {
      uint16_t nh = (uint16_t)((hlpHead + 1) % HLP_RING);
      if (nh == hlpTail) break;                                 // day: bo phan con lai (dong hong se duoc bo qua o '\n' ke)
      hlpRing[hlpHead] = (uint8_t)v[i]; hlpHead = nh;
    }
  }
};
class HlpRxCB : public NimBLECharacteristicCallbacks {
  void onSubscribe(NimBLECharacteristic *c, NimBLEConnInfo &info, uint16_t subValue) override {
    if (subValue & 1) { hlpConn = info.getConnHandle(); hlpDevPending = true; }
  }
};

void hlpSend(const char *line) {
  if (!hlpRx || hlpConn == BLE_HS_CONN_HANDLE_NONE || !bleServer) return;
  static char fr[520];
  size_t n = strlen(line); if (n + 1 > sizeof(fr)) return;
  memcpy(fr, line, n); fr[n++] = '\n';
  uint16_t mtu = bleServer->getPeerMTU(hlpConn);
  size_t pay = mtu > 3 ? mtu - 3 : 20;
  for (size_t off = 0; off < n; off += pay) {
    size_t k = n - off; if (k > pay) k = pay;
    bool ok = false;
    for (int a = 0; a < 3 && !ok; a++) { ok = hlpRx->notify((const uint8_t *)fr + off, k, hlpConn); if (!ok) delay(5); }
    if (!ok) return;
  }
}

// Tim gia tri cua khoa JSON (dang "key" : value), tra con tro toi ky tu dau cua gia tri
static const char *jVal(const char *s, const char *key) {
  char k[16]; snprintf(k, sizeof(k), "\"%s\"", key);
  const char *p = s;
  while ((p = strstr(p, k)) != nullptr) {
    const char *q = p + strlen(k);
    while (*q == ' ' || *q == '\t') q++;
    if (*q == ':') { q++; while (*q == ' ' || *q == '\t') q++; return q; }
    p = q;
  }
  return nullptr;
}
static int jInt(const char *s, const char *key, int def) { const char *q = jVal(s, key); return (q && (*q == '-' || (*q >= '0' && *q <= '9'))) ? atoi(q) : def; }
static bool jType(const char *s, const char *t) {
  const char *q = jVal(s, "t"); if (!q || *q != '"') return false;
  size_t n = strlen(t); return !strncmp(q + 1, t, n) && q[1 + n] == '"';
}

void hlpLine(const char *ln) {
  if (jInt(ln, "v", 0) != 1) return;
  if (jType(ln, "ping")) { hlpSend("{\"v\":1,\"t\":\"pong\"}"); return; }
  if (jType(ln, "s")) {
    int lim = jInt(ln, "lim", 0), spd = jInt(ln, "spd", -1);
    bool first = (wzAt == 0);
    wzSpd = spd; wzAt = millis();
    int a1 = jInt(ln, "alr", 0), a2 = jInt(ln, "alrD", -1), a3 = jInt(ln, "alrV", 0), a4 = jInt(ln, "avg", 0), a5 = jInt(ln, "avgL", 0);
    if (a1 != wzAlr || a2 != wzAlrD || a3 != wzAlrV || a4 != wzAvg || a5 != wzAvgL) dirty = true;
    wzAlr = a1; wzAlrD = a2; wzAlrV = a3; wzAvg = a4; wzAvgL = a5;
    if (lim < 0 || lim > 150) lim = 0;
    if (lim != wzLim || first) { wzLim = lim; char b[16]; snprintf(b, sizeof(b), "WZ:%d", lim); sendCmd(b); dirty = true; }
    return;
  }
  if (jType(ln, "hi")) { wzAt = 0; wzLim = 0; return; }        // phien moi: xoa trang thai cu
  if (jType(ln, "bye")) { wzAt = 0; wzLim = 0; sendCmd("WZ:-1"); dirty = true; return; }
}

void hlpPoll() {
  static char ln[512]; static int n = 0; static bool ovf = false;
  if (hlpDevPending) {
    hlpDevPending = false;
    char d[360];
    snprintf(d, sizeof(d), "{\"v\":1,\"t\":\"dev\",\"name\":\"ESP32-NaviMusic\",\"fw\":\"" FW_VERSION "\",\"proto\":[1],"
             "\"disp\":{\"w\":%d,\"h\":%d,\"color\":1},\"can\":[\"speed\",\"limit\",\"alerts\",\"avgzone\"],"
             "\"want\":{\"rate\":4,\"fields\":[\"nav\",\"spd\",\"lim\",\"over\",\"alr\",\"alrD\",\"alrV\",\"avg\",\"avgL\"]},\"transport\":\"ble\"}", NAT_W, NAT_H);
    hlpSend(d);
  }
  int budget = 1500;                                              // khong om loop qua lau
  while (hlpTail != hlpHead && budget-- > 0) {
    char c = (char)hlpRing[hlpTail]; hlpTail = (uint16_t)((hlpTail + 1) % HLP_RING);
    if (c == '\n') {
      if (!ovf && n > 0) { if (ln[n - 1] == '\r') n--; ln[n] = 0; hlpLine(ln); }
      n = 0; ovf = false;
    } else if (!ovf) {
      if (n >= (int)sizeof(ln) - 1) ovf = true; else ln[n++] = c;
    }
  }
  if (halAt && millis() - halAt > 6000) { halAt = 0; dirty = true; }          // canh bao tu app cu qua: an
  if (wzAt && millis() - wzAt > 3000) { wzAt = 0; wzLim = 0; sendCmd("WZ:-1"); dirty = true; }   // > 3 s khong co tin: mat Waze
}

void bleInit() {
  NimBLEDevice::init("ESP32-NaviMusic");
  NimBLEDevice::setMTU(247);
  NimBLEServer *srv = NimBLEDevice::createServer();
  bleServer = srv;
  srv->setCallbacks(new ServerCB());
  NimBLEService *svc = srv->createService(SVC_UUID);

  NimBLECharacteristic *g = svc->createCharacteristic(GPS_UUID, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
  g->setCallbacks(new GpsCB());
  NimBLECharacteristic *m = svc->createCharacteristic(MEDIA_UUID, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
  m->setCallbacks(new MediaCB());
  ctrlChar = svc->createCharacteristic(CTRL_UUID, NIMBLE_PROPERTY::NOTIFY | NIMBLE_PROPERTY::READ);
  NimBLECharacteristic *im = svc->createCharacteristic(IMG_UUID, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
  im->setCallbacks(new ImgCB(&mapRx));
  NimBLECharacteristic *nv = svc->createCharacteristic(NAV_UUID, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
  nv->setCallbacks(new NavCB());
  NimBLECharacteristic *ni = svc->createCharacteristic(NAVICON_UUID, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
  ni->setCallbacks(new NavIconCB());
  NimBLECharacteristic *cv = svc->createCharacteristic(COVER_UUID, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
  cv->setCallbacks(new ImgCB(&coverRx));
  NimBLECharacteristic *cf = svc->createCharacteristic(CFG_UUID, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
  cf->setCallbacks(new CfgCB());
  NimBLECharacteristic *ao = svc->createCharacteristic(AOD_UUID, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
  ao->setCallbacks(new AodCB());
  NimBLECharacteristic *nt = svc->createCharacteristic(NOTIF_UUID, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
  nt->setCallbacks(new NotifCB());
  NimBLECharacteristic *ly = svc->createCharacteristic(LYR_UUID, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
  NimBLECharacteristic *ot = svc->createCharacteristic(OTA_UUID, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
  ot->setCallbacks(new OtaCB());
  ly->setCallbacks(new LyrCB());

  svc->start();

  NimBLEService *hs = srv->createService(HLP_SVC_UUID);           // dich vu Waze HUD Link
  NimBLECharacteristic *htx = hs->createCharacteristic(HLP_TX_UUID, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
  htx->setCallbacks(new HlpTxCB());
  hlpRx = hs->createCharacteristic(HLP_RX_UUID, NIMBLE_PROPERTY::NOTIFY);
  hlpRx->setCallbacks(new HlpRxCB());
  NimBLECharacteristic *hcap = hs->createCharacteristic(HLP_CAP_UUID, NIMBLE_PROPERTY::READ);
  hcap->setValue(std::string("{\"v\":1,\"caps\":{\"transport\":\"ble\",\"maxFrame\":512}}\n"));
  hs->start();

  // Goi quang ba chinh (31 byte): co + UUID Waze HUD (Waze loc thiet bi theo UUID nay).
  // Goi phu (scan response): UUID NaviMusic + ten ngan. App NaviMusic loc theo ca hai.
  NimBLEAdvertising *adv = NimBLEDevice::getAdvertising();
  adv->enableScanResponse(true);
  NimBLEAdvertisementData ad, sr;
  ad.setFlags(0x02);                                  // LE General Discoverable (thu vien tu them BR/EDR not supported)
  ad.setCompleteServices(NimBLEUUID(HLP_SVC_UUID));
  sr.setCompleteServices(NimBLEUUID(SVC_UUID));
  sr.setName("NaviMusic");
  adv->setAdvertisementData(ad);
  adv->setScanResponseData(sr);
  adv->start();
}

// =====================================================================
//              BAN DO = ANH DO DIEN THOAI GUI (MAP_SOURCE 1)
// =====================================================================
// ---- Giai ma anh bia (<= 320x320) ----
int coverCb(JPEGDRAW *p) {
  for (int r = 0; r < p->iHeight; r++) {
    int y = p->y + r;
    if (y < 0 || y >= coverH) continue;
    int x = p->x, w = p->iWidth, sx = 0;
    if (x < 0) { sx = -x; w += x; x = 0; }
    if (x + w > coverW) w = coverW - x;
    if (w <= 0) continue;
    memcpy(coverFrame + (size_t)y * coverW + x, p->pPixels + r * p->iWidth + sx, w * 2);
  }
  return 1;
}

void decodeCover() {
  bool ok = false;
  if (coverRx.buf && coverFrame && jpeg.openRAM(coverRx.buf, (int)coverRx.total, coverCb)) {
    int w = jpeg.getWidth(), h = jpeg.getHeight();
    if (w > 0 && h > 0 && w <= 320 && h <= 320) {
      coverW = w; coverH = h;
      jpeg.setPixelType(RGB565_LITTLE_ENDIAN);
      ok = jpeg.decode(0, 0, 0);
    }
    jpeg.close();
  }
  haveCover = ok;
  coverGen = coverGen + 1;
  coverRx.ready = false;
  dirty = true;
}

#if MAP_SOURCE == 1

int imgCb(JPEGDRAW *p) {
  for (int r = 0; r < p->iHeight; r++) {
    int y = p->y + r;
    if (y < 0 || y >= mapH) continue;
    int x = p->x, w = p->iWidth, sx = 0;
    if (x < 0) { sx = -x; w += x; x = 0; }
    if (x + w > mapW) w = mapW - x;
    if (w <= 0) continue;
    memcpy(mapFrame + (size_t)y * mapW + x, p->pPixels + r * p->iWidth + sx, w * 2);
  }
  return 1;
}

void decodeFrame() {
  bool ok = false;
  if (jpeg.openRAM(mapRx.buf, (int)mapRx.total, imgCb)) {
    int w = jpeg.getWidth(), h = jpeg.getHeight();
    if (w > 0 && h > 0 && w <= 480 && h <= 480 && (size_t)w * h <= (size_t)NAT_W * NAT_H) {
      mapW = w; mapH = h;
      jpeg.setPixelType(RGB565_LITTLE_ENDIAN);
      ok = jpeg.decode(0, 0, 0);
    }
    jpeg.close();
  }
  if (ok) { frameMeta = mapRx.meta; haveFrame = true; frameMs = millis(); decodeFail = false; }
  else decodeFail = true;
  mapRx.ready = false;            // cho phep nhan anh ke tiep
  dirty = true;
}

// Vi tri hien tai (pixel) so voi tam anh, co xoay theo bearing cua anh
bool phoneOffset(const Gps &g, float &x, float &y) {
  if (!haveFrame || !g.valid || frameMeta.mpp <= 0) return false;
  float cl = cosf((float)frameMeta.lat * DEG_TO_RAD);
  float east = (float)((g.lon - frameMeta.lon) * 111320.0 * cl);
  float north = (float)((g.lat - frameMeta.lat) * 111320.0);
  float dx = east / frameMeta.mpp, dy = -north / frameMeta.mpp;
  float B = frameMeta.bearing * DEG_TO_RAD;
  x = dx * cosf(B) + dy * sinf(B);
  y = dy * cosf(B) - dx * sinf(B);
  return true;
}
#endif

// =====================================================================
//                  BAN DO OFFLINE TREN THE SD (MAP_SOURCE 0)
// =====================================================================
#if MAP_SOURCE == 0

#define COMP       768
#define TILE_MAX   65536
#define DRIFT_PX   64

SPIClass sdSPI(HSPI);
bool sdOk = false;
fs::FS *sdfs = nullptr;
char sdMsg[96] = "";
uint32_t availZ = 0;
uint16_t *comp = nullptr;
uint16_t *tileImg = nullptr;
uint8_t  *tileBuf = nullptr;
size_t   tileLen = 0;
bool     haveComp = false;
int      compZ = -1;
int32_t  compOx = 0, compOy = 0;
int      compLoaded = 0;
float    viewBearing = 0;
uint16_t *viewBuf = nullptr;      // anh ban do da lay mau theo huong man hinh hien tai

static void worldPx(double lat, double lon, int z, double &wx, double &wy) {
  double n = 256.0 * (double)(1UL << z);
  wx = (lon + 180.0) / 360.0 * n;
  double lr = lat * DEG_TO_RAD;
  wy = (1.0 - log(tan(lr) + 1.0 / cos(lr)) / M_PI) / 2.0 * n;
}

int tileCb(JPEGDRAW *p) {
  for (int r = 0; r < p->iHeight; r++) {
    int y = p->y + r;
    if (y < 0 || y >= 256) continue;
    int x = p->x, w = p->iWidth, sx = 0;
    if (x < 0) { sx = -x; w += x; x = 0; }
    if (x + w > 256) w = 256 - x;
    if (w <= 0) continue;
    memcpy(tileImg + y * 256 + x, p->pPixels + r * p->iWidth + sx, w * 2);
  }
  return 1;
}

bool loadTile(int z, int x, int y) {
  char path[48];
  snprintf(path, sizeof(path), TILE_DIR "/%d/%d/%d.jpg", z, x, y);
  if (!sdfs) return false;
  File f = sdfs->open(path, FILE_READ);
  if (!f) return false;
  size_t n = f.size();
  if (n == 0 || n > TILE_MAX) { f.close(); return false; }
  tileLen = f.read(tileBuf, n);
  f.close();
  return tileLen == n;
}

void blitTile(int dx, int dy) {
  for (int r = 0; r < 256; r++) {
    int y = dy + r;
    if (y < 0 || y >= COMP) continue;
    int x0 = dx, sx = 0, w = 256;
    if (x0 < 0) { sx = -x0; w += x0; x0 = 0; }
    if (x0 + w > COMP) w = COMP - x0;
    if (w <= 0) continue;
    memcpy(comp + (size_t)y * COMP + x0, tileImg + r * 256 + sx, w * 2);
  }
}

void buildComposite(int z, double wx, double wy) {
  int32_t ox = (int32_t)floor(wx) - COMP / 2;
  int32_t oy = (int32_t)floor(wy) - COMP / 2;
  for (size_t i = 0; i < (size_t)COMP * COMP; i++) comp[i] = C_NODATA;
  compLoaded = 0;
  int maxT = 1 << z;
  for (int ty = (oy >> 8); ty <= ((oy + COMP - 1) >> 8); ty++) {
    for (int tx = (ox >> 8); tx <= ((ox + COMP - 1) >> 8); tx++) {
      if (tx < 0 || ty < 0 || tx >= maxT || ty >= maxT) continue;
      if (!loadTile(z, tx, ty)) continue;
      if (jpeg.openRAM(tileBuf, (int)tileLen, tileCb)) {
        jpeg.setPixelType(RGB565_LITTLE_ENDIAN);
        if (jpeg.decode(0, 0, 0)) {
          blitTile(tx * 256 - ox, ty * 256 - oy);
          compLoaded++;
        }
        jpeg.close();
      }
    }
  }
  compOx = ox; compOy = oy; compZ = z; haveComp = true;
}

int nextZoom(int z, int dir) {
  for (int k = z + dir; k >= 0 && k <= 22; k += dir)
    if (availZ & (1u << k)) return k;
  return z;
}

static bool trySdMmc() {
  const uint32_t freqs[] = {20000, 10000, 4000};
  for (uint32_t f : freqs) {
    SD_MMC.setPins(SD_SCK, SD_MOSI, SD_MISO);
    if (SD_MMC.begin("/sdcard", true, false, f)) {
      if (SD_MMC.cardType() != CARD_NONE) {
        sdfs = &SD_MMC;
        snprintf(sdMsg, sizeof(sdMsg), "SD_MMC 1-bit %lu kHz, %lu MB", (unsigned long)f,
                 (unsigned long)(SD_MMC.cardSize() / 1048576ULL));
        return true;
      }
    }
    SD_MMC.end();
    delay(50);
  }
  return false;
}

static bool trySpi() {
  sdSPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  const uint32_t freqs[] = {10000000, 4000000, 1000000};
  for (uint32_t f : freqs) {
    if (SD.begin(SD_CS, sdSPI, f)) {
      if (SD.cardType() != CARD_NONE) {
        sdfs = &SD;
        snprintf(sdMsg, sizeof(sdMsg), "SPI %lu MHz, %lu MB", (unsigned long)(f / 1000000),
                 (unsigned long)(SD.cardSize() / 1048576ULL));
        return true;
      }
    }
    SD.end();
    delay(50);
  }
  return false;
}

void sdInit() {
  bool ok = false;
  strcpy(sdMsg, "");
#if SD_MODE != 0
  ok = trySdMmc();
#endif
#if SD_MODE != 1
  if (!ok) ok = trySpi();
#endif
  sdOk = ok;
  if (!ok) { snprintf(sdMsg, sizeof(sdMsg), "%s", T("Thu SD_MMC va SPI deu loi")); return; }

  availZ = 0;
  for (int z = 0; z <= 22; z++) {
    char p[24];
    snprintf(p, sizeof(p), TILE_DIR "/%d", z);
    File d = sdfs->open(p);
    if (d) {
      if (d.isDirectory()) availZ |= (1u << z);
      d.close();
    }
  }
  wantZoom = -1;
  for (int z = 16; z >= 0; z--) if (availZ & (1u << z)) { wantZoom = z; break; }
  if (wantZoom < 0) for (int z = 17; z <= 22; z++) if (availZ & (1u << z)) { wantZoom = z; break; }
  if (wantZoom < 0) wantZoom = 16;
}

bool sdDrawMap(const Gps &g, int rows, int &ax, int &ay) {
  if (!sdOk || !availZ || !g.valid || !viewBuf) return false;

#if MAP_HEADING_UP
  if (g.speed > 8) {                          // chi xoay khi dang chay that su
    float d = g.heading - viewBearing;
    while (d > 180) d -= 360;
    while (d < -180) d += 360;
    viewBearing += 0.5f * d;
    if (viewBearing < 0) viewBearing += 360;
    if (viewBearing >= 360) viewBearing -= 360;
  }
#else
  viewBearing = 0;
#endif

  ax = SW / 2;
  ay = land ? 190 : 260;

  double wx, wy;
  worldPx(g.lat, g.lon, wantZoom, wx, wy);
  if (!haveComp || compZ != wantZoom ||
      fabs(wx - (compOx + COMP / 2)) > DRIFT_PX || fabs(wy - (compOy + COMP / 2)) > DRIFT_PX) {
    buildComposite(wantZoom, wx, wy);
  }

  float B = viewBearing * DEG_TO_RAD;
  float cB = cosf(B), sB = sinf(B);
  const float s = 1.0f / (float)VIEW_SCALE;
  float cx = (float)(wx - compOx), cy = (float)(wy - compOy);
  int32_t dfx = (int32_t)(cB * s * 65536.0f);
  int32_t dfy = (int32_t)(sB * s * 65536.0f);

  for (int y = 0; y < rows; y++) {
    float vy = (float)(y - ay);
    float vx = (float)(-ax);
    float mx = vx * cB - vy * sB;
    float my = vx * sB + vy * cB;
    int32_t fx = (int32_t)((cx + mx * s) * 65536.0f);
    int32_t fy = (int32_t)((cy + my * s) * 65536.0f);
    uint16_t *row = viewBuf + (size_t)y * SW;
    for (int x = 0; x < SW; x++) {
      int32_t ix = fx >> 16, iy = fy >> 16;
      row[x] = ((uint32_t)ix < COMP && (uint32_t)iy < COMP) ? comp[(size_t)iy * COMP + ix] : C_NODATA;
      fx += dfx; fy += dfy;
    }
  }
  gfx->draw16bitRGBBitmap(0, 0, viewBuf, SW, rows);   // di qua ham ve cua thu vien => dung huong xoay

  int attrY = land ? 250 : 354;                       // ghi cong nguon OpenStreetMap
  gfx->fillRect(0, attrY, 190, 14, C_BG);
  gfx->setTextSize(1); gfx->setTextColor(C_TXT);
  gfx->setCursor(4, attrY + 4);
  gfx->print("(c) OpenStreetMap contributors");
  return true;
}
#endif  // MAP_SOURCE == 0

// ============================ CAM UNG + BO CUC ============================
// Cam ung bao toa do theo huong GOC cua panel (doc). Doi sang toa do LOGIC theo huong dang xoay
// (cong thuc khop voi cach Arduino_Canvas ghi pixel khi setRotation).
static bool touchRawRead(int &x, int &y) {
  static const uint8_t cmd[8] = {0xB5, 0xAB, 0xA5, 0x5A, 0x00, 0x00, 0x00, 0x08};
  uint8_t b[8] = {0};
  Wire.beginTransmission(TOUCH_ADDR);
  Wire.write(cmd, 8);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom((uint16_t)TOUCH_ADDR, (uint8_t)8) != 8) return false;
  for (int i = 0; i < 8; i++) b[i] = Wire.read();
  if (b[1] == 0 || b[1] > 5) return false;
  int rx = ((b[2] & 0x0F) << 8) | b[3];
  int ry = ((b[4] & 0x0F) << 8) | b[5];
  if (rx >= NAT_W || ry >= NAT_H) return false;
  int nx = TOUCH_FLIP_X ? (NAT_W - 1 - rx) : rx;
  int ny = TOUCH_FLIP_Y ? (NAT_H - 1 - ry) : ry;
  switch (rot) {
    case 1:  x = ny;              y = NAT_W - 1 - nx; break;
    case 2:  x = NAT_W - 1 - nx;  y = NAT_H - 1 - ny; break;
    case 3:  x = NAT_H - 1 - ny;  y = nx;             break;
    default: x = nx;              y = ny;             break;
  }
  return true;
}

// ---- LUONG CAM UNG: doc chip cam ung ~100 lan/giay tren nhan 0, doc lap voi viec ve man hinh ----
// - Chong nhieu theo THOI GIAN: chip doi khi bao "0 diem" thoang qua khi dang giu tay => chi coi la nha tay khi mat diem >= 45 ms.
// - Moi lan cham (dat -> nha) duoc ghi vao hang doi kem moc thoi gian that => dem cham doi/3 lan chinh xac ca khi
//   vong lap chinh dang ban ve anh bia/chu chay/GIF (truoc day trong luc ve khong doc duoc cham => lot / dinh cac lan cham).
static Stroke strokeQ[16];
static volatile uint8_t sqHead = 0, sqTail = 0;
static portMUX_TYPE tmux = portMUX_INITIALIZER_UNLOCKED;
static volatile bool tDown = false;
static volatile int tX = 0, tY = 0;
static void touchTask(void *) {
  bool down = false; uint32_t lastSeen = 0; Stroke cur = {};
  for (;;) {
    int x = 0, y = 0;
    bool t = touchRawRead(x, y);
    uint32_t now = millis();
    if (t) {
      lastSeen = now;
      if (!down) { down = true; cur.t0 = now; cur.x0 = x; cur.y0 = y; cur.maxd = 0; }
      cur.x1 = x; cur.y1 = y;
      int d = abs(x - cur.x0); if (abs(y - cur.y0) > d) d = abs(y - cur.y0);
      if (d > cur.maxd) cur.maxd = d;
      portENTER_CRITICAL(&tmux); tDown = true; tX = x; tY = y; portEXIT_CRITICAL(&tmux);
    } else if (down && now - lastSeen >= 45) {
      down = false; cur.t1 = lastSeen;
      portENTER_CRITICAL(&tmux);
      tDown = false;
      uint8_t nh = (sqHead + 1) & 15;
      if (nh != sqTail) { strokeQ[sqHead] = cur; sqHead = nh; }
      portEXIT_CRITICAL(&tmux);
    }
    vTaskDelay(pdMS_TO_TICKS(sleepOn ? 40 : 8));
  }
}
// Trang thai cham hien tai (da chong nhieu) cho nut bam / bang thong bao / popup
bool readTouch(int &x, int &y) {
  portENTER_CRITICAL(&tmux); bool d = tDown; x = tX; y = tY; portEXIT_CRITICAL(&tmux);
  return d;
}
static bool touchPopStroke(Stroke &st) {
  bool ok = false;
  portENTER_CRITICAL(&tmux);
  if (sqTail != sqHead) { st = strokeQ[sqTail]; sqTail = (sqTail + 1) & 15; ok = true; }
  portEXIT_CRITICAL(&tmux);
  return ok;
}
static void lyChipRect(int &x, int &y, int &w, int &h);
static void recChipRect(int &x, int &y, int &w, int &h);
static void recAsk(int n);

void shadeTouch(bool t, int x, int y);
bool swipeDownCheck(bool t, int x, int y);
bool popTouch(bool t, int x, int y);
void callTouch(bool t, int x, int y);
Btn btns[] = {
  {0, 0, 0, 0, "V-", B_VOLD},
  {0, 0, 0, 0, "<<", B_PREV},
  {0, 0, 0, 0, "",   B_PLAY},
  {0, 0, 0, 0, ">>", B_NEXT},
  {0, 0, 0, 0, "V+", B_VOLU},
  {0, 0, 0, 0, "+",  B_ZIN},      // chi o man hinh ban do
  {0, 0, 0, 0, "-",  B_ZOUT},     // chi o man hinh ban do
  {0, 0, 0, 0, "",   B_MODE},     // AUTO / MAP / NHAC
  {0, 0, 0, 0, "XOAY", B_ROT},    // xoay man hinh
  {0, 0, 0, 0, "RST", B_RST},     // cham nhanh = reset ket noi, giu 1,5 giay = khoi dong lai ESP32
  {0, 0, 0, 0, "SYNC", B_SYNC},   // chi o man hinh nhac: yeu cau app gui lai nhac + anh bia
};

static void setBtn(int i, int x, int y, int w, int h) { btns[i].x = x; btns[i].y = y; btns[i].w = w; btns[i].h = h; }

// Dat vi tri nut theo (huong man hinh, man hinh dang hien)
void placeButtons() {
  setBtn(7, 0, 0, 0, 0);           // chip che do / xoay / reset da chuyen vao BANG THONG BAO (keo xuong)
  setBtn(8, 0, 0, 0, 0);
  setBtn(9, 0, 0, 0, 0);
  if (!land) setBtn(10, SW - 38, 392, 34, 32);   // icon SYNC: khu vuc dieu khien nhac (duoi)
  else       setBtn(10, SW - 42, 176, 36, 34);
  if (!land) {
    const int xs[5] = {5, 68, 131, 194, 257};
    for (int i = 0; i < 5; i++) setBtn(i, xs[i], 430, 58, 44);
    setBtn(5, SW - 48, 110, 42, 42);
    setBtn(6, SW - 48, 156, 42, 42);
  } else if (!viewMap) {           // ngang - man hinh nhac: cot dieu khien ben phai
    setBtn(1, 296, 222, 56, 42);
    setBtn(2, 358, 222, 56, 42);
    setBtn(3, 420, 222, 56, 42);
    setBtn(0, 296, 270, 88, 40);
    setBtn(4, 390, 270, 88, 40);
  } else {                         // ngang - man hinh ban do: thanh nhac o day
    const int xs[5] = {6, 62, 118, 174, 230};
    for (int i = 0; i < 5; i++) setBtn(i, xs[i], 274, 50, 40);
    setBtn(5, SW - 48, 110, 42, 42);
    setBtn(6, SW - 48, 156, 42, 42);
  }
}

void onButton(uint8_t id) {
  switch (id) {
    case B_VOLD: sendMusicCmd("VOL_DOWN");   break;
    case B_PREV: sendMusicCmd("PREV");       break;
    case B_PLAY: sendMusicCmd("PLAY_PAUSE"); break;
    case B_NEXT: sendMusicCmd("NEXT");       break;
    case B_VOLU: sendMusicCmd("VOL_UP");     break;
    case B_MODE: if (mapEnabled) uiMode = (uiMode + 1) % 3; break;
    case B_ROT:  pendingRot = (rot + 1) & 3; break;
    case B_SYNC: sendMusicCmd("SYNC"); break;                     // app: nap lai nhac + anh bia
#if MAP_SOURCE == 0
    case B_ZIN:  wantZoom = nextZoom(wantZoom, +1); break;
    case B_ZOUT: wantZoom = nextZoom(wantZoom, -1); break;
#else
    case B_ZIN:  sendCmd("ZOOM_IN");  break;     // dien thoai tai lai ban do voi zoom moi
    case B_ZOUT: sendCmd("ZOOM_OUT"); break;
#endif
  }
  dirty = true;
}

void handleTouch() {
  static uint32_t lastPoll = 0, lastAct = 0, rstDown = 0;
  static bool rstFired = false;
  if (millis() - lastPoll < 30) return;
  lastPoll = millis();
  int x = 0, y = 0;
  bool t = readTouch(x, y);
  if (t) lastTouchMs = millis();
  if (callOn) { callTouch(t, x, y); strokeCut = millis(); return; }   // the cuoc goi dang hien: chi nhan 2 nut
  if (millis() < aodTouchLock) { strokeCut = millis(); return; }   // vua thoat AOD: bo qua cham de khong bam nham nut
  if (!shadeOpen && popTouch(t, x, y)) { strokeCut = millis(); return; }      // cham vao popup thong bao
  if (shadeOpen) { shadeTouch(t, x, y); strokeCut = millis(); return; }      // bang thong bao dang mo
  if (swipeDownCheck(t, x, y)) { strokeCut = millis(); return; }             // vuot xuong tu mep tren => mo bang

  // Nut RST: cham nhanh = reset ket noi, giu >= 1,5 giay = khoi dong lai ESP32
  const Btn &rb = btns[9];
  bool inRst = t && x >= rb.x && x < rb.x + rb.w && y >= rb.y && y < rb.y + rb.h;
  if (inRst) {
    if (!rstDown) { rstDown = millis(); rstFired = false; }
    else if (!rstFired && millis() - rstDown > 1500) { pendingReset = 2; rstFired = true; }
    return;
  }
  if (rstDown) {
    if (!rstFired && millis() - rstDown > 40) pendingReset = 1;
    rstDown = 0; rstFired = false;
    return;
  }

  // ---- Cu chi tren anh bia (man hinh nhac), doc tu hang doi cua luong cam ung (moc thoi gian that) ----
  // vuot trai/phai = bai tiep/truoc; vuot len/xuong = am luong; cham doi = phat/tam dung; cham 3 lan = bat/tat loi
  static uint8_t tapN = 0;
  static uint32_t tapUp = 0;
  const uint32_t TAP_GAP = 280;                    // nha tay -> dat tay lan sau <= 280 ms thi tinh la cung chuoi
  auto fireTaps = [&]() {
    if (tapN == 2) { sendMusicCmd("PLAY_PAUSE"); flashDir = 2; flashUntil = millis() + 450; dirty = true; }
    else if (tapN >= 3 && lyrAvail) { lyrOn = !lyrOn; dirty = true; }
    tapN = 0;
  };
  Stroke st;
  while (touchPopStroke(st)) {
    if ((int32_t)(st.t0 - strokeCut) <= 0 || viewMap) continue;
    bool inCover = land ? (st.x0 < 288 && st.y0 >= 28) : (st.y0 >= 28 && st.y0 < 348);
    {                                                // ---- Nghe gan day ----
      int sdx = st.x1 - st.x0, sdy = st.y1 - st.y0;
      bool tap = st.maxd < 25 && st.t1 - st.t0 < 600;
      bool hswipe = abs(sdx) > 60 && abs(sdx) > 2 * abs(sdy) && st.t1 - st.t0 < 1200;
      if (deskOn) { recOpen = false; }                // desktop mode: khong co "Gan day" (lich su nhac cua dien thoai)
      else if (!land) {
        int cx, cy, cw, ch; recChipRect(cx, cy, cw, ch);
        if (st.x0 >= cx - 6 && st.x0 < cx + cw + 6 && st.y0 >= cy - 6 && st.y0 < cy + ch + 6) {
          if (tap) { recOpen = !recOpen; if (recOpen) recAsk(4); dirty = true; tapN = 0; }
          continue;
        }
        if (recOpen && inCover) {                    // bang dang mo: moi cham/vuot tren anh bia thuoc ve bang
          tapN = 0;
          if (hswipe) recAsk(4);
          else if (tap) {
            bool inPanel = st.x0 >= REC_PX && st.x0 < REC_PX + REC_PW && st.y0 >= REC_PY && st.y0 < REC_PY + REC_PH;
            if (!inPanel) recOpen = false;
            else for (int i = 0; i < recN && i < 4; i++)
              if (st.y0 >= REC_ROW_Y(i) && st.y0 < REC_ROW_Y(i) + REC_RH) { char b[16]; snprintf(b, sizeof(b), "RPLAY:%d", i); sendCmd(b); recOpen = false; break; }
          }
          dirty = true;
          continue;
        }
      } else if (st.x0 >= REC_LX && st.x0 < REC_LX + REC_LW && st.y0 >= 114 && st.y0 < REC_LROW_Y(3)) {
        if (hswipe) recAsk(3);
        else if (tap) for (int i = 0; i < recN && i < 3; i++)
          if (st.y0 >= REC_LROW_Y(i) && st.y0 < REC_LROW_Y(i) + 26) { char b[16]; snprintf(b, sizeof(b), "RPLAY:%d", i); sendCmd(b); break; }
        continue;
      }
    }
    if (inCover && lyrAvail) {                     // cham vao chip "Lyrics": bat/tat loi (cung doc tu hang doi => khong lot)
      int cx, cy, cw, ch; lyChipRect(cx, cy, cw, ch);
      if (st.x0 >= cx - 8 && st.x0 < cx + cw + 8 && st.y0 >= cy - 8 && st.y0 < cy + ch + 8) {
        if (st.maxd < 25 && st.t1 - st.t0 < 600) { lyrOn = !lyrOn; dirty = true; tapN = 0; }
        continue;
      }
    }
    if (!inCover) continue;
    int dx = st.x1 - st.x0, dy = st.y1 - st.y0;
    uint32_t dur = st.t1 - st.t0;
    if (abs(dx) > 60 && abs(dx) > 2 * abs(dy) && dur < 1200) {
      tapN = 0;
      if (dx < 0) { sendMusicCmd("NEXT"); flashDir = 1; } else { sendMusicCmd("PREV"); flashDir = -1; }
      flashUntil = millis() + 450; dirty = true;
    } else if (abs(dy) > 50 && abs(dy) > 2 * abs(dx) && dur < 1500) {
      tapN = 0;
      int n = abs(dy) / 60; if (n < 1) n = 1; if (n > 5) n = 5;
      char b[16]; snprintf(b, sizeof(b), "VOLS:%d", dy < 0 ? n : -n);
      sendMusicCmd(b);
      volDir = dy < 0 ? 1 : -1; volFlashUntil = millis() + 1200; dirty = true;
    } else if (st.maxd < 25 && dur < 400) {
      if (tapN && st.t0 - tapUp > TAP_GAP) fireTaps();      // chuoi cu da xong tu truoc
      tapN++; tapUp = st.t1;
    }
  }
  if (tapN && !t && millis() - tapUp > TAP_GAP) fireTaps();

  bool inCoverNow = t && !viewMap && (land ? (x < 288 && y >= 28) : (y >= 28 && y < 348));
  if (inCoverNow) return;                          // dang giu tay tren anh bia: khong bam nut

  if (!t) return;
  if (millis() - lastAct < 250) return;
  for (auto &b : btns) {
    if (b.id == B_RST) continue;
    if (viewMap && b.id == B_SYNC) continue;
    if (!viewMap && (b.id == B_ZIN || b.id == B_ZOUT)) continue;   // nut zoom chi co o man hinh ban do
    if (!mapEnabled && b.id == B_MODE) continue;
    if (x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h) {
      lastAct = millis();
      onButton(b.id);
      return;
    }
  }
}

// Doi huong man hinh (chay trong loop(), khong goi tu callback BLE)
void applyRotation(uint8_t r) {
  rot = r & 3;
  gfx->setRotation(rot);
  SW = gfx->width();
  SH = gfx->height();
  land = (rot & 1);
  rotDirty = true; viewDirty = true; dirty = true;
  aodItemDirty = true; aodNeedDraw = true;
#if MAP_SOURCE == 0
  haveComp = false;
#endif
}

// ============================ VE UI ============================
void txt(const char *s, int x, int y, uint8_t size, uint16_t col, int maxChars) {
  char t[96];
  if (maxChars > 90) maxChars = 90;
  strncpy(t, s, maxChars);
  t[maxChars] = 0;
  gfx->setTextSize(size);
  gfx->setTextColor(col);
  gfx->setCursor(x, y);
  gfx->print(t);
}

void txtCenter(const char *s, int cx, int y, uint8_t size, uint16_t col) {
  int w = strlen(s) * 6 * size;
  txt(s, cx - w / 2, y, size, col, 60);
}

// ---- Icon 565 (tao tu anh nguoi dung gui, nen = mau nut C_BTN) ----
#define ICON_SYNC_W 26
static const uint16_t ICON_SYNC[676] = {
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x632C,0x52AA,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0xA534,0xF79E,0x7BEF,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x5ACB,0xA534,0xDEDB,0xF7BE,0xFFFF,0xFFFF,0xBDD7,0x5ACB,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0xA534,0xFFDF,0xFFFF,0xFFFF,0xFFFF,0xFFDF,0xFFFF,0xFFFF,0x94B2,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x4248,0xCE79,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xF7BE,0xFFFF,0xDEDB,
  0x6B4D,0x39E7,0x39E7,0x39E7,0x4248,0x9CF3,0x4A69,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x3A07,0xD69A,0xFFFF,0xFFDF,0xFFFF,0xC618,0x6B4D,0x9CD3,
  0xB596,0x4208,0x39E7,0x39E7,0x39E7,0x7BEF,0xE73C,0xFFFF,0xD69A,0x3A07,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0xA534,0xFFFF,0xFFDF,0xFFDF,0x8430,0x39E7,
  0x39E7,0x4208,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x8410,0xFFFF,0xFFDF,0xFFFF,0xA534,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x5ACB,0xFFDF,0xFFFF,0xFFFF,0x8410,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x7BCF,0xFFFF,
  0xFFFF,0xFFDF,0x5ACB,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0xAD55,0xFFFF,0xFFFF,
  0xBDD7,0x39E7,0x3A07,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0xB5D6,0xFFFF,0xFFFF,0xAD55,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0xDEFB,
  0xFFFF,0xFFFF,0x5B0B,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x5B0B,0xFFFF,0xFFFF,0xDEFB,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x528A,0xFFDF,0xFFFF,0xE71C,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0xE71C,0xFFFF,0xFFDF,0x528A,0x39E7,0x39E7,
  0x39E7,0x39E7,0x5B0B,0xFFFF,0xFFFF,0xCE59,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0xCE59,0xFFFF,0xFFFF,0x5B0B,
  0x39E7,0x39E7,0x39E7,0x39E7,0x5B0B,0xFFFF,0xFFFF,0xCE59,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0xCE59,0xFFFF,
  0xFFFF,0x5B0B,0x39E7,0x39E7,0x39E7,0x39E7,0x528A,0xFFDF,0xFFFF,0xE71C,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0xE71C,0xFFFF,0xFFDF,0x4A89,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0xE71C,0xFFFF,0xFFFF,
  0x5B0B,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x5B0B,0xFFFF,0xFFFF,0xDEFB,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0xAD55,
  0xFFFF,0xFFFF,0xBDD7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x3A07,0x39E7,0xBDD7,0xFFFF,0xFFFF,0xAD55,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x5ACB,0xFFDF,0xFFFF,0xFFFF,0x7BCF,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x7BEF,0xFFFF,0xFFFF,0xFFDF,0x5ACB,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0xA534,0xFFFF,0xFFDF,0xFFFF,0x8410,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x4208,0x39E7,0x39E7,0x7C0F,0xFFDF,0xFFDF,0xFFFF,0xA534,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x3A07,0xD69A,0xFFFF,0xE73C,0x7BEF,0x39E7,
  0x39E7,0x39E7,0x4208,0xB596,0x94B2,0x630C,0xBDF7,0xFFFF,0xFFDF,0xFFFF,0xD69A,0x3A07,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x4A69,0x9CF3,0x4248,
  0x39E7,0x39E7,0x39E7,0x6B4D,0xDEDB,0xFFFF,0xF7BE,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xCE79,
  0x4248,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x94B2,0xFFFF,0xFFFF,0xFFDF,0xFFFF,0xFFFF,0xFFFF,0xFFDF,
  0xA534,0x3A07,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x5ACB,0xBDD7,0xFFFF,0xFFFF,0xF7BE,0xDEDB,
  0xA534,0x5ACB,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x7BEF,0xF79E,
  0xA534,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x52AA,0x632C,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,
};
#define ICON_ROT_W 22
static const uint16_t ICON_ROT[484] = {
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x5AEB,0x5B0B,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0xE73C,0xDEDB,0x52AA,0x9CF3,0xC638,0xE73C,0xEF5D,0xD69A,0xA534,
  0x632C,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0xEF7D,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xE71C,0xDEFB,0xFFFF,0xFFFF,0xFFFF,0xDEFB,
  0x630C,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0xFFFF,
  0xFFFF,0xFFFF,0xDEFB,0x39E7,0x39E7,0x39E7,0x39E7,0x5B0B,0xBDF7,0xFFFF,0xFFFF,0x8410,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x94D2,0xBDF7,0xDEDB,
  0xC638,0x39E7,0x39E7,0x3A07,0x39E7,0x39E7,0x39E7,0x7BCF,0xFFFF,0xCE79,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x73AE,0x6B4D,0x632C,0x52AA,0x4A49,0x4228,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0xC638,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xEF7D,
  0xD6BA,0xBDF7,0xA534,0x9492,0x73AE,0x632C,0x4248,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x4208,0xFFFF,0xFFFF,0x8C51,0xA534,0xBDD7,0xD6BA,0xEF5D,0xFFFF,0xFFFF,0xFFFF,0xFFFF,
  0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0x52CA,0x39E7,0x39E7,0x39E7,0x39E7,0x4A89,0xFFFF,
  0xF7BE,0x6B6D,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x4208,0x4A89,0x5AEB,0x6B8D,0x8450,
  0x9CD3,0xD69A,0xFFFF,0xA514,0x39E7,0x3A07,0x39E7,0x39E7,0x630C,0xFFFF,0xFFFF,0xFFFF,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0xCE79,
  0xFFFF,0x9CF3,0x39E7,0x3A07,0x39E7,0x39E7,0x73AE,0xFFFF,0xFFFF,0xDEFB,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x3A07,0x39E7,0x6B4D,0xFFFF,0xFFFF,0x8450,
  0x39E7,0x39E7,0x39E7,0x39E7,0x8430,0xFFFF,0xFFFF,0xD6BA,0x39E7,0x4208,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x73AE,0xFFFF,0xFFFF,0x73AE,0x39E7,0x39E7,
  0x3A07,0x39E7,0x9CF3,0xFFFF,0x9CF3,0x4248,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x4208,0x39E7,0x94B2,0xFFFF,0xFFFF,0x630C,0x39E7,0x39E7,0x3A07,0x39E7,
  0xA514,0xFFFF,0xD6BA,0x94D2,0x8450,0x6B8D,0x5AEB,0x4A89,0x4208,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x73AE,0xFFFF,0xFFFF,0x528A,0x39E7,0x39E7,0x39E7,0x39E7,0x52CA,0xFFFF,
  0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xEF5D,0xD6BA,0xBDD7,0xA514,
  0x9CD3,0xFFFF,0xFFFF,0x4228,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x4248,0x632C,0x73AE,
  0x9492,0xA534,0xBDF7,0xD6BA,0xEF7D,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,
  0xC638,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x4228,0x4A49,0x52AA,0x632C,0x6B4D,0x738E,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0xCE79,0xFFFF,0x73AE,0x39E7,0x39E7,0x39E7,
  0x3A07,0x39E7,0x39E7,0xC638,0xDEDB,0xC618,0x94D2,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x8410,0xFFFF,0xFFFF,0xBDF7,0x5B0B,0x39E7,0x39E7,0x39E7,
  0x39E7,0xDEFB,0xFFFF,0xFFFF,0xFFFF,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x630C,0xDEFB,0xFFFF,0xFFFF,0xFFFF,0xDEFB,0xE71C,0xFFFF,0xFFFF,
  0xFFFF,0xFFFF,0xEF7D,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x632C,0xA534,0xD69A,0xEF5D,0xE73C,0xC638,0x9CF3,0x52AA,0xDEDB,
  0xE73C,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x5B0B,0x5AEB,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,
};
#define ICON_RST_W 22
static const uint16_t ICON_RST[484] = {
  0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x4A89,0x94B2,0xCE79,0xEF7D,0xDF1C,0xFFFF,
  0xEF7D,0xCE79,0x9492,0x4A69,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x39E7,0x3A07,0x9CD3,0xEF7D,0xFFFF,0xFFFF,0x8C71,0x3104,0x94F3,0xD71B,0xF7FF,
  0xFFFF,0xEF7D,0x9CD3,0x3A07,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x52AA,
  0xD6BA,0xFFFF,0xFFFF,0xFFFF,0x630C,0xA209,0xF3F0,0x8A29,0x8A49,0x7A8A,0xD5F7,0xDF1C,
  0xFFFF,0xD6BA,0x52AA,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x528A,0xEF5D,0xE77D,0x94D3,
  0xFFFF,0xFFFF,0x9CD3,0x7A08,0xA26A,0x7249,0x8A8A,0x9208,0xD32D,0x926A,0x6B4D,0xF7DF,
  0xEF5D,0x528A,0x39E7,0x39E7,0x39E7,0x3A07,0xDEDB,0xC69A,0x6A29,0x6104,0x94D3,0xFFFF,
  0xFFFF,0xC638,0x4A49,0xC699,0xDF3C,0xAD96,0x6B0C,0x8A29,0xB26A,0x5228,0xE75D,0xDEDB,
  0x39E7,0x39E7,0x39E7,0x9CF3,0xFFFF,0x9B8E,0xBA8A,0x6A69,0xCE79,0xFFFF,0xFFDF,0xFFFF,
  0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xA575,0x6A28,0xC2AB,0x5228,0xFFFF,0x9CF3,0x39E7,
  0x4A69,0xF79E,0x8BCF,0xE36E,0x5A08,0xDF1C,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,
  0xFFFF,0xFFFF,0xFFDF,0xFFFF,0xC679,0x6A28,0xB26A,0x73AE,0xF79E,0x4A69,0x94B2,0xBE38,
  0x81C7,0x7A08,0xBE58,0xFFFF,0xFFDF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,
  0xFFFF,0xF7BE,0xFFFF,0x9D75,0x9249,0x79C7,0xD6FB,0x94B2,0xCE79,0x83AE,0xAA29,0x736E,
  0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,
  0xFFFF,0xFFFF,0x6AEB,0xA9E8,0x8C51,0xCE79,0xD6FB,0x82CB,0x9208,0xB5F7,0xEF5D,0x738E,
  0xBDD7,0xB5B6,0x8410,0xE71C,0x8430,0xA534,0xC618,0x7BCF,0xDEDB,0x7BEF,0x738E,0xFFFF,
  0x9D14,0x99C7,0x7AEB,0xEF7D,0xCEBA,0x8A49,0x8229,0xDF5D,0xD679,0x39C7,0x7BCF,0x73AE,
  0x738E,0xDEFB,0x4228,0xA534,0x8C71,0x5ACB,0xF79E,0x8C71,0x8C51,0xFFFF,0xBE38,0x89E8,
  0x8249,0xDF5D,0xC659,0x8A49,0x8249,0xE79E,0xD69A,0x0861,0x9CF3,0x8410,0x6B4D,0xDEDB,
  0x9492,0x5ACB,0x7BCF,0x5ACB,0xF79E,0xA514,0x9CF3,0xFFFF,0xC679,0x89C8,0x8208,0xD73C,
  0xBE38,0x8A8A,0x8229,0xD6FB,0xEF3C,0xC638,0xC638,0xBDF7,0x9492,0xDEFB,0x9492,0xB5B6,
  0xD69A,0x8C51,0xEF5D,0xDEDB,0xD69A,0xFFFF,0xB618,0x89A7,0x826A,0xD6FB,0xBE38,0x82EC,
  0x91E8,0xA555,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,
  0xFFFF,0xFFFF,0xFFFF,0xFFFF,0x8CB2,0xA166,0x832C,0xCE79,0x94B2,0x8C10,0xAA29,0x6B0C,
  0xFFFF,0xFFDF,0xFFFF,0xFFFF,0xFFDF,0xFFFF,0xFFDF,0xFFFF,0xFFFF,0xFFDF,0xFFFF,0xFFFF,
  0xFFDF,0xFFFF,0x6A6A,0x9946,0x94D3,0x94B2,0x4A69,0xB5F7,0x8A29,0x9229,0xA575,0xFFFF,
  0xFFDF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFDF,0xFFFF,0x84B2,
  0xA9C8,0x9A8B,0xC6BA,0x4A69,0x39E7,0x9CF3,0x8430,0xB249,0x6A28,0xBE38,0xFFFF,0xFFFF,
  0xFFDF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFDF,0xFFFF,0xFFFF,0xA596,0x79A7,0xC209,0xEF3D,
  0x9CF3,0x39E7,0x39E7,0x4208,0xCE9A,0x62CB,0xBA6A,0x7229,0x94F3,0xFFFF,0xFFFF,0xFFFF,
  0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xF7DF,0x8471,0x81C7,0xB1A7,0x6B4D,0xD6DB,0x4208,0x39E7,
  0x39E7,0x39E7,0x52AA,0xDF1B,0x6AEC,0xA229,0x9229,0x72EC,0x9CF3,0xC679,0xD71C,0xD71B,
  0xBE59,0x94B2,0x728A,0x99A7,0x9966,0x736D,0xEF5D,0x52AA,0x39E7,0x39E7,0x39E7,0x39E7,
  0x39E7,0x52AA,0xD6BA,0x94B2,0x7A29,0x99C8,0x99A7,0x89C7,0x8A08,0x89E8,0x8987,0x9946,
  0x9966,0x7208,0x9D34,0xD6BA,0x52AA,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x3A07,0x9CF3,0xC679,0x9CF3,0x8B8E,0x8A8A,0x8A09,0x8A09,0x8AAB,0x8BAE,0xA555,0xCEDB,
  0x9CF3,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,0x39E7,
  0x4A89,0x94B2,0xCE79,0xD71B,0xD73C,0xD73C,0xD73C,0xCE79,0x94B2,0x4A89,0x39E7,0x39E7,
  0x39E7,0x39E7,0x39E7,0x39E7,
};

bool mqActive = false;                   // co dong chu dai dang chay (can ve lai lien tuc)
struct Mq { uint32_t h; uint32_t t0; };
Mq mqs[19];                              // 0..2 = man hinh nhac, 4..13 = bang thong bao, 14..15 = popup, 16..18 = bang chi duong
bool navMq = false;                      // bang chi duong co dong chu dang chay (ve lai lien tuc ca o man hinh ban do)

static uint32_t strHash(const char *s) { uint32_t h = 5381; while (*s) h = h * 33 + (uint8_t)*s++; return h; }

// Ve 1 dong chu day du; neu dai hon w thi chay ngang (marquee). clipL = le trai cua vung nen de che phan chu tran.
void drawMarquee(int slot, const char *s, int x, int y, int w, uint8_t sz, uint16_t col, uint16_t bg, int clipL) {
  int tw = (int)strlen(s) * 6 * sz;
  gfx->setTextSize(sz);
  gfx->setTextColor(col);
  gfx->setTextWrap(false);
  if (tw <= w) {
    gfx->setCursor(x, y); gfx->print(s);
    gfx->setTextWrap(true);
    return;
  }
  mqActive = true;
  uint32_t hs = strHash(s);
  if (mqs[slot].h != hs) { mqs[slot].h = hs; mqs[slot].t0 = millis(); }   // bai moi: chay lai tu dau
  gfx->setTextWrap(true);
  // Chay chu: ve tung ky tu va CHI ve ky tu nam tron trong cua so [x, x+w] => khong bao gio tran ra ngoai
  // (ke ca khi xoay man hinh, ca khi ben canh la anh bia).
  const int cw = 6 * sz;                                  // be rong 1 ky tu
  const int n = (int)strlen(s);
  const int gapCh = (40 + cw - 1) / cw;                   // khoang trong giua 2 lan lap
  const int P = n + gapCh;
  uint32_t t = millis() - mqs[slot].t0;
  uint32_t off = (t < 1500) ? 0 : (((t - 1500) * 45UL / 1000UL) % (uint32_t)(P * cw));
  int start = (int)(off / cw), sub = (int)(off % cw);
  gfx->fillRect(x, y, w, sz * 8, bg);                     // xoa dong cu trong cua so
  for (int j = 0; j * cw - sub < w + cw; j++) {
    int px = x - sub + j * cw;
    if (px < x || px + cw > x + w) continue;
    int ci = (start + j) % P;
    char ch = (ci < n) ? s[ci] : ' ';
    if (ch != ' ') gfx->drawChar(px, y, (unsigned char)ch, col, bg);   // dung co chu da dat bang setTextSize(sz)
  }
}

void drawIconChip(const Btn &b, const uint16_t *ic, int n) {
  gfx->fillRoundRect(b.x, b.y + 2, b.w, b.h - 4, 6, C_BTN);
  gfx->draw16bitRGBBitmap(b.x + (b.w - n) / 2, b.y + (b.h - n) / 2, (uint16_t *)ic, n, n);
}

void drawSyncBtn() {
  const Btn &b = btns[10];
  gfx->fillRoundRect(b.x, b.y, b.w, b.h, 8, C_BTN);
  gfx->draw16bitRGBBitmap(b.x + (b.w - ICON_SYNC_W) / 2, b.y + (b.h - ICON_SYNC_W) / 2, (uint16_t *)ICON_SYNC, ICON_SYNC_W, ICON_SYNC_W);
}

// ---- ICON KIEU NOTHING: net manh bo tron, mot mau, ve bang net (khong dung anh) ----
enum { NI_RESET, NI_EXIT, NI_CLEAR, NI_CLOCK, NI_IMAGE, NI_AOD, NI_ROTATE };
static void nLine(int x0, int y0, int x1, int y1, uint16_t c) {
  gfx->drawLine(x0, y0, x1, y1, c); gfx->drawLine(x0 + 1, y0, x1 + 1, y1, c); gfx->drawLine(x0, y0 + 1, x1, y1 + 1, c);
}
static void nArc(int cx, int cy, int r, float a0, float a1, uint16_t c) {
  for (float a = a0; a <= a1; a += 0.07f) gfx->fillCircle(cx + (int)lroundf(cosf(a) * r), cy + (int)lroundf(sinf(a) * r), 1, c);
}
static void nArrowHead(int cx, int cy, int r, float a, int h, uint16_t c) {      // mui ten cuoi cung tron tai goc a (di theo chieu tang)
  float px = cx + cosf(a) * r, py = cy + sinf(a) * r;
  float tx = -sinf(a), ty = cosf(a), nx = cosf(a), ny = sinf(a);
  gfx->fillTriangle((int)lroundf(px + tx * h), (int)lroundf(py + ty * h), (int)lroundf(px + nx * h * 0.9f), (int)lroundf(py + ny * h * 0.9f),
                    (int)lroundf(px - nx * h * 0.9f), (int)lroundf(py - ny * h * 0.9f), c);
}
// (cx,cy) = tam, r = ban kinh khung icon (9 = 22 px)
static void nIcon(int k, int cx, int cy, uint16_t c, int r) {
  float u = r / 9.0f;
  auto P = [&](float v) { return (int)lroundf(v * u); };
  switch (k) {
    case NI_RESET:                                   // vong tron hoi ra (mo mot khe tren) + mui ten
      nArc(cx, cy, P(7), 0.55f, 5.35f, c); nArrowHead(cx, cy, P(7), 5.35f, P(4), c); break;
    case NI_ROTATE:                                  // khung vuong nho + cung xoay
      gfx->drawRoundRect(cx - P(3), cy - P(3), P(6) + 1, P(6) + 1, 1, c);
      nArc(cx, cy, P(8), 3.6f, 6.0f, c); nArrowHead(cx, cy, P(8), 6.0f, P(3), c); break;
    case NI_EXIT:                                    // vong tron + dau X
      nArc(cx, cy, P(9), 0, 6.3f, c);
      nLine(cx - P(3.5f), cy - P(3.5f), cx + P(3.5f), cy + P(3.5f), c); nLine(cx + P(3.5f), cy - P(3.5f), cx - P(3.5f), cy + P(3.5f), c); break;
    case NI_CLEAR:                                   // thung rac nho
      nLine(cx - P(7), cy - P(5), cx + P(7), cy - P(5), c);
      nLine(cx - P(2), cy - P(8), cx + P(2), cy - P(8), c);
      gfx->drawRoundRect(cx - P(5), cy - P(3), P(10) + 1, P(11), 2, c);
      nLine(cx - P(2), cy, cx - P(2), cy + P(5), c); nLine(cx + P(2), cy, cx + P(2), cy + P(5), c); break;
    case NI_CLOCK:                                   // dong ho: vong + 2 kim
      nArc(cx, cy, P(9), 0, 6.3f, c); nLine(cx, cy, cx, cy - P(5.5f), c); nLine(cx, cy, cx + P(4), cy + P(2), c); gfx->fillCircle(cx, cy, 1, c); break;
    case NI_IMAGE:                                   // anh: khung bo tron + nui + cham
      gfx->drawRoundRect(cx - P(9), cy - P(7), P(18) + 1, P(14) + 1, 3, c);
      gfx->fillCircle(cx + P(4), cy - P(2.5f), P(1.6f) < 1 ? 1 : P(1.6f), c);
      nLine(cx - P(7), cy + P(5), cx - P(2), cy - P(0.5f), c); nLine(cx - P(2), cy - P(0.5f), cx + P(1.5f), cy + P(3), c); nLine(cx + P(1.5f), cy + P(3), cx + P(3.5f), cy + P(1), c); break;
    default:                                         // NI_AOD: vong cham (man hinh cho)
      nArc(cx, cy, P(9), 0, 6.3f, c); gfx->fillCircle(cx, cy, P(3), c); break;
  }
}

void drawBtn(const Btn &b, const char *label0) {
  const char *label = T(label0);
  if (!strcmp(label0, "XOAY") || !strcmp(label0, "RST")) {
    gfx->fillRoundRect(b.x, b.y, b.w, b.h, 8, C_BTN);
    int rr = (b.h < b.w ? b.h : b.w) / 3; if (rr > 9) rr = 9; if (rr < 5) rr = 5;
    nIcon(!strcmp(label0, "XOAY") ? NI_ROTATE : NI_RESET, b.x + b.w / 2, b.y + b.h / 2, C_TXT, rr);
    return;
  }
  gfx->fillRoundRect(b.x, b.y, b.w, b.h, 8, C_BTN);
  int w = strlen(label) * 12;
  txt(label, b.x + (b.w - w) / 2, b.y + (b.h - 16) / 2, 2, C_TXT, 8);
}

void drawChip(const Btn &b, const char *label0) {
  const char *label = T(label0);
  if (!strcmp(label0, "XOAY") || !strcmp(label0, "RST")) {
    gfx->fillRoundRect(b.x, b.y + 2, b.w, b.h - 4, 6, C_BTN);
    nIcon(!strcmp(label0, "XOAY") ? NI_ROTATE : NI_RESET, b.x + b.w / 2, b.y + b.h / 2, C_TXT, 7);
    return;
  }
  gfx->fillRoundRect(b.x, b.y + 2, b.w, b.h - 4, 6, C_BTN);
  txtCenter(label, b.x + b.w / 2, b.y + 9, 1, C_TXT);
}

void drawArrow(float cx, float cy, float headingDeg) {
  float th = headingDeg * DEG_TO_RAD;
  float c = cosf(th), s = sinf(th);
  auto rot = [&](float px, float py, int16_t &ox, int16_t &oy) {
    ox = (int16_t)(cx + px * c - py * s);
    oy = (int16_t)(cy + px * s + py * c);
  };
  int16_t x1, y1, x2, y2, x3, y3;
  rot(0, -20, x1, y1); rot(-13, 14, x2, y2); rot(13, 14, x3, y3);
  gfx->fillTriangle(x1, y1, x2, y2, x3, y3, C_TXT);
  rot(0, -14, x1, y1); rot(-8, 10, x2, y2); rot(8, 10, x3, y3);
  gfx->fillTriangle(x1, y1, x2, y2, x3, y3, C_ACC);
}

// Mui ten re: 0 thang, 1 trai, 2 phai, 3 quay dau, 4 vong xuyen, 5 nhe trai, 6 nhe phai, 7 den noi
void drawManeuver(int code, int cx, int cy) {
  const uint16_t W = C_TXT;
  switch (code) {
    case 0:
      gfx->fillRect(cx - 3, cy - 4, 6, 26, W);
      gfx->fillTriangle(cx, cy - 22, cx - 13, cy - 3, cx + 13, cy - 3, W);
      break;
    case 1:
      gfx->fillRect(cx + 3, cy - 2, 6, 24, W);
      gfx->fillRect(cx - 12, cy - 8, 21, 6, W);
      gfx->fillTriangle(cx - 24, cy - 5, cx - 11, cy - 17, cx - 11, cy + 7, W);
      break;
    case 2:
      gfx->fillRect(cx - 9, cy - 2, 6, 24, W);
      gfx->fillRect(cx - 9, cy - 8, 21, 6, W);
      gfx->fillTriangle(cx + 24, cy - 5, cx + 11, cy - 17, cx + 11, cy + 7, W);
      break;
    case 3:
      gfx->fillRect(cx + 6, cy - 14, 6, 36, W);
      gfx->fillRect(cx - 8, cy - 20, 20, 6, W);
      gfx->fillRect(cx - 8, cy - 20, 6, 24, W);
      gfx->fillTriangle(cx - 5, cy + 20, cx - 17, cy + 4, cx + 7, cy + 4, W);
      break;
    case 4:
      for (int r = 11; r <= 15; r++) gfx->drawCircle(cx, cy + 2, r, W);
      gfx->fillRect(cx - 3, cy + 14, 6, 10, W);
      gfx->fillTriangle(cx + 4, cy - 18, cx + 18, cy - 8, cx + 4, cy - 6, W);
      break;
    case 5:
      for (int d = -2; d <= 2; d++) gfx->drawLine(cx + 8 + d, cy + 22, cx - 6 + d, cy - 8, W);
      gfx->fillTriangle(cx - 14, cy - 22, cx - 22, cy - 4, cx + 2, cy - 12, W);
      break;
    case 6:
      for (int d = -2; d <= 2; d++) gfx->drawLine(cx - 8 + d, cy + 22, cx + 6 + d, cy - 8, W);
      gfx->fillTriangle(cx + 14, cy - 22, cx + 22, cy - 4, cx - 2, cy - 12, W);
      break;
    case 7:
      gfx->fillCircle(cx, cy - 4, 14, W);
      gfx->fillCircle(cx, cy - 4, 6, C_NAV);
      gfx->fillTriangle(cx - 10, cy + 6, cx + 10, cy + 6, cx, cy + 22, W);
      break;
    default:
      txt("?", cx - 9, cy - 12, 3, W, 1);
  }
}

// Vi tri cat chuoi o dau cach gan nhat (toi da maxc ky tu)
int cutAt(const char *s, int maxc) {
  int n = strlen(s);
  if (n <= maxc) return n;
  for (int i = maxc; i > maxc / 2; i--) if (s[i] == ' ') return i;
  return maxc;
}

// Ve chuoi tu xuong dong, toi da `lines` dong
void drawWrapped(const char *s, int x, int y, uint8_t size, uint16_t col, int maxc, int lines, int lh) {
  char buf[100];
  strncpy(buf, s, 99); buf[99] = 0;
  const char *p = buf;
  for (int i = 0; i < lines && *p; i++) {
    int cut = cutAt(p, maxc);
    char tmp[96];
    int n = cut > 90 ? 90 : cut;
    strncpy(tmp, p, n); tmp[n] = 0;
    txt(tmp, x, y + i * lh, size, col, n);
    p += cut;
    while (*p == ' ') p++;
  }
}

void drawNavBanner(const Nav &n, bool iconOk) {
  gfx->fillRect(0, 28, SW, 70, C_NAV);
  if (iconOk) {
    int x0 = 14, y0 = 43;
    for (int y = 0; y < 40; y++)
      for (int x = 0; x < 40; x++) {
        int bit = y * 40 + x;
        if (navIcon[bit >> 3] & (0x80 >> (bit & 7))) gfx->drawPixel(x0 + x, y0 + y, C_TXT);
      }
  } else {
    drawManeuver(n.code, 34, 63);
  }
  int maxc = (SW - 76) / 6;
  // Dong chu to: khoang cach ("350 m"). Khi chua co khoang cach, app gui ca cau huong dan (vd "Head southeast")
  // => vua co 3 thi giu co 3, khong vua thi co 2, van dai thi chay ngang (truoc day bi cat o 11 ky tu).
  bool mqB = mqActive;
  navMq = false;
  {
    const char *d = n.dist[0] ? n.dist : "--";
    int dl = (int)strlen(d), aw = SW - 76;
    if (dl * 18 <= aw) txt(d, 70, 33, 3, C_TXT, dl);
    else if (dl * 12 <= aw) txt(d, 70, 37, 2, C_TXT, dl);
    else { drawMarquee(18, d, 70, 37, aw, 2, C_TXT, C_NAV, 70); navMq = true; }
  }
  if ((int)strlen(n.text) <= maxc) txt(n.text, 70, 64, 1, C_TXT, maxc);
  else { drawMarquee(16, n.text, 70, 64, SW - 76, 1, C_TXT, C_NAV, 70); navMq = true; }
  if ((int)strlen(n.extra) <= maxc) txt(n.extra, 70, 85, 1, C_DIM, maxc);
  else { drawMarquee(17, n.extra, 70, 85, SW - 76, 1, C_DIM, C_NAV, 70); navMq = true; }
  mqActive = mqB;                                  // chu chay cua bang chi duong theo co navMq rieng
}

const char *modeLabel() {
  if (!mapEnabled) return "NHAC";
  return uiMode == 0 ? "AUTO" : (uiMode == 1 ? "MAP" : "NHAC");
}


// ============================ BANG THONG BAO (keo xuong) ============================
// Icon Bluetooth / vi tri (mat na do trong 4 bit, 22x22) - ve bang mau xanh (ket noi) / do (mat ket noi)
#define ICO_BT_N 22
static const uint8_t ICO_BT[242] = {0x00,0x00,0x00,0x00,0x97,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xAF,0x91,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xAF,0xFD,0x30,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xAF,0xCF,0xF7,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x9F,0x36,0xFF,0xA1,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x9F,0x40,0x3C,0xFD,0x50,0x00,0x00,0x00,0x00,0x00,0x00,0x9F,0x40,0x06,0xFF,0xB0,0x00,0x00,0x00,0x00,0x5A,0x10,0xAF,0x30,0xAF,0xF7,0x00,0x00,0x00,0x00,0x00,0xCF,0xE4,0x9F,0x7C,0xFD,0x40,0x00,0x00,0x00,0x00,0x00,0x08,0xFF,0xEF,0xFF,0xA1,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x4D,0xFF,0xF6,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x1B,0xFF,0xF9,0x10,0x00,0x00,0x00,0x00,0x00,0x00,0x05,0xEF,0xFF,0xFF,0xD3,0x00,0x00,0x00,0x00,0x00,0x00,0x9F,0xF8,0xAF,0x59,0xFF,0x70,0x00,0x00,0x00,0x00,0x00,0x9E,0x40,0x9F,0x30,0x7F,0xFA,0x10,0x00,0x00,0x00,0x00,0x01,0x00,0xAF,0x40,0x06,0xFF,0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x9F,0x30,0x6E,0xFA,0x20,0x00,0x00,0x00,0x00,0x00,0x00,0xAF,0x49,0xFF,0x70,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xAF,0xEF,0xD4,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x9F,0xFA,0x10,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xAF,0x60,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x84,0x00,0x00,0x00,0x00,0x00,0x00};
#define ICO_GPS_N 22
static const uint8_t ICO_GPS[242] = {0x00,0x00,0x00,0x03,0xAE,0xFF,0xEA,0x30,0x00,0x00,0x00,0x00,0x00,0x00,0x9F,0xFF,0xFF,0xFF,0xF9,0x00,0x00,0x00,0x00,0x00,0x0B,0xFF,0xFF,0xFF,0xFF,0xFF,0xB0,0x00,0x00,0x00,0x00,0x9F,0xFF,0xFA,0x66,0xAF,0xFF,0xF8,0x00,0x00,0x00,0x03,0xFF,0xFE,0x30,0x00,0x03,0xEF,0xFF,0x30,0x00,0x00,0x09,0xFF,0xF4,0x00,0x00,0x00,0x4F,0xFF,0x90,0x00,0x00,0x0E,0xFF,0xC0,0x00,0x00,0x00,0x0C,0xFF,0xD0,0x00,0x00,0x0F,0xFF,0x90,0x00,0x00,0x00,0x09,0xFF,0xF0,0x00,0x00,0x0F,0xFF,0x90,0x00,0x00,0x00,0x0A,0xFF,0xF0,0x00,0x00,0x0E,0xFF,0xD0,0x00,0x00,0x00,0x0D,0xFF,0xE0,0x00,0x00,0x0B,0xFF,0xF7,0x00,0x00,0x00,0x7F,0xFF,0xB0,0x00,0x00,0x04,0xFF,0xFF,0x70,0x00,0x07,0xFF,0xFF,0x40,0x00,0x00,0x00,0xBF,0xFF,0xFD,0xAA,0xDF,0xFF,0xFB,0x00,0x00,0x00,0x00,0x2F,0xFF,0xFF,0xFF,0xFF,0xFF,0xF2,0x00,0x00,0x00,0x00,0x07,0xFF,0xFF,0xFF,0xFF,0xFF,0x70,0x00,0x00,0x00,0x00,0x00,0xCF,0xFF,0xFF,0xFF,0xFD,0x00,0x00,0x00,0x00,0x00,0x00,0x3F,0xFF,0xFF,0xFF,0xF3,0x00,0x00,0x00,0x00,0x00,0x00,0x08,0xFF,0xFF,0xFF,0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xDF,0xFF,0xFD,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x4F,0xFF,0xF4,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x09,0xFF,0xA0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x01,0xDD,0x10,0x00,0x00,0x00,0x00};

void drawMask(const uint8_t *m, int n, int x0, int y0, uint16_t col, uint16_t bg) {
  int r1 = (col >> 11) & 31, g1 = (col >> 5) & 63, b1 = col & 31;
  int r0 = (bg >> 11) & 31, g0 = (bg >> 5) & 63, b0 = bg & 31;
  for (int i = 0; i < n * n; i++) {
    int a = (i & 1) ? (m[i >> 1] & 15) : (m[i >> 1] >> 4);
    if (a == 0) continue;
    int r = (r0 * (15 - a) + r1 * a) / 15, g = (g0 * (15 - a) + g1 * a) / 15, b = (b0 * (15 - a) + b1 * a) / 15;
    gfx->drawPixel(x0 + (i % n), y0 + (i / n), (uint16_t)((r << 11) | (g << 5) | b));
  }
}

// Icon chuong (mat na 22x22) - dau tich xanh / dau X do ve them o goc duoi trai
#define ICO_BELL_N 22
static const uint8_t ICO_BELL[242] = {0x00,0x00,0x00,0x00,0xBF,0xFF,0x20,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x06,0xFF,0xDF,0xF0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0F,0xF0,0x0C,0xF1,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0F,0xFF,0xFF,0xF6,0x00,0x00,0x00,0x00,0x00,0x00,0x04,0xFF,0xFF,0xFF,0xFF,0xC0,0x00,0x00,0x00,0x00,0x00,0x4F,0xF7,0x00,0x00,0x3F,0xFD,0x00,0x00,0x00,0x00,0x00,0xFF,0x30,0x00,0x00,0x00,0xEF,0x60,0x00,0x00,0x00,0x08,0xF8,0x00,0x00,0x00,0x00,0x0F,0xF0,0x00,0x00,0x00,0x0F,0xF0,0x00,0x00,0x00,0x00,0x0C,0xF2,0x00,0x00,0x00,0x02,0x30,0x00,0x00,0x00,0x00,0x07,0xF5,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x05,0xF5,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x06,0xF6,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x05,0xF8,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x01,0xFD,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x7F,0xA0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0F,0xF3,0x00,0x00,0x36,0x66,0x66,0x66,0x66,0x66,0x66,0x69,0xFE,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xF8,0x00,0x00,0x47,0x77,0xAF,0xF5,0x58,0xFF,0x77,0x77,0x50,0x00,0x00,0x00,0x00,0x0F,0xFF,0xCF,0xF5,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0x70,0x00,0x00,0x00,0x00};

// Icon pin DOC 24x28: 4 ngan, so ngan + mau theo % (4 xanh, 3 vang, 2 cam, 1 do); dang sac = tia set o giua, vien cung mau
static uint16_t batCol(int n) { return n >= 4 ? 0x7660 : (n == 3 ? 0xD703 : (n == 2 ? 0xFD20 : 0xE986)); }
void drawBattIcon(int x, int y, int pct) {
  bool chg = batCharging && pct >= 0;
  int n = (pct <= 0) ? 0 : (pct + 24) / 25; if (n > 4) n = 4; if (chg && n < 1) n = 1;
  uint16_t oc = chg ? batCol(n) : C_TXT;
  gfx->fillRect(x + 8, y, 8, 3, oc);
  gfx->fillRoundRect(x, y + 2, 24, 26, 4, oc);
  gfx->fillRoundRect(x + 1, y + 3, 22, 24, 3, 0x0000);
  for (int i = 0; i < 4; i++)
    gfx->fillRoundRect(x + 3, y + 4 + (3 - i) * 6, 18, 4, 1, i < n ? batCol(n) : 0x2104);
  if (chg) {
    int cx = x + 12, cy = y + 15;
    gfx->fillTriangle(cx + 3, cy - 10, cx - 5, cy + 1, cx + 0, cy + 1, 0x0000);
    gfx->fillTriangle(cx - 3, cy + 10, cx + 5, cy - 1, cx + 0, cy - 1, 0x0000);
    gfx->fillTriangle(cx + 2, cy - 8, cx - 3, cy + 0, cx + 1, cy + 0, C_TXT);
    gfx->fillTriangle(cx - 2, cy + 8, cx + 3, cy + 0, cx - 1, cy + 0, C_TXT);
    return;
  }
  char s[6];
  if (pct < 0) strcpy(s, "?"); else snprintf(s, sizeof(s), "%d", ((pct + 5) / 10) * 10);
  int tx = x + 12 - (int)strlen(s) * 3, ty = y + 11;
  for (int dx = -1; dx <= 1; dx++) for (int dy = -1; dy <= 1; dy++) if (dx || dy) txt(s, tx + dx, ty + dy, 1, 0x0000, 4);
  txt(s, tx, ty, 1, C_TXT, 4);
}

// Nguon: USB-C khong pin = icon phich cam (net manh kieu Nothing); co pin = icon pin
void drawPowerIcon(int x, int y) {
  if (!batEn) return;
  if (batSrc == 1) {
    gfx->fillRoundRect(x, y + 2, 24, 26, 4, C_BTN);
    nLine(x + 8, y + 5, x + 8, y + 10, C_TXT); nLine(x + 15, y + 5, x + 15, y + 10, C_TXT);
    gfx->drawRoundRect(x + 5, y + 11, 15, 8, 2, C_TXT); gfx->drawRoundRect(x + 6, y + 12, 13, 6, 2, C_TXT);
    nLine(x + 11, y + 19, x + 11, y + 25, C_TXT);
    return;
  }
  if (batValid) drawBattIcon(x, y, batPct);
}

static void notifDelId(uint16_t id) {
  for (int i = 0; i < notifN; i++)
    if (notifs[i].id == id) { for (int j = i; j < notifN - 1; j++) notifs[j] = notifs[j + 1]; notifN--; dirty = true; aodNeedDraw = true; break; }
}

void aodEnter();
void aodExit();
const char *modeLabel();

struct ShG { int x, w, h, tx[8], ty[8], tw, th, hy, ly0, ly1, itemH; } sg;

// Nut o vi tri s (0..3) cua trang hien tai -> so nut that (0..6), -1 = o trong
static int tileAt(int s) {
  int k = 0;
  for (int i = 0; i < 7; i++) {
    bool mainT = (tileMask >> i) & 1;
    if (mainT == (shadePage == 0)) { if (k == s) return i; k++; }
  }
  return -1;
}

// Nhom thong bao: moi app hien 1 tin moi nhat; cham vao nhom (>=2 tin) de xem 3 tin moi nhat
static int vrIdx[NOTIF_MAX], vrKind[NOTIF_MAX], vrCnt[NOTIF_MAX], vrN = 0;     // kind: 0 don, 1 nhom gon (+N), 2 nhom mo (tin dau), 3 tin con
static void shadeBuild() {
  vrN = 0;
  bool seen[NOTIF_MAX];
  for (int i = 0; i < NOTIF_MAX; i++) seen[i] = false;
  for (int i = 0; i < notifN; i++) {
    if (seen[i]) continue;
    uint16_t k = notifs[i].key;
    int cnt = 0;
    for (int j = i; j < notifN; j++) if (notifs[j].key == k) cnt++;
    if (k == 0xFFFF || cnt == 1) { vrIdx[vrN] = i; vrKind[vrN] = 0; vrCnt[vrN] = 1; vrN++; seen[i] = true; continue; }
    if (shadeExpKey != (int)k) { vrIdx[vrN] = i; vrKind[vrN] = 1; vrCnt[vrN] = cnt; vrN++; }
    else {
      int shown = 0;
      for (int j = i; j < notifN && shown < 3; j++) if (notifs[j].key == k) { vrIdx[vrN] = j; vrKind[vrN] = shown ? 3 : 2; vrCnt[vrN] = cnt; vrN++; shown++; }
    }
    for (int j = i; j < notifN; j++) if (notifs[j].key == k) seen[j] = true;
  }
}

static void notifRecount() {
  int c = 0; for (int i = 0; i < notifN; i++) if (notifs[i].fresh) c++;
  if (c != notifUnread) { notifUnread = c; dirty = true; aodNeedDraw = true; }
}
static void shadeDelNotif(int i) {
  if (i < 0 || i >= notifN) return;
  for (int j = i; j < notifN - 1; j++) notifs[j] = notifs[j + 1];
  notifN--;
  notifRecount();
}
// Nguoi dung xoa tren ESP32: bao app (app xoa ca tren dien thoai neu bat tuy chon)
static void userDelNotif(int i) {
  if (i < 0 || i >= notifN) return;
  char b[20]; snprintf(b, sizeof(b), "NDEL:%u", (unsigned)notifs[i].id);
  sendCmd(b);
  shadeDelNotif(i);
}
static void userDelKey(uint16_t k) {
  char b[120] = "NDEL:"; int bl = 5;
  for (int i = notifN - 1; i >= 0; i--) if (notifs[i].key == k) {
    if (bl < 110) bl += snprintf(b + bl, sizeof(b) - bl, "%s%u", bl > 5 ? "," : "", (unsigned)notifs[i].id);
    shadeDelNotif(i);
  }
  if (bl > 5) sendCmd(b);
}

void shadeGeom() {
  sg.itemH = 45;
  if (!land) {                                   // doc: nua tren man hinh, 4 nut / trang
    sg.x = 0; sg.w = SW; sg.h = SH / 2; sg.tw = (sg.w - 30) / 4; sg.th = 40;
    for (int i = 0; i < 4; i++) { sg.tx[i] = sg.x + 6 + i * (sg.tw + 6); sg.ty[i] = 8; }
    sg.hy = 58; sg.ly0 = 78;
  } else {                                       // ngang: cot ben phai (cho ten bai + nut nhac)
    sg.x = 292; sg.w = SW - 292; sg.h = SH; sg.tw = (sg.w - 24) / 4; sg.th = 34;
    for (int i = 0; i < 4; i++) { sg.tx[i] = sg.x + 6 + i * (sg.tw + 4); sg.ty[i] = 8; }
    sg.hy = 54; sg.ly0 = sg.hy + 20;
  }
  sg.ly1 = sg.h - 26;
  shadeBuild();
}

static int shadeVis() { return (sg.ly1 - sg.ly0) / sg.itemH; }

static void shadeClamp() {
  shadeBuild();
  int mx = vrN - shadeVis(); if (mx < 0) mx = 0;
  if (shadeScroll > mx) shadeScroll = mx;
  if (shadeScroll < 0) shadeScroll = 0;
}

static int iconSlotOf(uint16_t key) {
  for (int i = 0; i < NICON_SLOTS; i++) if (iconMeta[i].valid && iconMeta[i].key == key) return i;
  return -1;
}

void drawShade() {
  shadeGeom();
  shadeClamp();
  bool mqBefore = mqActive;
  mqActive = false;
  gfx->fillRect(sg.x, 0, sg.w, sg.h - 12, PBG);
  gfx->fillRoundRect(sg.x, sg.h - 24, sg.w, 24, 12, PBG);
  bool gpsFresh;
  { portENTER_CRITICAL(&mux); gpsFresh = gps.valid && (millis() - gps.lastMs < 8000); portEXIT_CRITICAL(&mux); }
  for (int sl4 = 0; sl4 < 4; sl4++) {
    int i = tileAt(sl4);
    int tx = sg.tx[sl4], ty = sg.ty[sl4];
    if (i < 0) continue;
    gfx->fillRoundRect(tx, ty, sg.tw, sg.th, 8, C_BTN);
    int cx = tx + sg.tw / 2, cy = ty + sg.th / 2;
    if (i == 0) drawMask(ICO_BT, 22, cx - 11, cy - 11, bleConnected ? C_OK : C_BAD, C_BTN);
    else if (i == 1) drawMask(ICO_GPS, 22, cx - 11, cy - 11, (mapEnabled && gpsFresh) ? C_OK : C_BAD, C_BTN);
    else if (i == 2) { if (aodActive) nIcon(aodMode ? NI_IMAGE : NI_CLOCK, cx, cy, C_TXT, 9); else txtCenter(T(modeLabel()), cx, cy - 4, 1, C_TXT); }
    else if (i == 3) nIcon(NI_ROTATE, cx, cy, C_TXT, 9);
    else if (i == 4) nIcon(NI_RESET, cx, cy, C_TXT, 9);
    else if (i == 5) nIcon(aodActive ? NI_EXIT : NI_AOD, cx, cy, aodActive ? C_ACC : C_TXT, 9);
    else if (i == 6) {                                  // bat/tat popup thong bao: chuong + dau tich xanh / X do
      int bx = cx - 11, by = cy - 11;
      drawMask(ICO_BELL, 22, bx, by, C_TXT, C_BTN);
      uint16_t mc = popOn ? C_OK : C_BAD;
      if (popOn) { for (int k = 0; k < 2; k++) { gfx->drawLine(bx + 2, by + 13 + k, bx + 5, by + 16 + k, mc); gfx->drawLine(bx + 5, by + 16 + k, bx + 11, by + 8 + k, mc); } }
      else { for (int k = 0; k < 2; k++) { gfx->drawLine(bx + 2 + k, by + 9, bx + 9 + k, by + 16, mc); gfx->drawLine(bx + 9 + k, by + 9, bx + 2 + k, by + 16, mc); } }
    }
  }
  { int dy = sg.ty[0] + sg.th + 5, dcx = sg.x + sg.w / 2;                 // cham chi trang (vuot trai/phai de doi)
    gfx->fillCircle(dcx - 6, dy, 2, shadePage == 0 ? C_TXT : 0x4208);
    gfx->fillCircle(dcx + 6, dy, 2, shadePage == 1 ? C_TXT : 0x4208); }
  // tieu de + nut XOA
  char hd[28]; snprintf(hd, sizeof(hd), langEn ? "NOTIFICATIONS (%d)" : "THONG BAO (%d)", notifN);
  txt(hd, sg.x + 8, sg.hy + 4, 1, C_DIM, 20);
  gfx->fillRoundRect(sg.x + sg.w - 50, sg.hy, 44, 16, 6, C_BTN);
  nIcon(NI_CLEAR, sg.x + sg.w - 28, sg.hy + 8, C_TXT, 7);
  // danh sach (chi ve cac muc nam TRON trong khung => khong tran khi xoay ngang)
  int vis = shadeVis();
  if (notifN == 0) {
    txtCenter(T("Khong co thong bao"), sg.x + sg.w / 2, (sg.ly0 + sg.ly1) / 2 - 8, 1, C_DIM);
  }
  for (int vi = 0; vi < vis; vi++) {
    int r = shadeScroll + vi;
    if (r >= vrN) break;
    const Notif &nt = notifs[vrIdx[r]];
    int kd = vrKind[r];
    int ind = (kd == 3) ? 12 : 0;
    int y = sg.ly0 + vi * sg.itemH;
    int ix = sg.x + 46 + ind, iw = sg.w - 54 - ind;
    int ox = (r == shDragRow) ? shDragX : 0;
    if (ox) {                                          // dang keo / truot ra: nen do + thung rac, the di theo ngon tay
      int L = sg.x + 4 + ind, W = sg.w - 8 - ind;
      gfx->fillRoundRect(L, y, W, 42, 8, 0x4000);
      nIcon(NI_CLEAR, ox > 0 ? L + 22 : L + W - 22, y + 21, C_TXT, 8);
      int cl = L + ox, cr = L + W + ox;
      if (cl < L) cl = L;
      if (cr > L + W) cr = L + W;
      if (cr - cl > 20) {
        gfx->fillRoundRect(cl, y, cr - cl, 42, 8, NBG);
        int tx0 = ix + ox, start = tx0, skip = 0;
        if (start < cl + 6) { skip = (cl + 6 - start + 11) / 12; start = tx0 + skip * 12; }
        int maxc = (cr - 6 - start) / 12;
        if (maxc > 0 && skip < (int)strlen(nt.title)) txt(nt.title + skip, start, y + 13, 2, C_TXT, maxc);
      }
      continue;
    }
    gfx->fillRoundRect(sg.x + 4 + ind, y, sg.w - 8 - ind, 42, 8, NBG);
    int sl = iconSlotOf(nt.key);
    if (sl >= 0) { iconMeta[sl].use = millis(); gfx->draw16bitRGBBitmap(sg.x + 8 + ind, y + 5, iconPx + sl * 1024, 32, 32); }
    else {
      gfx->fillCircle(sg.x + 24 + ind, y + 21, 16, nt.key == 0xFFFF ? C_BAD : C_ACC);
      char l[2] = {nt.key == 0xFFFF ? '!' : (nt.app[0] ? nt.app[0] : '?'), 0};
      txtCenter(l, sg.x + 24 + ind, y + 14, 2, C_TXT);
    }
    char tm[8] = "";
    if (nt.t) { int sod = (int)(nt.t % 86400UL); snprintf(tm, sizeof(tm), "%02d:%02d", sod / 3600, (sod % 3600) / 60); }
    int tmw = (int)strlen(tm) * 6;
    int an = (iw - tmw - 6) / 6; if (an < 0) an = 0; if (an > 13) an = 13;
    txt(nt.app, ix, y + 3, 1, C_ACC, an);
    if (tmw) txt(tm, ix + iw - tmw, y + 3, 1, C_DIM, 5);
    int tw2 = iw;
    if (kd == 1 || kd == 2) {                                           // huy hieu nhom: +N (gon) / ^ (dang mo)
      char bg[8]; if (kd == 1) snprintf(bg, sizeof(bg), "+%d", vrCnt[r] - 1); else strcpy(bg, "^");
      int bw = (int)strlen(bg) * 6 + 8;
      gfx->fillRoundRect(ix + iw - bw, y + 27, bw, 13, 6, C_ACC);
      txtCenter(bg, ix + iw - bw / 2, y + 30, 1, C_TXT);
      tw2 = iw - bw - 4;
    }
    drawMarquee(4 + vi * 2, nt.title, ix, y + 13, iw, 2, C_TXT, NBG, ix);
    drawMarquee(5 + vi * 2, nt.text, ix, y + 31, tw2, 1, C_DIM, NBG, ix);
  }
  gfx->fillRoundRect(sg.x + sg.w / 2 - 20, sg.h - 14, 40, 4, 2, C_DIM);     // thanh keo len de dong
  shadeMq = mqActive;
  mqActive = mqBefore || mqActive;
}

// ============================ POPUP THONG BAO (vien thuoc o giua phia tren) ============================
void openShade();
struct PopG { int x, y, w, h; } pg;
static void popGeom() { pg.h = 46; pg.y = 6; pg.w = land ? 360 : SW - 20; pg.x = (SW - pg.w) / 2; }   // ngang: vien thuoc o GIUA man hinh

void popHide() { popDragX = 0; popAnimDir = 0; if (pop.on) { pop.on = false; dirty = true; aodNeedDraw = true; } }

void popShow(uint8_t kind, uint16_t key, const char *title, const char *text) {
  if (shadeOpen) return;
  memset(&pop, 0, sizeof(pop));
  pop.on = true; pop.kind = kind; pop.key = key;
  strncpy(pop.title, title, sizeof(pop.title) - 1);
  strncpy(pop.text, text, sizeof(pop.text) - 1);
  pop.until = millis() + (uint32_t)popSec * 1000UL;
  popDragX = 0; popAnimDir = 0;
  mqs[14].h = 0; mqs[15].h = 0;
  dirty = true; aodNeedDraw = true;
}

void drawPopup() {
  popGeom();
  pg.x += popDragX;                                // keo ngang: popup di theo ngon tay
  bool mqBefore = mqActive;
  mqActive = false;
  gfx->fillRoundRect(pg.x, pg.y, pg.w, pg.h, 23, NBG);
  gfx->drawRoundRect(pg.x, pg.y, pg.w, pg.h, 23, 0x6B4D);
  int ix = pg.x + 10, iy = pg.y + 7;
  int sl = (pop.kind == 0) ? iconSlotOf(pop.key) : -1;
  if (sl >= 0) { iconMeta[sl].use = millis(); gfx->draw16bitRGBBitmap(ix, iy, iconPx + sl * 1024, 32, 32); }
  else {
    gfx->fillCircle(ix + 16, iy + 16, 16, pop.kind ? C_BAD : C_ACC);
    char l[2] = { pop.kind ? '!' : (pop.title[0] ? pop.title[0] : '?'), 0 };
    txtCenter(l, ix + 16, iy + 9, 2, C_TXT);
  }
  int tx = ix + 40, tw = pg.x + pg.w - 16 - tx;
  drawMarquee(14, pop.title, tx, pg.y + 6, tw, 2, C_TXT, NBG, tx);
  drawMarquee(15, pop.text, tx, pg.y + 29, tw, 1, C_DIM, NBG, tx);
  popMq = mqActive;
  mqActive = mqBefore || mqActive;
}

// Cham vao popup: cham = dong ; vuot len = dong ; keo xuong = mo bang thong bao. Tra ve true neu da "nuot" cu chi.
bool popTouch(bool t, int x, int y) {
  static bool down = false;
  static int x0 = 0, y0 = 0, lx = 0, ly = 0;
  if (!pop.on) { down = false; return false; }
  popGeom();
  if (t) {
    if (!down) {
      if (!(x >= pg.x && x < pg.x + pg.w && y >= pg.y && y < pg.y + pg.h)) return false;
      down = true; x0 = x; y0 = y;
    }
    lx = x; ly = y;
    int ddx = x - x0, ddy = y - y0;
    if (popAnimDir == 0 && (popDragX != 0 || (abs(ddx) > 10 && abs(ddx) > abs(ddy)))) {   // keo ngang: di theo ngon tay
      popDragX = ddx; fastUntil = millis() + 300; dirty = true; aodNeedDraw = true;
    }
    return true;
  }
  if (!down) return false;
  down = false;
  int dy = ly - y0, dx = lx - x0;
  if (abs(dx) > 40 && abs(dx) > abs(dy)) {                          // vuot trai/phai = truot ra roi xoa popup VA thong bao do
    popAnimDir = dx > 0 ? 1 : -1; popAnimFrom = dx; popAnimAt = millis();
  }
  else if (popDragX != 0) { popDragX = 0; dirty = true; aodNeedDraw = true; }   // keo chua du xa: tro ve cho cu
  else if (dy < -12) popHide();
  else if (dy > 18 && dy > 2 * abs(dx)) { popHide(); openShade(); }
  else {
    popHide();
  }
  return true;
}

void callGeom(int &x, int &y, int &w, int &h) { w = land ? 360 : SW - 16; x = (SW - w) / 2; y = 34; h = 112; }
void drawCall() {
  int x, y, w, h; callGeom(x, y, w, h);
  gfx->fillRoundRect(x, y, w, h, 18, NBG);
  gfx->drawRoundRect(x, y, w, h, 18, C_OK);
  char hd[48]; snprintf(hd, sizeof(hd), "%s - %s", T("Cuoc goi den"), callApp);
  txt(hd, x + 14, y + 10, 1, C_DIM, (w - 28) / 6);
  txt(callName[0] ? callName : "?", x + 14, y + 26, 2, C_TXT, (w - 28) / 12);
  int bw = (w - 28 - 12) / 2, by = y + h - 52;
  gfx->fillRoundRect(x + 14, by, bw, 42, 21, C_BAD);
  txtCenter(T("Tu choi"), x + 14 + bw / 2, by + 13, 2, C_TXT);
  gfx->fillRoundRect(x + 14 + bw + 12, by, bw, 42, 21, C_OK);
  txtCenter(T("Nghe"), x + 14 + bw + 12 + bw / 2, by + 13, 2, C_TXT);
}
// Cham the cuoc goi: nha tay trong nut = Nghe / Tu choi (an the ngay; app bao KX khi cuoc goi het do)
void callTouch(bool t, int x, int y) {
  static bool down = false; static int x0 = 0, y0 = 0;
  if (t) { if (!down) { down = true; x0 = x; y0 = y; } return; }
  if (!down) return;
  down = false;
  int cx, cy, w, h; callGeom(cx, cy, w, h);
  int bw = (w - 28 - 12) / 2, by = cy + h - 52;
  if (y0 < by - 6 || y0 > by + 48) return;
  if (x0 >= cx + 8 && x0 < cx + 14 + bw + 6) { sendCmd("CALLD"); callOn = false; dirty = true; }
  else if (x0 >= cx + 14 + bw + 6 && x0 < cx + w - 8) { sendCmd("CALLA"); callOn = false; dirty = true; }
}

void finishFrame() {
  if (spdOver && !aodActive && ((millis() / 500) & 1) == 0)          // qua toc do: vien do nhap nhay
    for (int k = 0; k < 6; k++) gfx->drawRect(k, k, SW - 2 * k, SH - 2 * k, C_BAD);
  if (shadeOpen) drawShade();
  else if (pop.on) drawPopup();
  if (callOn) drawCall();
  gfx->flush();
}

void openShade() {
  shadeOpen = true; shadeArm = false; shadeScroll = 0; pop.on = false;
  for (int i = 0; i < notifN; i++) notifs[i].fresh = false;
  notifRecount();
  dirty = true; aodNeedDraw = true;
}

void closeShade() {
  shadeOpen = false; aodTouchLock = millis() + 300; shDragRow = -1; shDragX = 0; shAnimDir = 0;
  dirty = true; aodNeedDraw = true;
}

// Vuot xuong tu mep tren: doc = tu bat ky dau; ngang = chi o cot ben phai (cho nhac). Phai keo >= 1/5 chieu cao man hinh.
bool swipeDownCheck(bool t, int x, int y) {
  static bool wasDown = false, trk = false;
  static int sx = 0, sy = 0;
  bool began = t && !wasDown;
  wasDown = t;
  if (!t) { trk = false; return false; }
  if (began) { trk = (y < 36 && (!land || x >= 288)); sx = x; sy = y; }
  if (trk && y - sy >= SH / 5 && (y - sy) > 2 * abs(x - sx)) { trk = false; openShade(); return true; }
  return false;
}

// Xu ly cham khi bang dang mo: nut nhanh, XOA, cuon danh sach, cham muc = bo thong bao, vuot len / cham ngoai = dong
void shadeTouch(bool t, int x, int y) {
  static bool down = false, moved = false, rstFired = false;
  static int x0 = 0, y0 = 0, lx = 0, ly = 0, anchorY = 0, region = 0, hit = -1;
  static uint32_t t0 = 0;
  shadeGeom();
  if (t) lastTouchMs = millis();
  if (!t) {
    if (down) {
      down = false;
      int dy = ly - y0, dx = lx - x0;
      bool still = !moved && abs(dx) < 14 && abs(dy) < 14;
      if ((region == 1 || region == 4) && y0 < sg.hy && abs(dx) > 40 && abs(dx) > 2 * abs(dy)) {   // vuot trai/phai o hang nut = doi trang nut
        shadePage = (dx < 0) ? 1 : 0;
      } else if (region == 3 && shDragRow >= 0) {               // tha tay sau khi keo ngang: du xa = truot ra roi xoa, chua du = tro ve
        if (abs(dx) > 60 && shDragRow < vrN) {
          int ni = vrIdx[shDragRow];
          shAnimDir = dx > 0 ? 1 : -1; shAnimFrom = dx; shAnimAt = millis();
          shAnimId = notifs[ni].id; shAnimKey = notifs[ni].key; shAnimGroup = (vrKind[shDragRow] == 1);
        } else { shDragRow = -1; shDragX = 0; }
        shFrame = true;
      } else if (region == 5) {                                  // keo len tu thanh duoi / nen bang
        if (dy < -30 || still) closeShade();
      } else if (still) {
        if (region == 1) {                                // nut nhanh
          switch (hit) {
            case 2: if (aodActive) { aodMode = aodMode ? 0 : 1; aodSaveDirty = true; aodNeedDraw = true; aodStateDirty = true; } else onButton(B_MODE); break;
            case 3: pendingRot = (rot + 1) & 3; break;
            case 4: if (!rstFired) pendingReset = 1; break;
            case 5: if (aodActive) { closeShade(); aodExit(); } else { closeShade(); aodEnter(); } break;
            case 6: popOn = !popOn; if (!popOn) pop.on = false; cfgSaveDirty = true; popDirty = true; break;
          }
        } else if (region == 2) { if (notifN) sendCmd("NCLR"); notifN = 0; shadeScroll = 0; shadeExpKey = -1; notifRecount(); }
        else if (region == 3 && hit >= 0 && hit < vrN) {
          int ni = vrIdx[hit], kd = vrKind[hit];
          if (kd == 1) shadeExpKey = notifs[ni].key;                      // cham nhom gon: mo ra 3 tin moi nhat
          else if (kd == 2) shadeExpKey = -1;                              // cham tin dau cua nhom dang mo: thu gon
          else {
            userDelNotif(ni);
          }
          shadeClamp();
        }
      } else if (region == 1 || region == 2 || region == 4) {
        if (dy < -40) closeShade();                       // vuot len tu hang nut / tieu de
      }
      dirty = true; aodNeedDraw = true;
    }
    shadeArm = true; rstFired = false;
    return;
  }
  if (!shadeArm) return;                                  // cho tha tay sau khi vuot mo
  if (!down) {
    down = true; moved = false; rstFired = false;
    x0 = lx = x; y0 = ly = y; anchorY = y; t0 = millis(); hit = -1;
    bool inside = x >= sg.x && x < sg.x + sg.w && y < sg.h;
    region = 5; hit = -1;
    if (inside) {
      region = 4;
      if (y >= sg.h - 26) region = 5;
      else {
        for (int s4 = 0; s4 < 4; s4++) if (x >= sg.tx[s4] && x < sg.tx[s4] + sg.tw && y >= sg.ty[s4] && y < sg.ty[s4] + sg.th) { region = 1; hit = tileAt(s4); break; }
        if (region == 4 && x >= sg.x + sg.w - 52 && y >= sg.hy - 2 && y < sg.hy + 18) region = 2;
        else if (region == 4 && y >= sg.ly0 && y < sg.ly1) {
          int vi = (y - sg.ly0) / sg.itemH;
          if (vi < shadeVis() && shadeScroll + vi < vrN) { region = 3; hit = shadeScroll + vi; } else region = 6;   // vung trong cua danh sach
        }
      }
    }
    return;
  }
  lx = x; ly = y;
  if (region == 3 && !moved && shDragRow < 0 && shAnimDir == 0 && abs(x - x0) > 12 && abs(x - x0) > 2 * abs(y - y0)) shDragRow = hit;
  if (region == 3 && shDragRow >= 0) { shDragX = x - x0; shFrame = true; return; }   // muc di theo ngon tay
  if (region == 1 && hit == 4 && !rstFired && millis() - t0 > 1500) { rstFired = true; pendingReset = 2; }   // giu RST 1,5 s = khoi dong lai
  if (region == 3 || region == 6) {                       // keo doc trong danh sach = cuon tung muc
    while (y - anchorY >= 28) { shadeScroll--; anchorY += 28; moved = true; shadeClamp(); dirty = true; aodNeedDraw = true; }
    while (anchorY - y >= 28) { shadeScroll++; anchorY -= 28; moved = true; shadeClamp(); dirty = true; aodNeedDraw = true; }
    if (moved) region = 6;
  }
}

// Gio hien tai (theo dong ho app dong bo); false = chua dong bo
static bool deskNowHM(int &hh, int &mm) {
  if (!aodTimeOk) return false;
  int64_t ls = aodBase + (int64_t)((uint32_t)(millis() - aodBaseMs) / 1000);
  int64_t sod = ls % 86400; if (sod < 0) sod += 86400;
  hh = (int)(sod / 3600); mm = (int)((sod % 3600) / 60);
  return true;
}

void drawTopBar(const Gps &g, const char *z) {
  bool gpsFresh = g.valid && (millis() - g.lastMs < 8000);
  gfx->fillRect(0, 0, SW, 28, C_PANEL);
  drawMask(ICO_BT, 22, 4, 3, bleConnected ? C_OK : C_BAD, C_PANEL);                          // icon Bluetooth: xanh = da ket noi, do = chua
  if (mapEnabled) drawMask(ICO_GPS, 22, 30, 3, gpsFresh ? C_OK : C_BAD, C_PANEL);            // icon vi tri: xanh = co GPS
  drawPowerIcon(96, 0);                                       // icon pin 4 mau + % (moi 10%) / tia set khi sac
  if (notifUnread > 0) {                                                                    // so thong bao chua doc (vuot xuong de xem)
    char nb[8]; snprintf(nb, sizeof(nb), "%d", notifUnread > 99 ? 99 : notifUnread);
    gfx->fillRoundRect(60, 5, 30, 18, 8, C_ACC);
    txtCenter(nb, 75, 10, 1, C_TXT);
  }
  (void)z;                                           // bo nhan zoom (Z14) o thanh tren: de cho bien toc do
  if (deskOn && !viewMap) {                          // desktop mode: gio + CPU / RAM / pin laptop thay cho toc do
    int xr = SW - 6, hh, mm;
    if (deskNowHM(hh, mm)) { char tb[8]; snprintf(tb, sizeof(tb), "%02d:%02d", hh, mm); xr -= 60; txt(tb, xr, 6, 2, C_TXT, 5); xr -= 10; }
    char sb[40]; int n = 0; sb[0] = 0;
    if (pcCpu >= 0) n += snprintf(sb + n, sizeof(sb) - n, "CPU %d%%  ", (int)pcCpu);
    if (pcRam >= 0) n += snprintf(sb + n, sizeof(sb) - n, "RAM %d%%  ", (int)pcRam);
    if (pcBat >= 0) n += snprintf(sb + n, sizeof(sb) - n, "%s%d%%", pcChg ? "+" : "", (int)pcBat);
    while (n > 0 && sb[n - 1] == ' ') sb[--n] = 0;
    int w = n * 6;
    if (n > 0 && xr - w > 126) txt(sb, xr - w, 10, 1, C_DIM, n);
  } else if (mapEnabled) {
    char sp[16]; snprintf(sp, sizeof(sp), "%d km/h", (int)(g.speed + 0.5f));
    int sx = SW - 6 - (int)strlen(sp) * 12;
    txt(sp, sx, 6, 2, spdOver ? C_BAD : C_TXT, 12);
    (void)sx;                                                // bien toc do da chuyen xuong cot HUD ben phai ban do
  }
}

void drawMusicButtons(const Media &m) {
  for (int i = 0; i < 5; i++) {
    if (btns[i].id == B_PLAY) drawBtn(btns[i], m.playing ? "II" : ">");
    else drawBtn(btns[i], btns[i].label);
  }
}

void drawNoteIcon(int x, int y, int w, int h) {
  gfx->fillRect(x, y, w, h, 0x10A2);
  int cx = x + w / 2, cy = y + h / 2;
  gfx->fillCircle(cx - 18, cy + 30, 22, C_DIM);
  gfx->fillRect(cx + 2, cy - 60, 9, 90, C_DIM);
  gfx->fillTriangle(cx + 11, cy - 60, cx + 55, cy - 25, cx + 11, cy - 12, C_DIM);
}

// ---------------- LYRICS: ve loi (DejaVu 17px, dong dang hat in dam, co dau tieng Viet) ----------------
#define LYG(b, i) ((b) ? LYB_G[i] : LYF_G[i])
static int lyFind(bool b, uint32_t cp) {   // tra ve chi so glyph (khong tra con tro kieu rieng: tranh loi tu sinh prototype cua Arduino IDE)
  int lo = 0, hi = (b ? LYB_N : LYF_N) - 1;
  while (lo <= hi) {
    int mid = (lo + hi) >> 1;
    uint16_t c = LYG(b, mid).cp;
    if (c == cp) return mid;
    if (c < cp) lo = mid + 1; else hi = mid - 1;
  }
  return -1;
}

// Giai ma 1 ky tu UTF-8, tang i
static uint32_t lyDec(const char *s, int len, int &i) {
  uint8_t c = (uint8_t)s[i++];
  if (c < 0x80) return c;
  int extra = (c >= 0xF0) ? 3 : (c >= 0xE0) ? 2 : (c >= 0xC0) ? 1 : 0;
  uint32_t cp = (extra == 3) ? (c & 7) : (extra == 2) ? (c & 15) : (extra == 1) ? (c & 31) : 0xFFFD;
  while (extra-- > 0 && i < len && (((uint8_t)s[i]) & 0xC0) == 0x80) cp = (cp << 6) | ((uint8_t)s[i++] & 0x3F);
  return cp;
}

static int lyAdv(bool b, uint32_t cp) {
  if (cp == 0x2009 || cp == 0x200A) cp = ' ';
  int gi = lyFind(b, cp);
  return gi >= 0 ? LYG(b, gi).adv : 0;                     // ky tu khong co trong font (CJK...) bi bo qua
}

static int lyMeasure(bool b, const char *s, int from, int to) {
  int w = 0, i = from;
  while (i < to) w += lyAdv(b, lyDec(s, to, i));
  return w;
}

// Ngat dong theo tu: tra ve so hang (<= maxR), moi hang la doan byte [rs, re)
static int lyWrap(bool b, const char *s, int maxW, int *rs, int *re, int maxR) {
  int len = (int)strlen(s), n = 0, i = 0, rowS = 0, w = 0, lastSp = -1;
  while (i < len) {
    int st = i;
    uint32_t cp = lyDec(s, len, i);
    int a = lyAdv(b, cp);
    if (cp == ' ') lastSp = st;
    if (w + a > maxW && w > 0 && cp != ' ') {
      int endp, next;
      if (lastSp > rowS) { endp = lastSp; next = lastSp + 1; } else { endp = st; next = st; }
      rs[n] = rowS; re[n] = endp; n++;
      if (n >= maxR) return n;
      rowS = next; lastSp = -1;
      w = lyMeasure(b, s, rowS, i);
      continue;
    }
    w += a;
  }
  if (n < maxR) { rs[n] = rowS; re[n] = len; n++; }
  return n;
}

static inline uint16_t lyMix(uint16_t fg, uint16_t bg, int a) {   // a = 0..3
  if (a <= 0) return bg;
  if (a >= 3) return fg;
  int r1 = fg >> 11, g1 = (fg >> 5) & 63, b1 = fg & 31, r2 = bg >> 11, g2 = (bg >> 5) & 63, b2 = bg & 31;
  int r = (r2 * (3 - a) + r1 * a) / 3, g = (g2 * (3 - a) + g1 * a) / 3, b = (b2 * (3 - a) + b1 * a) / 3;
  return (uint16_t)((r << 11) | (g << 5) | b);
}

#define LY_LH 22                                           // khoang cach hang (chu cao ~21 px)
#define LY_ROWS 5                                          // khung CO DINH 5 hang: khong nhay kich thuoc khi doi dong
#define LY_GAP 6                                           // khoang cach giua 2 dong loi
#define LY_NRMAX 4                                         // 1 dong loi toi da 4 hang
#define LY_SPRING_W 12.0f                                  // lo xo cuon tat dan (rad/s): ~0.55 s on dinh, khong bam/giam dot ngot
static int lyPH = LY_ROWS * LY_LH + 14;                     // chieu cao khung
uint16_t *lyrImg = nullptr;                                 // anh nen (bia toi di) + chu, toi da 320x320
static int lyAW = 320, lyAH = 320;

static inline uint16_t lyBlend(uint16_t a, uint16_t b, int t) {   // t = 0..255: a -> b
  if (t <= 0) return a;
  if (t >= 255) return b;
  int r = ((a >> 11) * (255 - t) + (b >> 11) * t) / 255;
  int g = (((a >> 5) & 63) * (255 - t) + ((b >> 5) & 63) * t) / 255;
  int bl = ((a & 31) * (255 - t) + (b & 31) * t) / 255;
  return (uint16_t)((r << 11) | (g << 5) | bl);
}

// Ve 1 hang chu [from,to) vao lyrImg, goc trai tren (x, y). lit != null: mau tung ky tu = col -> colLit theo lit[gi] (0..255);
// gi dem moi ky tu cua ca dong (tang dan qua cac hang)
static void lyDrawRow(bool bold, const char *s, int from, int to, int x, int y, uint16_t col, uint16_t colLit, const uint8_t *lit, int &gi) {
  int i = from, pen = x;
  while (i < to) {
    uint32_t cp = lyDec(s, to, i);
    uint16_t c = lit ? lyBlend(col, colLit, gi < 200 ? lit[gi] : 0) : col;
    gi++;
    int gIx = lyFind(bold, cp);
    if (gIx < 0) continue;
    LyGlyph g = LYG(bold, gIx);
    if (g.w && g.h) {
      int gx = pen + g.bx, gy = y + LYF_ASC - g.by;
      const uint8_t *dp = (bold ? LYB_D : LYF_D) + g.off;
      for (int r = 0; r < g.h; r++) {
        int py = gy + r;
        if (py < 1 || py >= lyPH) continue;
        for (int cc = 0; cc < g.w; cc++) {
          int px = gx + cc;
          if (px < 0 || px >= lyAW) continue;
          int k = r * g.w + cc;
          int a = (dp[k >> 2] >> ((k & 3) * 2)) & 3;
          if (a) { uint16_t &dst = lyrImg[py * lyAW + px]; dst = lyMix(c, dst, a); }
        }
      }
    }
    pen += g.adv;
  }
}

// Dong ho bai hat: noi suy tu vi tri dong bo + lam tron sai so nho (khong nhay lui khi BLE tre)
static double   lyClkPos = 0.0;
static uint32_t lyClkAt = 0;
static float    lyClkErr = 0.0f;
static bool     lyClkInit = false, lyClkRun = false;

static uint32_t lyNow() {
  uint32_t now = millis();
  bool reset = false, got = false;
  uint32_t p = 0, at = 0; bool play = false;
  portENTER_CRITICAL(&mux);
  if (lyrClockReset) { lyrClockReset = false; reset = true; }
  if (lyrSyncNew) { lyrSyncNew = false; got = true; p = lyrSyncPos; at = lyrSyncMs; play = lyrSyncPlay; }
  portEXIT_CRITICAL(&mux);
  if (reset) { lyClkInit = false; lyClkRun = false; lyClkPos = 0; lyClkErr = 0; lyClkAt = now; }
  if (lyClkInit) {
    uint32_t dt = now - lyClkAt;
    if (dt) {
      double adv = lyClkRun ? (double)dt : 0.0;
      if (lyClkRun && lyClkErr != 0.0f) {               // bu sai so toi da 30% toc do => khong bao gio giat lui / nhay
        double lim = (double)dt * 0.30, adj = lyClkErr;
        if (adj > lim) adj = lim; else if (adj < -lim) adj = -lim;
        adv += adj; lyClkErr -= (float)adj;
        if (fabsf(lyClkErr) < 0.5f) lyClkErr = 0;
      }
      if (adv < 0) adv = 0;
      lyClkPos += adv;
      lyClkAt = now;
    }
  } else lyClkAt = now;
  if (got) {
    double target = (double)p + (play ? (double)(uint32_t)(now - at) : 0.0);
    if (!lyClkInit) { lyClkPos = target; lyClkErr = 0; lyClkRun = play; lyClkInit = true; lyClkAt = now; }
    else {
      double diff = target - lyClkPos;
      if (!play) {                                      // tam dung: giu vi tri, khong lui nho
        if (diff > 1500.0 || diff < -1500.0) lyClkPos = target;
        else if (diff > 0) lyClkPos += diff;
        lyClkErr = 0; lyClkRun = false;
      } else if (diff > 1500.0 || diff < -800.0) {      // seek / doi bai: nhay
        lyClkPos = target; lyClkErr = 0; lyClkRun = true;
      } else {                                          // lech nho (tre BLE, troi dong ho): bu dan
        lyClkRun = true;
        lyClkErr += (float)diff;
        if (lyClkErr > 800) lyClkErr = 800; else if (lyClkErr < -400) lyClkErr = -400;
      }
      lyClkAt = now;
    }
  }
  if (!lyClkInit || lyClkPos <= 0) return 0;
  return (uint32_t)lyClkPos;
}

static int lyCurIdx() {
  if (lyrN <= 0 || !lyrAvail) return -1;
  uint32_t pos = lyNow();
  int ci = -1;
  for (int i = 0; i < lyrN; i++) { if (lyrOff[i] == LYR_NONE) continue; if (lyrT[i] <= pos) ci = i; else break; }
  return ci;
}

static void lyLineRows(bool bold, int i, int maxW, int *rs, int *re, int maxR, char *buf, int &n) {
  buf[0] = 0; n = 0;
  if (i < 0 || i >= lyrN || lyrOff[i] == LYR_NONE) return;
  strncpy(buf, (const char *)lyrPool + lyrOff[i], 199); buf[199] = 0;
  n = lyWrap(bold, buf, maxW, rs, re, maxR);
}

// Bo cuc: moi dong loi (chu dam, cung 1 font => khong nhay chu khi doi dong) co so hang lyNR va vi tri lyTop (px, tu dau bai)
static uint8_t lyNR[LYR_MAXL];
static int32_t lyTop[LYR_MAXL + 1];
static uint16_t lyRS[LYR_MAXL][LY_NRMAX], lyRE[LYR_MAXL][LY_NRMAX];   // ngat dong tinh 1 lan (khong wrap lai moi khung)
static uint32_t lyLayKey = 0xFFFFFFFFu;
static int lyMaxW = 292;
static void lyLayout(uint32_t key) {
  if (key == lyLayKey) return;
  lyLayKey = key;
  lyAW = land ? 288 : SW; lyAH = land ? 288 : 320;
  if (lyAW > 320) lyAW = 320;
  lyMaxW = lyAW - 28;
  lyPH = LY_ROWS * LY_LH + 14;
  if (lyPH > lyAH) lyPH = lyAH;
  char buf[200]; int rs[LY_NRMAX], re[LY_NRMAX], n;
  int32_t y = 0;
  for (int i = 0; i < lyrN; i++) {
    lyTop[i] = y;
    lyLineRows(true, i, lyMaxW, rs, re, LY_NRMAX, buf, n);
    lyNR[i] = (uint8_t)n;
    for (int r = 0; r < n; r++) { lyRS[i][r] = (uint16_t)rs[r]; lyRE[i][r] = (uint16_t)re[r]; }
    if (n > 0) y += n * LY_LH + LY_GAP;
  }
  lyTop[lyrN] = y;
}

// Do sang tung ky tu (0..255) cua dong dang hat: theo thoi gian tung chu neu co, khong thi chay deu tu dau dong toi dong sau
static int lyLit(int ci, const char *buf, uint8_t *lit) {
  int len = (int)strlen(buf), G = 0;
  { int i = 0; while (i < len) { lyDec(buf, len, i); G++; } }
  if (G > 200) G = 200;
  int32_t t = (int32_t)(lyNow() - lyrT[ci]);
  int wn = lyrW ? lyrWN[ci] : 0;
  if (wn > 0) {
    int i = 0, g = 0;
    int32_t lastEnd = 0;
    for (int k = 0; k < wn && g < G; k++) {
      const LyW &w = lyrW[ci * LYW_MAX + k];
      int end = w.end > len ? len : w.end;
      int m = 0; { int j = i; while (j < end) { lyDec(buf, end, j); m++; } }
      int32_t dur = w.dur ? w.dur : 1;
      for (int j = 0; j < m && g < G; j++) {
        int v;
        if (t <= (int32_t)w.st) v = 0;
        else if (t >= (int32_t)w.st + dur) v = 255;
        else { int32_t f = (t - (int32_t)w.st) * 255 * m / dur - j * 255; v = f < 0 ? 0 : f > 255 ? 255 : (int)f; }
        lit[g++] = (uint8_t)v;
      }
      while (i < end) lyDec(buf, end, i);
      lastEnd = (int32_t)w.st + dur;
    }
    while (g < G) lit[g++] = t >= lastEnd ? 255 : 0;
    return G;
  }
  // chi co thoi gian dong: chay deu, xong truoc dong sau mot chut
  int32_t span = 4000;
  for (int j = ci + 1; j < lyrN; j++) if (lyrOff[j] != LYR_NONE) { span = (int32_t)(lyrT[j] - lyrT[ci]); break; }
  int32_t cap = G * 280 + 900;
  if (span > cap) span = cap;
  span = span * 9 / 10;
  if (span < 300) span = 300;
  for (int g = 0; g < G; g++) {
    int64_t f = (int64_t)t * 255 * G / span - g * 255;
    lit[g] = (uint8_t)(f < 0 ? 0 : f > 255 ? 255 : f);
  }
  return G;
}

uint16_t *lyBg = nullptr;                                   // nen da lam toi (cache)
static uint32_t lyBgKey = 0xFFFFFFFFu;

// Cuon muot kieu lo xo tat dan (critically damped): van toc lien tuc, doi dong giua chung khong giat
static float lyScX = 0, lyScV = 0;
static int32_t lyScTarget = 0;
static uint32_t lyScAt = 0;
static bool lyScrollInit = false, lyScMove = false;
static void lyScrollReset() { lyScrollInit = false; lyScMove = false; lyScV = 0; }
static bool lyNeedFrame() { return lyScMove; }

static void lyCompose(int ci) {
  // dich: dong dang hat nam o khoang 40% chieu cao khung
  int32_t anchor = lyPH * 2 / 5;
  int32_t tgt = ci >= 0 ? lyTop[ci] + (lyNR[ci] * LY_LH) / 2 - anchor : -anchor;
  uint32_t nowMs = millis();
  if (!lyScrollInit) {
    lyScX = (float)tgt; lyScV = 0; lyScTarget = tgt; lyScAt = nowMs; lyScrollInit = true; lyScMove = false;
  } else {
    if (tgt != lyScTarget) {
      int32_t jump = tgt - lyScTarget;
      lyScTarget = tgt;
      if (jump > 260 || jump < -260) { lyScX = (float)tgt; lyScV = 0; lyScMove = false; }   // nhay xa (seek / doi bai): doi ngay
      else lyScMove = true;
      lyScAt = nowMs;
    }
    if (lyScMove) {
      uint32_t dtMs = nowMs - lyScAt;
      lyScAt = nowMs;
      if (dtMs) {
        float dt = dtMs * 0.001f;
        float d = lyScX - (float)lyScTarget;
        float e = expf(-LY_SPRING_W * dt);
        float b = lyScV + LY_SPRING_W * d;
        lyScX = (float)lyScTarget + (d + b * dt) * e;
        lyScV = (lyScV - LY_SPRING_W * b * dt) * e;
        if (fabsf(lyScX - lyScTarget) < 0.35f && fabsf(lyScV) < 10.0f) { lyScX = (float)lyScTarget; lyScV = 0; lyScMove = false; }
      }
    }
  }
  int32_t lyScrollNow = (int32_t)(lyScX + (lyScX >= 0 ? 0.5f : -0.5f));

  // nen: phan anh bia phia sau, toi di 75%; tinh 1 lan moi khi bia / bo cuc doi, moi khung chi chep lai
  uint32_t bk = (coverGen * 31u) ^ (haveCover ? 0x1234u : 0) ^ ((uint32_t)lyAW << 20) ^ ((uint32_t)lyPH << 8) ^ (uint32_t)lyAH;
  if (!lyBg || bk != lyBgKey) {
    uint16_t *dst = lyBg ? lyBg : lyrImg;
    int py0 = lyAH - lyPH;
    for (int y = 0; y < lyPH; y++) {
      uint16_t *row = dst + y * lyAW;
      int sy = py0 + y;
      if (haveCover && coverFrame && sy < coverH) {
        const uint16_t *src = coverFrame + sy * coverW;
        for (int x = 0; x < lyAW; x++) {
          if (x < coverW) { uint16_t p = src[x]; p = (p & 0xF7DE) >> 1; p = (p & 0xF7DE) >> 1; row[x] = p; }
          else row[x] = 0x0841;
        }
      } else for (int x = 0; x < lyAW; x++) row[x] = 0x0841;
    }
    for (int x = 0; x < lyAW; x++) dst[x] = 0x2104;        // vach mo o dinh khung
    lyBgKey = bk;
  }
  if (lyBg) memcpy(lyrImg, lyBg, (size_t)lyAW * lyPH * 2);

  const int pad = 7, fade = 26;
  for (int i = 0; i < lyrN; i++) {
    int n = lyNR[i];
    if (!n) continue;
    int32_t top = lyTop[i] - lyScrollNow + pad;
    if (top + n * LY_LH < 0) continue;
    if (top > lyPH) break;
    const char *s = (const char *)lyrPool + lyrOff[i];
    bool cur = (i == ci);
    uint16_t col = cur ? 0xFFFF : (i < ci ? 0x6B4D : 0x8410);   // dang hat: trang ca cau; da qua: xam toi; sap toi: xam
    const uint8_t *lp = nullptr;                                  // (v8.42: bo sang dan tung chu, hien tung cau)
    int gi = 0;
    for (int r = 0; r < n; r++) {
      int y = top + r * LY_LH;
      int mid = y + LY_LH / 2, d = mid < lyPH - mid ? mid : lyPH - mid;   // mo dan o mep tren / duoi
      int f = d >= fade ? 255 : d <= 0 ? 0 : d * 255 / fade;
      uint16_t c = lyBlend(0x0841, col, f), cl = lyBlend(0x0841, 0xFFFF, f);
      lyDrawRow(true, s, lyRS[i][r], lyRE[i][r], 14, y, c, cl, lp, gi);
    }
  }
}

// Ve khung loi vao canvas (x0,y0 = goc vung anh bia); luu vung vua ve de day rieng ra panel
static int lyRectX = 0, lyRectY = 0, lyRectW = 0, lyRectH = 0;
static uint16_t *lyOut = nullptr;                            // dem tam khi xoay ngang (gop vung loi thanh mang lien)
static void lyBlit(int x0, int y0) {
  if (!lyrImg || !lyrPool) return;
  uint32_t k2 = (lyrGen * 131u) ^ (land ? 0x5A5Au : 0) ^ ((uint32_t)SW << 16);
  if (k2 != lyLayKey) lyScrollReset();
  lyLayout(k2);
  lyCompose(lyCurIdx());
  lyRectX = x0; lyRectY = y0 + lyAH - lyPH; lyRectW = lyAW; lyRectH = lyPH;
  gfx->draw16bitRGBBitmap(lyRectX, lyRectY, lyrImg, lyRectW, lyRectH);
}

// Day rieng vung loi tu canvas ra panel (khong flush ca man hinh 320x480) => cuon muot, khong giat
static void lyPartialFlush() {
  if (!lyRectW || !lyRectH) return;
  uint16_t *fb = gfx->getFramebuffer();
  if (!fb) { gfx->flush(); return; }
  const int PW = NAT_W, PH = NAT_H;
  int px, py, pw, ph;
  uint16_t *src;
  if ((rot == 0 || rot == 2) && lyRectX == 0 && lyRectW == PW) {          // doc: vung loi la cac hang lien tiep
    py = (rot == 0) ? lyRectY : PH - lyRectY - lyRectH;
    px = 0; pw = PW; ph = lyRectH;
    src = fb + (size_t)py * PW;
  } else if ((rot == 1 || rot == 3) && lyOut) {                           // ngang: vung loi la cot doc => gop thanh mang lien
    px = (rot == 1) ? (PW - lyRectY - lyRectH) : lyRectY;
    py = (rot == 1) ? lyRectX : (PH - lyRectW - lyRectX);
    pw = lyRectH; ph = lyRectW;
    for (int y = 0; y < ph; y++) memcpy(lyOut + (size_t)y * pw, fb + (size_t)(py + y) * PW + px, (size_t)pw * 2);
    src = lyOut;
  } else { gfx->flush(); return; }
  if (px < 0 || py < 0 || px + pw > PW || py + ph > PH) { gfx->flush(); return; }
  panel->draw16bitRGBBitmap(px, py, src, pw, ph);
}

static void lyChipRect(int &x, int &y, int &w, int &h) {
  w = 62; h = 22;
  x = (land ? 288 : SW) - w - 8; y = 28 + 8;
}

static void lyDrawChip() {
  int x, y, w, h; lyChipRect(x, y, w, h);
  gfx->fillRoundRect(x, y, w, h, 11, lyrOn ? C_ACC : 0x2104);
  gfx->drawRoundRect(x, y, w, h, 11, lyrOn ? C_TXT : C_DIM);
  txtCenter("Lyrics", x + w / 2, y + 7, 1, C_TXT);
}

// Cham vao chip: tra ve true neu da xu ly

// ---------------- NGHE GAN DAY ----------------
// Doc: chip "Gan day" goc tren trai anh bia + bang 4 bai de len anh bia. Ngang: 3 bai luon hien o cot phai.
static void recChipRect(int &x, int &y, int &w, int &h) { x = 8; y = 36; w = 74; h = 22; }
static void recDrawChip() {
  int x, y, w, h; recChipRect(x, y, w, h);
  gfx->fillRoundRect(x, y, w, h, 11, recOpen ? C_ACC : 0x2104);
  gfx->drawRoundRect(x, y, w, h, 11, recOpen ? C_TXT : C_DIM);
  txtCenter(langEn ? "Recent" : "Gan day", x + w / 2, y + 7, 1, C_TXT);
}
static void recRowText(const RecSong &r, char *line2, size_t n) {
  if (r.a[0] && r.app[0]) snprintf(line2, n, "%s - %s", r.a, r.app);
  else snprintf(line2, n, "%s", r.a[0] ? r.a : r.app);
}
static void recDrawPanel() {
  gfx->fillRoundRect(REC_PX, REC_PY, REC_PW, REC_PH, 10, 0x10A2);
  gfx->drawRoundRect(REC_PX, REC_PY, REC_PW, REC_PH, 10, C_DIM);
  txt(langEn ? "Recently played" : "Nghe gan day", REC_PX + 8, REC_PY + 7, 1, C_TXT, 20);
  int cx = REC_PX + REC_PW / 2;
  if (recN < 0) { txtCenter(langEn ? "Loading..." : "Dang tai...", cx, REC_PY + 68, 1, C_DIM); return; }
  if (recN == 0) { txtCenter(langEn ? "No songs yet" : "Chua co bai nao", cx, REC_PY + 68, 1, C_DIM); return; }
  for (int i = 0; i < recN && i < 4; i++) {
    int ry = REC_ROW_Y(i), x = REC_PX;
    gfx->fillRoundRect(x + 4, ry, REC_PW - 8, REC_RH, 6, C_BTN);
    txt(rec[i].t, x + 10, ry + 5, 1, C_TXT, 33);
    char l2[64]; recRowText(rec[i], l2, sizeof(l2)); txt(l2, x + 10, ry + 16, 1, C_DIM, 33);
    gfx->fillTriangle(x + REC_PW - 18, ry + 8, x + REC_PW - 18, ry + 20, x + REC_PW - 10, ry + 14, C_ACC);
  }
}
static void recDrawLand() {
  txt(langEn ? "RECENTLY PLAYED" : "NGHE GAN DAY", REC_LX + 2, 118, 1, C_DIM, 22);
  if (recN <= 0) { txt(recN < 0 ? (langEn ? "Loading..." : "Dang tai...") : (langEn ? "No songs yet" : "Chua co bai nao"), REC_LX + 6, 140, 1, C_DIM, 22); return; }
  for (int i = 0; i < recN && i < 3; i++) {
    int ry = REC_LROW_Y(i);
    gfx->fillRoundRect(REC_LX, ry, REC_LW, 26, 5, C_BTN);
    txt(rec[i].t, REC_LX + 6, ry + 4, 1, C_TXT, 19);
    char l2[64]; recRowText(rec[i], l2, sizeof(l2)); txt(l2, REC_LX + 6, ry + 15, 1, C_DIM, 19);
    gfx->fillTriangle(REC_LX + REC_LW - 12, ry + 7, REC_LX + REC_LW - 12, ry + 19, REC_LX + REC_LW - 4, ry + 13, C_ACC);
  }
}
static void recAsk(int n) { recN = -1; recAskAt = millis(); char b[16]; snprintf(b, sizeof(b), "RECENT:%d", n); sendCmd(b); dirty = true; }

// ---------------- MAN HINH NHAC: anh bia bai dang phat + dieu khien ----------------
void renderMusic(const Gps &g, const Media &m, const Nav &nv, bool navOn, bool iconOk) {
  char nx[230];
  snprintf(nx, sizeof(nx), langEn ? "Next: %s - %s" : "Tiep: %s - %s", m.nTitle, m.nArtist);
  mqActive = false;

  if (!land) {
    gfx->fillScreen(C_BG);
    if (haveCover && coverFrame) gfx->draw16bitRGBBitmap(0, 28, coverFrame, coverW, coverH);
    else {
      drawNoteIcon(0, 28, SW, 320);
      txtCenter(T(bleConnected ? "Chua co anh bia - bam SYNC" : "Mo app NaviMusic Bridge"), SW / 2, 330, 1, C_DIM);
    }
    gfx->fillRect(0, 348, SW, SH - 348, C_PANEL);
    drawMarquee(0, m.title, 6, 354, SW - 12, 2, C_TXT, C_PANEL, 0);          // ten bai day du, tu chay neu dai
    drawMarquee(1, m.artist, 6, 374, SW - 12, 2, C_DIM, C_PANEL, 0);
    drawMarquee(2, nx, 6, 402, SW - 12 - 44, 1, C_ACC, C_PANEL, 0);
    if (lyrAvail && lyrPool && lyrImg) { if (lyrOn) lyBlit(0, 28); lyDrawChip(); }
    if (!deskOn) { recDrawChip(); if (recOpen) recDrawPanel(); }
  } else {
    gfx->fillScreen(C_PANEL);
    if (haveCover && coverFrame) gfx->draw16bitRGBBitmap(0, 28, coverFrame, coverW, coverH);
    else {
      drawNoteIcon(0, 28, 288, 288);
      txtCenter(T(bleConnected ? "Chua co anh bia" : "Mo app NaviMusic Bridge"), 144, 300, 1, C_DIM);
    }
    gfx->fillRect(292, 28, SW - 292, SH - 28, C_PANEL);      // cot thong tin ben phai (che phan anh thua neu co)
    drawMarquee(0, m.title, 298, 44, SW - 302, 2, C_TXT, C_PANEL, 292);
    drawMarquee(1, m.artist, 298, 76, SW - 302, 1, C_DIM, C_PANEL, 292);
    drawMarquee(2, nx, 298, 100, SW - 302, 1, C_ACC, C_PANEL, 292);
    if (lyrAvail && lyrPool && lyrImg) { if (lyrOn) lyBlit(0, 28); lyDrawChip(); }
    if (!deskOn) {
      if (bleConnected && (recN < 0 || recAskAt == 0) && millis() - recAskAt > 5000) recAsk(3);   // ngang: tu tai danh sach
      recDrawLand();
    }
  }
  drawTopBar(g, "");
  if (navOn) drawNavBanner(nv, iconOk);
  drawMusicButtons(m);
  drawSyncBtn();
  if (millis() < flashUntil) {                       // hieu ung vuot: >> / <<
    int cx = (land ? 144 : SW / 2), cy = 28 + 150;
    gfx->fillRoundRect(cx - 34, cy - 24, 68, 48, 14, C_ACC);
    txtCenter(flashDir > 1 ? "||" : (flashDir > 0 ? ">>" : "<<"), cx, cy - 12, 3, C_TXT);
  }
  if (millis() < volFlashUntil) {                    // am luong: thanh ngang kieu Nothing
    int cx = (land ? 144 : SW / 2), cy = 28 + 150;
    gfx->fillRoundRect(cx - 80, cy - 22, 160, 44, 14, C_BTN);
    txtCenter(volDir >= 0 ? "+" : "-", cx - 62, cy - 12, 3, C_TXT);
    gfx->drawRoundRect(cx - 42, cy - 6, 110, 12, 6, C_TXT);
    if (volPct >= 0) { int w = 106 * volPct / 100; if (w > 0) gfx->fillRoundRect(cx - 40, cy - 4, w < 8 ? 8 : w, 8, 4, C_ACC); }
  }
  finishFrame();
}

// ---------------- MAN HINH BAN DO ----------------
// =====================================================================
//   HUD CANH BAO WAZE: cot ben phai ban do (duoi nut zoom); ngang = hang ngang duoi nut zoom
// =====================================================================
#define HUD_W 46
#define HUD_H 52
static uint8_t hudCat(int k) {              // nhom de bat/tat theo hudMask
  if (k == 2 || k == 3 || (k >= 40 && k <= 46)) return 2;            // camera
  if (k == 1) return 4;                                               // canh sat
  if ((k >= 4 && k <= 7) || (k >= 13 && k <= 18) || (k >= 47 && k <= 55) || (k >= 61 && k <= 64) || k >= 76) return 8;   // su co / nguy hiem
  return 16;                                                          // bien bao (doi toc do, cam vuot, cam re, duong sat, tram thu phi, ...)
}
static void hudDist(int x, int y, long d, uint16_t col) {
  if (d < 0) return;
  char b[12];
  if (d < 1000) snprintf(b, sizeof(b), "%ldm", d < 100 ? d : (d + 5) / 10 * 10);
  else snprintf(b, sizeof(b), "%ld.%ldkm", d / 1000, (d % 1000) / 100);
  txtCenter(b, x + HUD_W / 2, y + HUD_H - 11, 1, col);
}
static void hudRing(int cx, int cy, int r, uint16_t ring) { gfx->fillCircle(cx, cy, r, ring); gfx->fillCircle(cx, cy, r - 3, 0xFFFF); }
static void hudNum(int cx, int cy, int n) {
  char b[6]; snprintf(b, sizeof(b), "%d", n);
  uint8_t sz = (n < 100) ? 2 : 1;
  txtCenter(b, cx, cy - 4 * sz + (sz == 2 ? 1 : 0), sz, 0x0000);
}
static void hudTri(int cx, int cy, const char *sym) {          // tam giac canh bao vang
  gfx->fillTriangle(cx, cy - 14, cx - 15, cy + 12, cx + 15, cy + 12, 0x0000);
  gfx->fillTriangle(cx, cy - 10, cx - 12, cy + 10, cx + 12, cy + 10, 0xFEA0);
  txtCenter(sym, cx, cy - 2, 1, 0x0000);
}
static void hudSlash(int cx, int cy, int r) { for (int t = -1; t <= 1; t++) gfx->drawLine(cx - r + 3 + t, cy - r + 3, cx + r - 3 + t, cy + r - 3, C_BAD); }
static void hudCars(int cx, int cy, uint16_t a, uint16_t b) { gfx->fillRoundRect(cx - 9, cy - 5, 7, 11, 2, a); gfx->fillRoundRect(cx + 2, cy - 5, 7, 11, 2, b); }

// Ve 1 o canh bao (bieu tuong + khoang cach)
static void hudAlert(int x, int y, int k, long d, int v) {
  int cx = x + HUD_W / 2, cy = y + 19;
  gfx->fillRoundRect(x, y, HUD_W, HUD_H, 8, C_PANEL);
  uint8_t c = hudCat(k);
  uint16_t dc = C_TXT;
  if (c == 2) {                                           // camera: than may + ong kinh
    gfx->drawRoundRect(x, y, HUD_W, HUD_H, 8, 0xFD20);
    gfx->fillRect(cx - 5, cy - 11, 10, 4, C_TXT);
    gfx->fillRoundRect(cx - 13, cy - 8, 26, 18, 3, C_TXT);
    gfx->fillCircle(cx, cy + 1, 6, 0x0000); gfx->fillCircle(cx, cy + 1, 3, 0x7BEF);
    if (k == 3) gfx->fillCircle(cx + 9, cy - 4, 2, C_BAD);           // camera den do
    dc = 0xFD20;
  } else if (k == 1) {                                    // canh sat
    gfx->fillCircle(cx, cy, 14, 0x041F);
    txtCenter("CSGT", cx, cy - 3, 1, 0xFFFF);
  } else if (k == 8 || k == 22) {                         // bien doi toc do: so moi / het han che
    hudRing(cx, cy, 15, k == 8 ? C_BAD : 0x7BEF);
    if (k == 8 && v > 0) hudNum(cx, cy, v); else if (k == 22) gfx->drawLine(cx - 9, cy + 9, cx + 9, cy - 9, 0x0000);
  } else if (k == 9 || k == 10) {                         // cam vuot / het cam vuot
    hudRing(cx, cy, 15, k == 9 ? C_BAD : 0x7BEF);
    hudCars(cx, cy, k == 9 ? 0x0000 : 0x7BEF, k == 9 ? C_BAD : 0x7BEF);
    if (k == 10) gfx->drawLine(cx - 9, cy + 9, cx + 9, cy - 9, 0x0000);
  } else if (k == 7 || k == 38) {                         // duong cam / dong
    gfx->fillCircle(cx, cy, 14, C_BAD); gfx->fillRect(cx - 9, cy - 2, 18, 5, 0xFFFF);
  } else if (k == 75) {                                   // den giao thong
    gfx->fillRoundRect(cx - 7, cy - 15, 14, 30, 4, 0x0000);
    gfx->fillCircle(cx, cy - 9, 3, C_BAD); gfx->fillCircle(cx, cy, 3, 0xFEA0); gfx->fillCircle(cx, cy + 9, 3, 0x07E0);
  } else if (k == 12) {                                   // tram thu phi
    gfx->fillRoundRect(cx - 14, cy - 11, 28, 22, 4, 0x041F); txtCenter("$", cx, cy - 7, 2, 0xFFFF);
  } else if (k >= 19 && k <= 21) {                        // tram dung nghi / lot ra
    gfx->fillRoundRect(cx - 14, cy - 11, 28, 22, 4, 0x041F); txtCenter(k == 19 ? "EXIT" : "P", cx, cy - (k == 19 ? 3 : 7), k == 19 ? 1 : 2, 0xFFFF);
  } else if (k == 23 || k == 24) {                        // khu dan cu
    gfx->fillRoundRect(cx - 15, cy - 11, 30, 22, 3, k == 23 ? 0x041F : 0x7BEF); txtCenter("KDC", cx, cy - 3, 1, 0xFFFF);
  } else if (k >= 28 && k <= 31) {                        // cam re trai/phai/quay dau/di thang
    hudRing(cx, cy, 15, C_BAD);
    txtCenter(k == 28 ? "<" : (k == 29 ? ">" : (k == 30 ? "U" : "^")), cx, cy - 7, 2, 0x0000);
    hudSlash(cx, cy, 15);
  } else if (k >= 32 && k <= 34) {                        // bat buoc di thang/re phai/re trai
    gfx->fillCircle(cx, cy, 15, 0x041F);
    txtCenter(k == 32 ? "^" : (k == 33 ? ">" : "<"), cx, cy - 7, 2, 0xFFFF);
  } else if (k == 26 || k == 27 || k == 35 || k == 36) {  // cam / lan o to, xe may
    bool ban = (k == 26 || k == 27);
    if (ban) hudRing(cx, cy, 15, C_BAD); else gfx->fillCircle(cx, cy, 15, 0x041F);
    txtCenter((k == 26 || k == 35) ? "OTO" : "XM", cx, cy - 3, 1, ban ? 0x0000 : 0xFFFF);
    if (ban) hudSlash(cx, cy, 15);
  } else if (k == 37) {                                   // duong mot chieu
    gfx->fillRoundRect(cx - 15, cy - 9, 30, 18, 3, 0x041F); txtCenter("->", cx, cy - 7, 2, 0xFFFF);
  } else if (k == 39 || (k >= 65 && k <= 74) || k == 25) { // bien cam ket hop / het moi lenh cam
    hudRing(cx, cy, 15, k == 25 ? 0x7BEF : C_BAD); hudSlash(cx, cy, 15);
  } else if (k == 11) hudTri(cx, cy, "X");                // duong sat
  else if (k == 56) hudTri(cx, cy, "^");                  // go giam toc
  else if (k == 6) hudTri(cx, cy, "=");                   // ket xe
  else hudTri(cx, cy, "!");                               // nguy hiem / tai nan / truong hoc / ... (ma moi chua biet cung vao day)
  hudDist(x, y, d, dc);
}

static void hudLimitBox(int x, int y, int lim, bool over) {
  int cx = x + HUD_W / 2, cy = y + 23;
  gfx->fillRoundRect(x, y, HUD_W, HUD_H, 8, over && ((millis() / 500) & 1) ? C_BAD : C_PANEL);
  hudRing(cx, cy, 20, C_BAD);
  hudNum(cx, cy, lim);
}

static void hudAvgBox(int x, int y, long rem) {            // vung cam vuot (Waze goi la vung toc do trung binh)
  int cx = x + HUD_W / 2, cy = y + 19;
  gfx->fillRoundRect(x, y, HUD_W, HUD_H, 8, C_PANEL);
  hudRing(cx, cy, 15, C_BAD); hudCars(cx, cy, 0x0000, C_BAD);
  hudDist(x, y, rem, C_TXT);
}

// Danh sach o can ve (toi da 3): bien gioi han, vung cam vuot, canh bao gan nhat
void drawHud() {
  struct It { uint8_t t; int k; long d; int v; } it[3]; int n = 0;
  uint32_t now = millis();
  if ((hudMask & 1) && effLimit > 0 && effSrc == 'W') { it[n].t = 0; it[n].k = effLimit; n++; }
  HAlert a[3]; int an = 0, av = 0; long al = 0;
  portENTER_CRITICAL(&mux);
  if (halAt && now - halAt < 6000) { an = halN; for (int i = 0; i < an; i++) a[i] = hal[i]; av = halAvg; al = halAvgL; }
  portEXIT_CRITICAL(&mux);
  if (!an && !av && wzAt && now - wzAt < 3000) {          // HUD Link (HLP): chi co canh bao gan nhat
    if (wzAlr > 0) { a[0].k = (int16_t)wzAlr; a[0].d = wzAlrD; a[0].v = (int16_t)wzAlrV; an = 1; }
    av = wzAvg; al = wzAvgL;
  }
  if ((hudMask & 32) && av && n < 3) { it[n].t = 1; it[n].d = al; n++; }
  for (int i = 0; i < an && n < 3; i++) {
    if (!(hudMask & hudCat(a[i].k))) continue;
    if (a[i].k == 9 && av) continue;                      // da hien vung cam vuot
    it[n].t = 2; it[n].k = a[i].k; it[n].d = a[i].d; it[n].v = a[i].v; n++;
  }
  for (int i = 0; i < n; i++) {
    int x, y;
    if (!land) { x = SW - HUD_W - 5; y = 206 + i * (HUD_H + 2); }          // doc: cot duoi nut "-" (y 206..366, ban do toi 370)
    else { x = SW - HUD_W - 5 - i * (HUD_W + 4); y = 206; }                 // ngang: hang duoi nut "-" (y 206..258, ban do toi 268)
    if (it[i].t == 0) hudLimitBox(x, y, it[i].k, spdOver);
    else if (it[i].t == 1) hudAvgBox(x, y, it[i].d);
    else hudAlert(x, y, it[i].k, it[i].d, it[i].v);
  }
}

void renderMap(const Gps &g, const Media &m, const Nav &nv, bool navOn, bool iconOk) {
  bool drawn = false;
  float vb = 0;
  char z[24];
  int cy0 = SH / 2 - 40;                         // vi tri dong thong bao giua man hinh
  int arrowMaxY = land ? 255 : 360;

#if MAP_SOURCE == 1
  bool frameOk = haveFrame && mapW == SW && mapH == SH;     // anh phai dung kich thuoc huong hien tai
  if (frameOk) {
    gfx->draw16bitRGBBitmap(0, 0, mapFrame, mapW, mapH);
    drawn = true;
    vb = (float)frameMeta.bearing;
    float ox, oy;
    if (phoneOffset(g, ox, oy)) {
      float ax = constrain(SW / 2 + ox, 14, SW - 14);
      float ay = constrain(SH / 2 + oy, 110, arrowMaxY);
      drawArrow(ax, ay, g.heading - (float)frameMeta.bearing);
    }
    snprintf(z, sizeof(z), "Z%d", frameMeta.zoom);
  } else {
    gfx->fillScreen(C_BG);
    if (!bleConnected) {
      txtCenter(T("Chua ket noi dien thoai"), SW / 2, cy0, 2, C_TXT);
      txtCenter(T("Mo app NaviMusic Bridge > BAT DAU"), SW / 2, cy0 + 28, 1, C_DIM);
    } else if (decodeFail) {
      txtCenter(T("Loi giai ma anh JPEG"), SW / 2, cy0, 2, C_BAD);
    } else if (!g.valid) {
      txtCenter(T("Cho GPS tu dien thoai..."), SW / 2, cy0, 2, C_TXT);
    } else if (haveFrame) {
      txtCenter(T("Dang doi anh ban do"), SW / 2, cy0, 2, C_TXT);
      txtCenter(T("cho huong man hinh moi..."), SW / 2, cy0 + 28, 1, C_DIM);
    } else {
      txtCenter(T("Dang nhan anh ban do..."), SW / 2, cy0, 2, C_TXT);
      if (mapRx.active && mapRx.total) {
        char pr[24]; snprintf(pr, sizeof(pr), "%u%%", (unsigned)(mapRx.got * 100 / mapRx.total));
        txtCenter(pr, SW / 2, cy0 + 28, 2, C_DIM);
      }
    }
    snprintf(z, sizeof(z), "Z-");
  }
#else
  int rows = land ? SH : 370;
  int ax = SW / 2, ay = 260;
  drawn = sdDrawMap(g, rows, ax, ay);
  vb = viewBearing;
  if (!drawn) {
    gfx->fillScreen(C_BG);
    if (!sdOk) {
      txtCenter(T("Khong doc duoc the SD"), SW / 2, cy0 - 25, 2, C_BAD);
      txtCenter(sdMsg, SW / 2, cy0 + 5, 1, C_DIM);
      txtCenter(T("Format FAT32, cam lai the cho chat"), SW / 2, cy0 + 22, 1, C_DIM);
    } else if (!availZ) {
      txtCenter(T("The SD chua co ban do"), SW / 2, cy0 - 25, 2, C_BAD);
      txtCenter(sdMsg, SW / 2, cy0 + 5, 1, C_OK);
      txtCenter(T("Can thu muc /tiles/z/x/y.jpg"), SW / 2, cy0 + 22, 1, C_DIM);
    } else txtCenter(T("Cho GPS tu dien thoai..."), SW / 2, cy0, 2, C_TXT);
  } else {
    drawArrow(ax, ay, g.heading - viewBearing);
    if (compLoaded == 0) {
      gfx->fillRect(20, 120, SW - 40, 50, C_PANEL);
      txtCenter(T("Ngoai vung ban do da nap"), SW / 2, 128, 1, C_BAD);
    }
  }
  snprintf(z, sizeof(z), "Z%d", wantZoom);
#endif

  if (drawn && vb != 0) {                        // la ban "N"
    float a = -vb * DEG_TO_RAD;
    gfx->fillCircle(24, 125, 16, C_PANEL);
    txt("N", 24 + (int)(sinf(a) * 11) - 3, 125 - (int)(cosf(a) * 11) - 4, 1, C_BAD, 1);
  }

  drawTopBar(g, z);
  if (navOn) drawNavBanner(nv, iconOk);
  drawBtn(btns[5], "+");
  drawBtn(btns[6], "-");
  drawHud();

  char nx[130];
  snprintf(nx, sizeof(nx), langEn ? "Next: %s - %s" : "Tiep: %s - %s", m.nTitle, m.nArtist);
  if (!land) {
    gfx->fillRect(0, 370, SW, 110, C_PANEL);
    txt(m.title, 6, 376, 2, C_TXT, 26);
    txt(m.artist, 6, 396, 1, C_DIM, 53);
    txt(nx, 6, 410, 1, C_ACC, 53);
  } else {
    gfx->fillRect(0, 268, SW, 52, C_PANEL);
    txt(m.title, 288, 272, 1, C_TXT, 32);
    txt(m.artist, 288, 286, 1, C_DIM, 32);
    txt(nx, 288, 300, 1, C_ACC, 32);
  }
  drawMusicButtons(m);
  finishFrame();
}

// ============================ AOD: ANH / GIF / DONG HO ============================
static const uint8_t SEG7[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};   // bit0..6 = a..g

static void seg7(int x, int y, int w, int h, int d, uint16_t col) {
  int t = w / 6; if (t < 4) t = 4;
  int hh = h / 2;
  uint8_t m = SEG7[d % 10];
  if (m & 1)  gfx->fillRoundRect(x + t, y, w - 2 * t, t, t / 2, col);
  if (m & 2)  gfx->fillRoundRect(x + w - t, y + t, t, hh - t, t / 2, col);
  if (m & 4)  gfx->fillRoundRect(x + w - t, y + hh, t, hh - t, t / 2, col);
  if (m & 8)  gfx->fillRoundRect(x + t, y + h - t, w - 2 * t, t, t / 2, col);
  if (m & 16) gfx->fillRoundRect(x, y + hh, t, hh - t, t / 2, col);
  if (m & 32) gfx->fillRoundRect(x, y + t, t, hh - t, t / 2, col);
  if (m & 64) gfx->fillRoundRect(x + t, y + hh - t / 2, w - 2 * t, t, t / 2, col);
}

static void civilFromDays(int64_t z, int &y, int &m, int &d) {
  z += 719468;
  int64_t era = (z >= 0 ? z : z - 146096) / 146097;
  unsigned doe = (unsigned)(z - era * 146097);
  unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  int64_t yy = (int64_t)yoe + era * 400;
  unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  unsigned mp = (5 * doy + 2) / 153;
  d = (int)(doy - (153 * mp + 2) / 5 + 1);
  m = (int)(mp < 10 ? mp + 3 : mp - 9);
  y = (int)(yy + (m <= 2));
}

static int aodItemCount(int o) {
  int mx = -1;
  for (int i = 0; i < aodN; i++) if (aodF[i].orient == o && aodF[i].item > mx) mx = aodF[i].item;
  return mx + 1;
}

static void aodSelect(int item) {
  int o = land ? 0 : 1;
  aodFirst = -1; aodCnt = 0;
  for (int i = 0; i < aodN; i++) if (aodF[i].orient == o && aodF[i].item == item) { if (aodFirst < 0) aodFirst = i; aodCnt++; }
  aodFi = 0; aodFrameAt = 0; aodItemAt = millis();
}

static void aodNextItem() {
  int n = aodItemCount(land ? 0 : 1);
  if (n <= 1) return;
  if (aodRandom) { int nx; do { nx = (int)random(n); } while (nx == aodCur); aodCur = nx; }
  else aodCur = (aodCur + 1) % n;
  aodSelect(aodCur);
  aodNeedDraw = true;
}

int aodCb(JPEGDRAW *p) {
  gfx->draw16bitRGBBitmap(p->x, p->y, p->pPixels, p->iWidth, p->iHeight);
  return 1;
}

static bool aodDrawFrame(const AodFrame &f) {
  bool ok = false;
  if (jpeg.openRAM(aodPool + f.off, (int)f.len, aodCb)) {
    int w = jpeg.getWidth(), h = jpeg.getHeight();
    if (w > 0 && h > 0 && w <= SW && h <= SH) {
      if (w != SW || h != SH) gfx->fillScreen(C_BG);
      jpeg.setPixelType(RGB565_LITTLE_ENDIAN);
      ok = jpeg.decode((SW - w) / 2, (SH - h) / 2, 0);
    }
    jpeg.close();
  }
  return ok;
}

static void aodChips() {
  gfx->fillRoundRect(4, 4, 46, 24, 8, C_BTN);
  nIcon(NI_ROTATE, 27, 16, C_TXT, 8);
  gfx->fillRoundRect(SW - 50, 4, 46, 24, 8, C_BTN);
  nIcon(aodMode ? NI_IMAGE : NI_CLOCK, SW - 27, 16, C_TXT, 8);
  if (notifUnread > 0) {
    char nb[8]; snprintf(nb, sizeof(nb), "%d", notifUnread > 99 ? 99 : notifUnread);
    gfx->fillRoundRect(SW / 2 - 15, 5, 30, 18, 8, C_ACC);
    txtCenter(nb, SW / 2, 10, 1, C_TXT);
  }
  drawPowerIcon(SW / 2 + 22, 2);
}

static void aodClock() {
  gfx->fillScreen(C_BG);
  if (!aodTimeOk) {
    txtCenter(T("Chua dong bo gio"), SW / 2, SH / 2 - 14, 2, C_TXT);
    txtCenter(T("Mo app NaviMusic Bridge"), SW / 2, SH / 2 + 10, 1, C_DIM);
    return;
  }
  int64_t ls = aodBase + (int64_t)((uint32_t)(millis() - aodBaseMs) / 1000);
  int64_t days = ls / 86400; int64_t sod = ls - days * 86400;
  if (sod < 0) { sod += 86400; days -= 1; }
  int hh = (int)(sod / 3600), mm = (int)((sod % 3600) / 60), ss = (int)(sod % 60);
  int y, mo, d; civilFromDays(days, y, mo, d);
  int dw = (SW - 30) * 10 / 49;
  int dh = dw * 18 / 10;
  if (dh > SH - 110) { dh = SH - 110; dw = dh * 10 / 18; }
  int g = dw / 6, c = dw / 2;
  int total = 4 * dw + 4 * g + c;
  int ox = ((mm * 7) % 9) - 4, oy = ((mm * 5) % 9) - 4;         // dich nhe moi phut de tranh chay man hinh
  int x0 = (SW - total) / 2 + ox;
  int y0 = (SH - dh - 56) / 2 + oy;
  if (y0 < 34) y0 = 34;
  seg7(x0, y0, dw, dh, hh / 10, C_TXT);
  seg7(x0 + dw + g, y0, dw, dh, hh % 10, C_TXT);
  int cx = x0 + 2 * dw + 2 * g + c / 2;
  if (ss % 2 == 0) {
    int t = dw / 6 + 2;
    gfx->fillRoundRect(cx - t / 2, y0 + dh / 3 - t / 2, t, t, t / 3, C_TXT);
    gfx->fillRoundRect(cx - t / 2, y0 + dh * 2 / 3 - t / 2, t, t, t / 3, C_TXT);
  }
  int x2 = x0 + 2 * dw + 3 * g + c;
  seg7(x2, y0, dw, dh, mm / 10, C_TXT);
  seg7(x2 + dw + g, y0, dw, dh, mm % 10, C_TXT);
  char ds[16];
  snprintf(ds, sizeof(ds), "%02d/%02d/%02d", d, mo, y % 100);
  txtCenter(ds, SW / 2 + ox, y0 + dh + 22, 4, C_DIM);
}

// ---- DESKTOP MODE: the duoi man hinh (dong ho nho + ngay | CPU / RAM / pin laptop | bai dang phat) ----
// Thanh ngang nho: nhan + % (mau theo muc tai)
static void pcBar(int x, int y, int w, const char *lb, int v, bool good) {
  txt(lb, x, y, 1, C_DIM, 4);
  int bx = x + 28, bw = w - 28 - 30;
  gfx->fillRoundRect(bx, y + 1, bw, 6, 3, C_BTN);
  if (v >= 0) {
    int f = bw * (v > 100 ? 100 : v) / 100;
    uint16_t col = good ? (v <= 20 ? C_BAD : C_OK) : (v >= 85 ? C_BAD : (v >= 60 ? 0xFD20 : C_OK));
    if (f > 0) gfx->fillRoundRect(bx, y + 1, f, 6, 3, col);
    char b[8]; snprintf(b, sizeof(b), "%d%%", v); txt(b, bx + bw + 4, y, 1, C_TXT, 4);
  } else txt("--", bx + bw + 4, y, 1, C_DIM, 4);
}
static void deskOverlay(bool mid) {                              // mid = man cho dong ho: dat the giua man hinh
  const int ph = 116, px = 8, pw = SW - 16, py = mid ? (SH - ph) / 2 : SH - ph - 8;
  gfx->fillRoundRect(px, py, pw, ph, 16, C_BG);
  const int dw = 28, dh = 50, g = 5, c = 12;
  int x0 = px + 14, y0 = py + 12;
  if (aodTimeOk) {
    int64_t ls = aodBase + (int64_t)((uint32_t)(millis() - aodBaseMs) / 1000);
    int64_t days = ls / 86400; int64_t sod = ls - days * 86400;
    if (sod < 0) { sod += 86400; days -= 1; }
    int hh = (int)(sod / 3600), mm = (int)((sod % 3600) / 60), ss = (int)(sod % 60);
    int y, mo, d; civilFromDays(days, y, mo, d);
    seg7(x0, y0, dw, dh, hh / 10, C_TXT);
    seg7(x0 + dw + g, y0, dw, dh, hh % 10, C_TXT);
    int cx = x0 + 2 * dw + 2 * g + c / 2;
    if (ss % 2 == 0) { gfx->fillRoundRect(cx - 3, y0 + dh / 3 - 3, 6, 6, 2, C_TXT); gfx->fillRoundRect(cx - 3, y0 + dh * 2 / 3 - 3, 6, 6, 2, C_TXT); }
    int x2 = x0 + 2 * dw + 3 * g + c;
    seg7(x2, y0, dw, dh, mm / 10, C_TXT);
    seg7(x2 + dw + g, y0, dw, dh, mm % 10, C_TXT);
    char ds[16]; snprintf(ds, sizeof(ds), "%02d/%02d/%04d", d, mo, y);
    txt(ds, x0, y0 + dh + 8, 1, C_DIM, 12);
  } else txt(T("Chua dong bo gio"), x0, y0 + 18, 1, C_DIM, 20);
  int rx = x0 + 4 * dw + 3 * g + c + 18;                       // cot phai: tai laptop
  int rw = px + pw - 10 - rx;
  pcBar(rx, y0 + 4, rw, "CPU", pcCpu, false);
  pcBar(rx, y0 + 22, rw, "RAM", pcRam, false);
  if (pcBat >= 0) pcBar(rx, y0 + 40, rw, pcChg ? "PIN+" : "PIN", pcBat, true);
  char tl[100], ar[100]; bool pl;
  portENTER_CRITICAL(&mux);
  strncpy(tl, media.title, 99); tl[99] = 0; strncpy(ar, media.artist, 99); ar[99] = 0; pl = media.playing;
  portEXIT_CRITICAL(&mux);
  if (strcmp(tl, "-") != 0 && tl[0]) {                          // bai dang phat (cat ngan, khong chay chu de do ton pin)
    char np[210]; snprintf(np, sizeof(np), "%s%s - %s", pl ? "" : "|| ", tl, ar);
    gfx->drawFastHLine(px + 14, py + ph - 26, pw - 28, C_BTN);
    txt(np, px + 14, py + ph - 18, 1, C_TXT, (pw - 28) / 6);
  }
}

void aodEnter() {
  if (aodActive || callOn) return;
  aodActive = true; strokeCut = millis();
  aodNeedDraw = true; aodItemDirty = true; aodItemAt = millis();
  aodTouchLock = millis() + 300;
  aodStateDirty = true;
}

void aodExit() {
  if (!aodActive) return;
  aodActive = false; strokeCut = millis();
  aodTouchLock = millis() + 600;
  lastTouchMs = millis();
  dirty = true; viewDirty = true; rotDirty = true; aodStateDirty = true;
}

// Cham don = chuyen anh/gif tiep; cham doi = ve giao dien chinh; 2 chip goc: xoay man hinh / doi anh <-> dong ho
void aodTouch() {
  static uint32_t lastPoll = 0;
  static uint8_t tapN = 0;
  static uint32_t tapUp = 0;
  if (millis() - lastPoll < 30) return;
  lastPoll = millis();
  int x = 0, y = 0;
  bool t = readTouch(x, y);
  if (t) lastTouchMs = millis();
  if (millis() >= aodTouchLock && !shadeOpen && popTouch(t, x, y)) { strokeCut = millis(); tapN = 0; return; }
  if (shadeOpen && millis() >= aodTouchLock) { shadeTouch(t, x, y); strokeCut = millis(); tapN = 0; return; }
  if (t && millis() >= aodTouchLock && swipeDownCheck(t, x, y)) { strokeCut = millis(); tapN = 0; return; }
  if (!t) swipeDownCheck(false, 0, 0);
  // Cham don = anh/gif tiep; cham doi = ve giao dien chinh (ngay o lan cham thu 2); chip goc: xoay / doi anh <-> dong ho
  Stroke st;
  while (touchPopStroke(st)) {
    if ((int32_t)(st.t0 - strokeCut) <= 0 || (int32_t)(st.t0 - aodTouchLock) < 0) continue;
    if (st.maxd >= 40 || st.t1 - st.t0 >= 700) continue;              // khong phai cham (vuot / giu lau)
    if (st.x0 < 56 && st.y0 < 34) { pendingRot = (rot + 1) & 3; tapN = 0; continue; }                     // chip XOAY
    if (st.x0 >= SW - 56 && st.y0 < 34) {                                                                // chip GIO/ANH
      aodMode = aodMode ? 0 : 1; aodSaveDirty = true; aodNeedDraw = true; aodStateDirty = true; tapN = 0; continue;
    }
    if (tapN && st.t0 - tapUp > 350) tapN = 0;
    tapN++; tapUp = st.t1;
    if (tapN >= 2) { tapN = 0; aodExit(); return; }
  }
  if (tapN && !t && millis() - tapUp > 350) {                           // het cho cham thu 2 => cham don
    tapN = 0;
    if (aodMode != 1) aodNextItem();
  }
}

void aodTick() {
  uint32_t now = millis();
  static uint32_t lastClock = 0;
  if (aodItemDirty) {
    aodItemDirty = false;
    int n = aodItemCount(land ? 0 : 1);
    if (n > 0) { if (aodCur >= n) aodCur = 0; aodSelect(aodCur); } else { aodCnt = 0; aodFirst = -1; }
    aodNeedDraw = true;
  }
  if (shadeOpen && shadeMq) aodNeedDraw = true;                 // chu chay trong bang thong bao
  if (!shadeOpen && pop.on && popMq) aodNeedDraw = true;        // chu chay trong popup
  if (aodMode != 1) {
    if (aodMode == 2 && now - lastClock >= 1000) { lastClock = now; aodNeedDraw = true; }   // desktop mode: dong ho chay tung giay
    if (aodItemCount(land ? 0 : 1) > 1 && now - aodItemAt > aodSwitchSec * 1000UL) aodNextItem();
    if (aodCnt > 1 && aodFirst >= 0) {
      uint16_t dl = aodF[aodFirst + aodFi].delayMs; if (dl < 60) dl = 60;
      if (now - aodFrameAt >= dl) { aodFi = (aodFi + 1) % aodCnt; aodNeedDraw = true; }
    }
  } else if (now - lastClock >= 1000) { lastClock = now; aodNeedDraw = true; }
  if (!aodNeedDraw) return;
  aodNeedDraw = false;
  bool deskClock = (aodMode == 2 && deskKind == 0);              // desktop mode + man cho dong ho
  if (aodMode == 1) aodClock();
  else if (deskClock) gfx->fillScreen(C_BG);
  else if (aodCnt > 0 && aodFirst >= 0) {
    if (!aodDrawFrame(aodF[aodFirst + aodFi])) { gfx->fillScreen(C_BG); txtCenter(T("Anh AOD loi"), SW / 2, SH / 2 - 8, 2, C_BAD); }
    aodFrameAt = millis();
  } else {
    gfx->fillScreen(C_BG);
    if (aodMode != 2) {
      txtCenter(T("Chua co anh AOD"), SW / 2, SH / 2 - 20, 2, C_TXT);
      txtCenter(T("Them anh/GIF trong app"), SW / 2, SH / 2 + 6, 1, C_DIM);
    }
  }
  if (aodMode == 2) deskOverlay(deskClock);
  aodChips();
  finishFrame();
}

// Xu ly 1 tin nhan thong bao: "A|id|key|app|tieu de|noi dung" | "R|id" | "C"
void exitSleep();
void notifProcess(char *m) {
  char *f[6]; int nf = 0;
  char *p = m;
  f[nf++] = p;
  while (*p && nf < 6) { if (*p == '|') { *p = 0; f[nf++] = p + 1; } p++; }
  if (m[0] == 'C') { notifN = 0; shadeScroll = 0; notifRecount(); dirty = true; aodNeedDraw = true; return; }
  if (m[0] == 'K') {                                   // cuoc goi den: K|app|ten ; KX = het do chuong
    if (m[1] == 'X') { if (callOn) { callOn = false; dirty = true; } return; }
    if (nf < 3) return;
    strncpy(callApp, f[1], sizeof(callApp) - 1); callApp[sizeof(callApp) - 1] = 0;
    strncpy(callName, f[2], sizeof(callName) - 1); callName[sizeof(callName) - 1] = 0;
    callOn = true; callAt = millis();
    if (sleepOn) exitSleep();
    if (aodActive) aodExit();
    if (shadeOpen) closeShade();
    pop.on = false; dirty = true;
    return;
  }
  if (m[0] == 'S') {                                   // dong bo: S|id,id,... = cac thong bao con tren dien thoai
    const char *lst = (nf >= 2) ? f[1] : "";
    for (int i = notifN - 1; i >= 0; i--) {
      if (notifs[i].id >= 65000 || notifs[i].key == 0xFFFF) continue;     // thong bao rieng cua app (vd sac pin)
      char b[8]; snprintf(b, sizeof(b), "%u", (unsigned)notifs[i].id);
      int bl = (int)strlen(b); bool found = false;
      for (const char *p = lst; *p; ) {
        const char *e = strchr(p, ',');
        int L = e ? (int)(e - p) : (int)strlen(p);
        if (L == bl && !strncmp(p, b, L)) { found = true; break; }
        if (!e) break;
        p = e + 1;
      }
      if (!found) shadeDelNotif(i);
    }
    dirty = true; aodNeedDraw = true;
    return;
  }
  if (nf < 2) return;
  uint16_t id = (uint16_t)atoi(f[1]);
  int pos = -1;
  for (int i = 0; i < notifN; i++) if (notifs[i].id == id) { pos = i; break; }
  if (m[0] == 'R') {
    if (pos >= 0) { shadeDelNotif(pos); dirty = true; aodNeedDraw = true; }
    return;
  }
  if (m[0] != 'A' || nf < 6) return;
  bool existed = pos >= 0, same = false, wasFresh = true;      // gui lai y het (vd sau khi noi lai): khong popup, giu trang thai da doc
  if (existed) { same = !strcmp(notifs[pos].title, f[4]) && !strcmp(notifs[pos].text, f[5]); wasFresh = notifs[pos].fresh; }
  if (pos < 0) { if (notifN < NOTIF_MAX) notifN++; pos = notifN - 1; }
  for (int i = pos; i > 0; i--) notifs[i] = notifs[i - 1];      // moi nhat len dau
  Notif &n = notifs[0];
  memset(&n, 0, sizeof(n));
  n.id = id; n.key = (uint16_t)atoi(f[2]);
  strncpy(n.app, f[3], sizeof(n.app) - 1);
  strncpy(n.title, f[4], sizeof(n.title) - 1);
  strncpy(n.text, f[5], sizeof(n.text) - 1);
  n.t = aodTimeOk ? (uint32_t)(aodBase + (int64_t)((uint32_t)(millis() - aodBaseMs) / 1000)) : 0;
  n.fresh = same ? wasFresh : !shadeOpen;
  notifRecount();
  if (popOn && !shadeOpen && !same && !callOn) popShow(0, n.key, n.title, n.text);       // vien thuoc thong bao
  dirty = true; aodNeedDraw = true;
}

// ============================ PIN ============================
static int battCurve(long vn) {     // dien ap 1 cell (da quy doi 3270..4200 mV) -> % (duong cong LiPo)
  static const uint16_t CV[21][2] = {{3270,0},{3610,5},{3690,10},{3710,15},{3730,20},{3750,25},{3770,30},{3790,35},{3800,40},{3820,45},{3840,50},
                                     {3850,55},{3870,60},{3910,65},{3950,70},{3980,75},{4020,80},{4080,85},{4110,90},{4150,95},{4200,100}};
  if (vn <= CV[0][0]) return 0;
  if (vn >= 4200) return 100;
  for (int i = 1; i < 21; i++)
    if (vn <= CV[i][0]) { long a = CV[i - 1][0], b = CV[i][0]; return CV[i - 1][1] + (int)((vn - a) * (CV[i][1] - CV[i - 1][1]) / (b - a)); }
  return 100;
}

// Moi 1 giay: doc dien ap pin, loc, doi sang %, nhan NGUON (chi pin / chi USB-C / USB-C + pin)
// Bo khong co chan bao sac/VBUS nen doan tu dien ap THO (khong loc): cam sac -> dien ap nhay len, rut -> tut xuong;
// them xu huong 90 s (dang sac -> tang dan). Noi may tinh -> them dau hieu chac chan: khung SOF cua USB.
static int avgHist(const int *h, int n, int hp, int from, int cnt) {   // trung binh 'cnt' mau, bat dau tu 'from' giay truoc
  long sm = 0; for (int k = 0; k < cnt; k++) sm += h[(hp + n * 4 - 1 - from - k) % n]; return (int)(sm / cnt);
}
void batTick() {
#ifdef HAVE_USJ_SOF
  { static uint32_t lastF = 0xFFFFFFFF; static uint8_t still = 3;
    uint32_t fr = REG_READ(USB_SERIAL_JTAG_FRAM_NUM_REG) & 0x7FF;
    if (fr != lastF) { lastF = fr; still = 0; } else if (still < 3) still++;
    usbHost = still < 2; }
#endif
  bool wasValid = batValid; int oldPct = batPct; uint8_t oldSrc = batSrc;
  if (!batEn) {
    batValid = false; batPct = -1; batCharging = false; batSrc = 0;
    if (wasValid != batValid || oldPct != batPct || oldSrc != batSrc) { batDirty = true; dirty = true; aodNeedDraw = true; }
    return;
  }
  uint32_t sum = 0; int mn = 99999, mx = 0;
  for (int i = 0; i < 16; i++) { int r = analogReadMilliVolts(PIN_BAT); sum += r; if (r < mn) mn = r; if (r > mx) mx = r; }
  batPinMv = (int)(sum / 16);
  int mv = (int)((float)batPinMv * (float)batDivX1000 / 1000.0f);
  int spread = (int)((long)(mx - mn) * batDivX1000 / 1000);              // khong co pin: chip sac dao dong -> do lech lon
  bool ok = mv >= (int)batCells * 2400 && mv <= (int)batCells * 4800 && spread < 400;
  batValid = ok;
  static int hist[120]; static int hn = 0, hp = 0; static bool usbIn = false;
  if (!ok) { hn = 0; hp = 0; usbIn = false; batMv = mv; batFilterReset = true; batPct = -1; batCharging = false; batSrc = 1; }   // dang chay ma khong thay pin = nguon USB-C
  else {
    int cur = mv / (int)batCells;
    hist[hp] = cur; hp = (hp + 1) % 120; if (hn < 120) hn++;
    bool step = false;
    if (hn >= 8) {
      int d = avgHist(hist, 120, hp, 0, 3) - avgHist(hist, 120, hp, 5, 3);     // 3 s gan nhat so voi 5-7 s truoc
      if (d >= 40 && !usbIn) { usbIn = true; step = true; }
      else if (d <= -40 && usbIn) { usbIn = false; step = true; }
    }
    int rise90 = 0;
    if (hn >= 95) {
      rise90 = avgHist(hist, 120, hp, 0, 5) - avgHist(hist, 120, hp, 90, 5);
      if (rise90 >= 15) usbIn = true;                                        // tang deu trong 90 s = dang sac
      else if (rise90 <= -25) usbIn = false;                                 // giam ro = dang chay bang pin
    }
    if (usbHost) usbIn = true;
    if (step) batFilterReset = true;                                         // doi nguon: % theo kip ngay
    if (batFilterReset) { batMv = mv; batFilterReset = false; } else batMv = (batMv * 7 + mv) / 8;
    int cell = batMv / (int)batCells;
    if (!usbIn) batSrc = 0;
    else batSrc = (cell >= (int)batFullMv - 30 && rise90 < 8) ? 3 : 2;
    batCharging = usbIn;
    int span = (int)batFullMv - (int)batEmptyMv; if (span < 300) span = 300;
    int np = battCurve(3270L + (long)(cell - (int)batEmptyMv) * (4200 - 3270) / span);
    if (batPct < 0 || np < batPct || np > batPct + 4 || step) batPct = np;  // chi giam khi chay pin; tang khi sac (>= 5%)
  }
  if (batValid != wasValid || batPct != oldPct || batSrc != oldSrc) { batDirty = true; dirty = true; aodNeedDraw = true; }
}

// Do sang = brightPct
void updateBacklight() {
  int p = brightPct;
  if (p < 5) p = 5;
  int duty = (p * p * 255) / 10000; if (duty < 6) duty = 6;
  if (sleepOn) duty = 0;                            // ngu nhe: tat han den nen
  static int last = -1;
  if (duty != last) { last = duty; blSet((uint8_t)duty); }
}

// ---- NGU NHE ----
void enterSleep(bool autoSleep) {
  if (sleepOn || callOn) return;
  sleepOn = true; sleepAuto = autoSleep; sleepDirty = true;
  updateBacklight();
  setCpuFrequencyMhz(80);                           // thap nhat van giu duoc BLE
  NimBLEAdvertising *a = NimBLEDevice::getAdvertising();
  a->stop(); a->setMinInterval(1600); a->setMaxInterval(2400); a->start();   // quang ba 1-1,5 s/lan (tiet kiem)
}
void exitSleep() {
  if (!sleepOn) return;
  sleepOn = false; sleepAuto = false; sleepDirty = true;
  setCpuFrequencyMhz(240);
  NimBLEAdvertising *a = NimBLEDevice::getAdvertising();
  a->stop(); a->setMinInterval(160); a->setMaxInterval(240); a->start();     // 100-150 ms: noi lai nhanh
  lastTouchMs = millis(); lastConnMs = millis();
  aodTouchLock = millis() + 400;                    // cham de danh thuc khong bam nham nut
  updateBacklight();
  dirty = true; viewDirty = true; rotDirty = true; aodNeedDraw = true;
}

void render() {
  Gps g; Media m; Nav nv; bool iconOk;
  portENTER_CRITICAL(&mux);
  g = gps; m = media; nv = nav; iconOk = navIconValid;
  portEXIT_CRITICAL(&mux);

  bool navOn = nv.active && (millis() - nv.ms < 180000);
  bool wantMap = mapEnabled && (uiMode == 1 || (uiMode == 0 && (navOn || routeOn)));
  if (wantMap != viewMap) { viewMap = wantMap; viewDirty = true; }

  placeButtons();
  if (viewMap) renderMap(g, m, nv, navOn, iconOk);
  else renderMusic(g, m, nv, navOn, iconOk);
}

// ========================= SETUP / LOOP =========================
// Reset ket noi: ngat moi ket noi, bo trang thai anh/tin, quang ba lai (dien thoai se tu ket noi lai)
// ============================ INTRO / WELCOME ============================
// Ten + ten tinh nang do nguoi dung dat trong app, luu trong NVS nen reset nhanh hay khoi dong lai van giu.
void drawIntro(uint32_t ms, const char *sub) {
  uint32_t t0 = millis();
  for (;;) {
    uint32_t el = millis() - t0;
    if (el > ms) el = ms;
    gfx->fillScreen(C_BG);
    int cx = SW / 2;
    int R = land ? 32 : 46;
    int py = (land ? 12 : 60) + R;
    gfx->fillCircle(cx, py, R, C_ACC);
    gfx->fillTriangle(cx - (R * 87) / 100, py + R / 2, cx + (R * 87) / 100, py + R / 2, cx, py + R * 2, C_ACC);
    gfx->fillCircle(cx, py, R - 7, C_TXT);
    // song am chuyen dong ben trong ghim
    static const float wv[9] = {0, 0.3f, -0.5f, 0.9f, -0.9f, 0.5f, -0.3f, 0.15f, 0};
    float amp = (R - 14) * (0.55f + 0.45f * sinf(el / 120.0f));
    int x0 = cx - (R - 11), step = (2 * (R - 11)) / 8;
    for (int i = 0; i < 8; i++) {
      int xa = x0 + i * step, xb = x0 + (i + 1) * step;
      int ya = py - (int)(wv[i] * amp), yb = py - (int)(wv[i + 1] * amp);
      gfx->drawLine(xa, ya, xb, yb, C_NAV);
      gfx->drawLine(xa, ya + 1, xb, yb + 1, C_NAV);
    }
    int y = py + R * 2 + 12;
    txtCenter("NaviMusic", cx, y, 2, C_TXT);            y += 22;
    txtCenter("NaviMusic Bridge", cx, y, 1, C_DIM);          y += land ? 14 : 24;
    if (uName[0]) {
      txtCenter(T("Xin chao,"), cx, y, 2, C_DIM);               y += 20;
      int len = strlen(uName);
      uint8_t sz = (len * 18 <= SW - 10) ? 3 : 2;
      txtCenter(uName, cx, y, sz, C_ACC);                    y += sz * 8 + (land ? 10 : 18);
    } else {
      txtCenter(T("Xin chao!"), cx, y, 2, C_ACC);               y += 20 + (land ? 10 : 18);
    }
    // 2 tinh nang (ten rieng) + GPS
    const char *fl[3] = {uF1, uF2, "GPS"};
    int wsum = 0;
    for (int i = 0; i < 3; i++) wsum += strlen(fl[i]) * 6 * 1 + 16;
    wsum += 2 * 6;
    int xx = cx - wsum / 2;
    for (int i = 0; i < 3; i++) {
      int w = strlen(fl[i]) * 6 + 16;
      gfx->fillRoundRect(xx, y, w, 20, 8, C_BTN);
      txt(T(fl[i]), xx + 8, y + 6, 1, C_TXT, 11);
      xx += w + 6;
    }
    if (sub && sub[0]) txtCenter(sub, cx, SH - 58, 1, C_DIM);
    int bw = SW - 80, bx = 40, by = SH - 36;
    gfx->drawRoundRect(bx, by, bw, 10, 5, C_DIM);
    int fw = (int)((uint64_t)(bw - 4) * el / (ms ? ms : 1));
    if (fw > 0) gfx->fillRoundRect(bx + 2, by + 2, fw, 6, 3, C_ACC);
    gfx->flush();
    if (el >= ms) break;
    delay(33);
  }
  dirty = true; viewDirty = true; rotDirty = true;
}

void doSoftReset() {
  resetRxState();
  haveFrame = false; haveCover = false;
  portENTER_CRITICAL(&mux);
  nav.active = false; navIconValid = false;
  portEXIT_CRITICAL(&mux);
  if (bleServer) {
    std::vector<uint16_t> peers = bleServer->getPeerDevices();
    for (uint16_t hnd : peers) bleServer->disconnect(hnd);
  }
  connCount = 0;
  bleConnected = false;
  NimBLEDevice::startAdvertising();
  dirty = true;
  drawIntro(2000, T("Dang ket noi lai..."));       // reset nhanh: intro 2 giay
}

void doReboot() {
  gfx->fillScreen(C_BG);
  txtCenter(T("Dang khoi dong lai..."), SW / 2, SH / 2 - 8, 2, C_TXT);
  gfx->flush();
  delay(300);
  ESP.restart();
}

void sendAck(ImgRx &r) {
  char b[24];
  snprintf(b, sizeof(b), "ACK:%c:%u:%d", r.tag, (unsigned)r.ackFrame, r.ackOk ? 1 : 0);
  sendCmd(b);
}

void sendRot() {
  char b[8];
  snprintf(b, sizeof(b), "ROT%d", rot);
  sendCmd(b);
}

void setup() {
  Serial.begin(115200);

  if (!gfx->begin()) Serial.println("LOI: khoi tao man hinh that bai");
  prefs.begin("navi", false);
  applyRotation(prefs.getUChar("rot", 0));         // khoi phuc huong man hinh da luu
  { String n = prefs.getString("uname", ""), a = prefs.getString("uf1", "BAN DO"), b = prefs.getString("uf2", "NHAC");
    strncpy(uName, n.c_str(), sizeof(uName) - 1); strncpy(uF1, a.c_str(), sizeof(uF1) - 1); strncpy(uF2, b.c_str(), sizeof(uF2) - 1); }
  gfx->fillScreen(C_BG);
  gfx->flush();
  blInit();
  pinMode(PIN_BAT, INPUT);
  analogSetPinAttenuation(PIN_BAT, ADC_11db);
  batEn = prefs.getBool("batEn", true);
  batCells = prefs.getUChar("batCell", 1);
  batEmptyMv = prefs.getUShort("batEmp", 3300);
  batFullMv = prefs.getUShort("batFul", 4150);
  batDivX1000 = prefs.getUShort("batDiv3", 1870);   // khoa moi: bo qua he so cu (1,33 / 2,00)
  if (batCells < 1 || batCells > 4) batCells = 1;
  if (batDivX1000 < 1000 || batDivX1000 > 6000) batDivX1000 = 1870;
  popOn = prefs.getBool("popOn", true);
  langEn = prefs.getBool("langEn", false);
  sleepEn = prefs.getBool("slpEn", true);
  sleepDiscMin = prefs.getUChar("slpD", 3); if (sleepDiscMin < 1 || sleepDiscMin > 60) sleepDiscMin = 3;
  sleepIdleMin = prefs.getUChar("slpI", 0); if (sleepIdleMin > 120) sleepIdleMin = 0;
  lastConnMs = millis();
  popSec = prefs.getUShort("popSec", 30);
  brightPct = prefs.getUChar("bright", 100);
  tileMask = prefs.getUChar("tileMask", 99);
  { int c = 0; for (int i = 0; i < 7; i++) if (tileMask & (1 << i)) c++; if (c != 4 || tileMask >= 128) tileMask = 99; }
  if (brightPct < 20 || brightPct > 100) brightPct = 100;

  Wire.begin(TOUCH_SDA, TOUCH_SCL);
  Wire.setClock(400000);
  xTaskCreatePinnedToCore(touchTask, "touch", 3072, nullptr, 2, nullptr, 0);   // doc cam ung doc lap voi viec ve

  mapRx.tag = 'M';
  coverRx.tag = 'C';
  coverRx.buf = (uint8_t *)ps_malloc(IMG_BUF_SIZE);
  coverRx.cap = IMG_BUF_SIZE;
  coverFrame  = (uint16_t *)ps_malloc((size_t)320 * 320 * 2);
#if MAP_SOURCE == 1
  mapRx.buf = (uint8_t *)ps_malloc(IMG_BUF_SIZE);
  mapRx.cap = IMG_BUF_SIZE;
  mapFrame  = (uint16_t *)ps_malloc((size_t)NAT_W * NAT_H * 2);
  if (!mapRx.buf || !mapFrame) Serial.println("LOI: khong cap phat duoc PSRAM - can bat OPI PSRAM!");
#else
  comp    = (uint16_t *)ps_malloc((size_t)COMP * COMP * 2);
  tileImg = (uint16_t *)ps_malloc(256 * 256 * 2);
  tileBuf = (uint8_t *)ps_malloc(TILE_MAX);
  viewBuf = (uint16_t *)ps_malloc((size_t)NAT_W * NAT_H * 2);
  if (!comp || !tileImg || !tileBuf || !viewBuf) Serial.println("LOI: khong cap phat duoc PSRAM - can bat OPI PSRAM!");
  sdInit();
#endif
  if (!coverRx.buf || !coverFrame) Serial.println("LOI: khong cap phat duoc PSRAM cho anh bia");
  iconPx = (uint16_t *)ps_malloc((size_t)NICON_SLOTS * 2048);
  lyrPool = (uint8_t *)ps_malloc(LYR_POOL);
  lyrImg = (uint16_t *)ps_malloc((size_t)320 * 320 * 2);
  lyrW = (LyW *)ps_malloc((size_t)LYR_MAXL * LYW_MAX * sizeof(LyW));
  lyBg = (uint16_t *)ps_malloc((size_t)320 * (LY_ROWS * LY_LH + 14) * 2);
  lyOut = (uint16_t *)ps_malloc((size_t)320 * (LY_ROWS * LY_LH + 14) * 2);   // xoay ngang: gop vung loi thanh mang lien de day rieng
  if (!lyrPool || !lyrImg) Serial.println("CANH BAO: khong cap phat duoc PSRAM cho Lyrics");
  if (iconPx) memset(iconPx, 0, (size_t)NICON_SLOTS * 2048);
  { const uint32_t tryKb[4] = {5120, 4096, 3072, 2048};
    for (int i = 0; i < 4 && !aodPool; i++) { aodPool = (uint8_t *)ps_malloc((size_t)tryKb[i] * 1024); if (aodPool) aodPoolSize = tryKb[i] * 1024; } }
  if (!aodPool) Serial.println("CANH BAO: khong cap phat duoc PSRAM cho AOD (anh/gif cho)");
  aodIdleSec = prefs.getUInt("aodIdle", 0);
  aodSwitchSec = prefs.getUInt("aodSw", 30);
  aodMusicSec = prefs.getUInt("aodMus", 120);
  aodRandom = prefs.getBool("aodRnd", true);
  aodMode = prefs.getUChar("aodMode", 0); if (aodMode > 1) aodMode = 0;
  lastTouchMs = millis();

  bleInit();
  drawIntro(3000, T("Dang khoi dong..."));          // bat nguon / khoi dong lai: intro 3 giay
}

void loop() {
  if (pendingReset) {
    int r = pendingReset;
    pendingReset = 0;
    if (r == 2) doReboot(); else doSoftReset();
  }

  if (namesDirty) {                                // luu ten (khong ghi NVS trong callback BLE)
    namesDirty = false;
    prefs.putString("uname", uName); prefs.putString("uf1", uF1); prefs.putString("uf2", uF2);
  }
  hlpPoll();
  if (otaPoll()) return;                           // dang cap nhat firmware: chi nhan + ghi flash
  {                                                // bao so phien ban firmware cho app (1 lan moi ket noi)
    if (helloAt && millis() - helloAt > 2000) {            // moi ket noi moi (da kip dang ky nhan): bao phien ban + trang thai laptop
      helloAt = 0;
      if (bleConnected) { sendCmd("FWV:" FW_VERSION); sendCmd(pcConn != 0xFFFF ? "PC:1" : "PC:0"); }
    }
    if (kickAt && millis() - kickAt > 4000) {               // ket noi moi khong phai laptop => bo ket noi "ma" cu cua dien thoai
      uint16_t keep = kickConn; kickAt = 0;
      if (keep != pcConn) {
        NimBLEServer *sv = NimBLEDevice::getServer();
        if (sv) { std::vector<uint16_t> peers = sv->getPeerDevices(); for (uint16_t hnd : peers) if (hnd != keep && hnd != pcConn) sv->disconnect(hnd); }
      }
    }
  }
  if (pendingIntro > 0) { int ms = pendingIntro; pendingIntro = 0; placeButtons(); drawIntro(ms, T("Xem thu intro")); }

  static uint32_t lastSync = 0;
  if (millis() - lastSync > 3000) {                // tu chan doan moi 3 giay
    lastSync = millis();
    if (mapRx.active && millis() - mapRx.lastMs > 4000) mapRx.active = false;       // bo anh dang do neu im lang
    if (coverRx.active && millis() - coverRx.lastMs > 4000) coverRx.active = false;
    if (bleServer) {                                // dong bo co ket noi voi so ket noi thuc
      int cnt = (int)bleServer->getConnectedCount();
      if (cnt != connCount) { connCount = cnt; bleConnected = (cnt > 0); dirty = true; viewDirty = true; rotDirty = true; }
    }
  }

  if (pendingRot >= 0) {                           // xoay tu cam ung hoac tu app
    uint8_t r = (uint8_t)pendingRot;
    pendingRot = -1;
    if (r != rot) {
      applyRotation(r);
      prefs.putUChar("rot", rot);
    }
  }

  if (aodSaveDirty) {                              // luu cai dat AOD (khong ghi NVS trong callback BLE)
    aodSaveDirty = false;
    prefs.putUInt("aodIdle", aodIdleSec); prefs.putUInt("aodMus", aodMusicSec); prefs.putUInt("aodSw", aodSwitchSec);
    prefs.putBool("aodRnd", aodRandom); prefs.putUChar("aodMode", aodMode == 2 ? deskPrevMode : aodMode);
  }
  if (cfgSaveDirty) {                              // luu cai dat pin / popup / nut / do sang
    cfgSaveDirty = false;
    prefs.putBool("batEn", batEn); prefs.putUChar("batCell", batCells);
    prefs.putUShort("batEmp", batEmptyMv); prefs.putUShort("batFul", batFullMv); prefs.putUShort("batDiv3", batDivX1000);
    prefs.putBool("slpEn", sleepEn); prefs.putUChar("slpD", sleepDiscMin); prefs.putUChar("slpI", sleepIdleMin);
    prefs.putBool("langEn", langEn); prefs.putBool("popOn", popOn); prefs.putUShort("popSec", popSec);
    prefs.putUChar("tileMask", tileMask); prefs.putUChar("bright", brightPct);
  }
  if (pendingBatCal > 0) {                         // hieu chuan: he so chia = mV pin that / mV o chan ADC
    int mvMeas = pendingBatCal; pendingBatCal = 0;
    uint32_t sm = 0; for (int i = 0; i < 16; i++) sm += analogReadMilliVolts(PIN_BAT);
    int pin = (int)(sm / 16);
    if (pin > 300 && mvMeas > 1500) {
      long d = (long)mvMeas * 1000L / pin;
      if (d >= 1000 && d <= 6000) { batDivX1000 = (uint16_t)d; batFilterReset = true; cfgSaveDirty = true; batDirty = true; }
    }
  }
  { static uint32_t lastBl = 0, lastPopTx = 0, lastBat = 0, lastBatTx = 0;
    if (millis() - lastBat >= 1000) { lastBat = millis(); batTick(); }
    if (bleConnected && (batDirty || millis() - lastBatTx > 10000)) {   // bao pin cho app
      batDirty = false; lastBatTx = millis();
      char b[64];
      snprintf(b, sizeof(b), "BAT:%d:%d:%d:%u:%d:%d:%d:%d", batValid ? batPct : -1, batMv, batValid ? 1 : 0, (unsigned)batDivX1000, batPinMv, (batValid && batCharging) ? 1 : 0, (int)batSrc, usbHost ? 1 : 0);
      sendCmd(b);
    }
    if (millis() - lastBl >= 250) { lastBl = millis(); updateBacklight(); }
    if (pop.on && (int32_t)(millis() - pop.until) > 0) popHide();
    if (bleConnected && (popDirty || millis() - lastPopTx > 10000)) {   // bao trang thai popup cho app
      popDirty = false; lastPopTx = millis();
      char b[16];
      snprintf(b, sizeof(b), "POP:%d", popOn ? 1 : 0);
      sendCmd(b);
    }
  }
  if (pendingAodFree) {                            // nut "giai phong bo nho AOD" tren app
    pendingAodFree = false;
    aodN = 0; aodUsed = 0; aodRx.active = false; aodLastSeq = -1; aodAckPend = false;
    aodCur = 0; aodCnt = 0; aodFirst = -1; aodItemDirty = true;
    if (aodActive) aodExit();
    aodStateDirty = true;
  }
  if (pendingAod >= 0) { int a = pendingAod; pendingAod = -1; if (a) aodEnter(); else aodExit(); }
  if (aodAckPend) {
    aodAckPend = false;
    char b[24]; snprintf(b, sizeof(b), "AODACK:%u:%d", (unsigned)aodAckSeq, aodAckOk ? 1 : 0);
    sendCmd(b);
  }
  if (aodStateDirty && bleConnected) {
    aodStateDirty = false;
    char b[40]; snprintf(b, sizeof(b), "AODS:%d:%d:%d:%u:%u", aodActive ? 1 : 0, (int)aodMode, (int)aodN, (unsigned)(aodUsed / 1024), (unsigned)(aodPoolSize / 1024));
    sendCmd(b);
  }
  {                                                  // ---- NGU NHE: quyet dinh ngu / thuc ----
    if (bleConnected) lastConnMs = millis();
    if (wakeReq) { wakeReq = false; exitSleep(); }
    if (deskReq) {                                   // bat che do Ban: vao AOD kieu 2
      deskReq = false;
      sendCmd("PC:1");                                // dien thoai: ngung gui nhac / anh bia / loi / anh man cho
      lyrClear(0);
      if (!deskOn) { deskOn = true; deskPrevMode = (aodMode == 2) ? 0 : aodMode; aodMode = 2; if (sleepOn) exitSleep(); if (!aodActive && !media.playing) aodEnter(); aodNeedDraw = true; aodStateDirty = true; dirty = true; }   // dang phat nhac => giu man hinh nhac day du
    }
    if (deskOffReq) {
      deskOffReq = false;
      if (deskOn) { deskOn = false; dirty = true; if (aodMode == 2) { aodMode = deskPrevMode; if (aodActive) aodExit(); } }
      pcCpu = pcRam = pcBat = -1; lyrClear(0); aodStateDirty = true;
      sendCmd("PC:0");                                // dien thoai: gui lai nhac + anh bia + loi + anh man cho

    }
    if (sleepReq) { sleepReq = false; enterSleep(false); }
    bool navS = nav.active && millis() - nav.ms < 180000;
    if (!sleepOn && sleepEn && batSrc == 0 && batValid) {                        // chi tu ngu khi dang chay BANG PIN
      if (!bleConnected && millis() - lastConnMs > sleepDiscMin * 60000UL) enterSleep(true);
      else if (sleepIdleMin && !navS && millis() - lastTouchMs > sleepIdleMin * 60000UL) enterSleep(true);
    }
    if (sleepOn && sleepAuto && batSrc != 0) exitSleep();                        // cam USB-C => thuc lai
    if (sleepDirty && bleConnected) { sleepDirty = false; sendCmd(sleepOn ? "SLP:1" : "SLP:0"); }
  }
  {
    bool navNow = nav.active && millis() - nav.ms < 180000;
    bool playNow = media.playing;
    static bool pNav = false, pPlay = false, pRoute = false;
    // Dang o AOD ma bat dau dan duong / chon diem den / bam phat nhac => ve giao dien chinh
    if (aodActive && ((navNow && !pNav) || (routeOn && !pRoute) || (playNow && !pPlay))) aodExit();
    pNav = navNow; pPlay = playNow; pRoute = routeOn;
    // Tu vao AOD: dang nghe nhac dung moc rieng; khong tu vao khi dang dan duong
    uint32_t thr = playNow ? aodMusicSec : aodIdleSec;
    // Che do Ban: dang phat nhac => o lai man hinh nhac (chu chay, loi, cu chi); dung nhac 30 s + khong cham 30 s => ve man hinh Ban
    static uint32_t deskPlayAt = 0;
    if (playNow) deskPlayAt = millis();
    if (deskOn) {
      thr = 0;
      if (!sleepOn && !aodActive && !playNow && !navNow && millis() - deskPlayAt > 30000 && millis() - lastTouchMs > 30000) aodEnter();
    }
    if (!sleepOn && !aodActive && !navNow && thr > 0 && millis() - lastTouchMs > thr * 1000UL && (aodN > 0 || aodMode == 1)) aodEnter();
  }

  if (sleepOn) {                                     // dang ngu: chi doc cham de danh thuc (5 lan/giay)
    static uint32_t lp = 0; int sx, sy;
    if (millis() - lp > 200) { lp = millis(); if (readTouch(sx, sy)) exitSleep(); }
  } else if (aodActive) aodTouch(); else handleTouch();

  if (mapRx.ackPending)   { mapRx.ackPending = false;   sendAck(mapRx); }
  if (coverRx.ackPending) { coverRx.ackPending = false; sendAck(coverRx); }

#if MAP_SOURCE == 1
  if (mapRx.ready) decodeFrame();
  if (mapRx.clear) { haveFrame = false; mapRx.clear = false; dirty = true; }
#endif
  if (coverRx.ready) decodeCover();
  if (coverRx.clear) { haveCover = false; coverGen = coverGen + 1; coverRx.clear = false; dirty = true; }

  while (nqTail != nqHead) {                         // tin nhan thong bao tu app
    notifProcess(nq[nqTail]);
    nqTail = (nqTail + 1) % 4;
  }
  static uint32_t lastIconReq = 0;
  if (bleConnected && millis() - lastIconReq > 2500) {   // xin app gui lai icon con thieu (sau khi ESP32 khoi dong lai...)
    lastIconReq = millis();
    for (int i = 0; i < notifN; i++) {
      if (iconSlotOf(notifs[i].key) < 0 && millis() - notifs[i].reqAt > 12000) {
        notifs[i].reqAt = millis();
        char b[24]; snprintf(b, sizeof(b), "NICON:%u", (unsigned)notifs[i].key);
        sendCmd(b);
        break;
      }
    }
  }

  static uint32_t lastRender = 0, lastTick = 0, lastView = 0;
  uint32_t nowMs = millis();
  if (nowMs - lastTick > 1000) { lastTick = nowMs; dirty = true; }
  if ((mqActive && !viewMap) || (navMq && nav.active && !aodActive && !shadeOpen) || (shadeOpen && shadeMq && !aodActive) || (pop.on && popMq && !aodActive && !shadeOpen)) dirty = true;   // chu chay: ve lai lien tuc
  // Loi: chi ve lai khung loi trong canvas roi day rieng vung do ra panel (khong flush ca man hinh) => cuon muot
  static bool prevLyOn = false;
  if (lyrOn && !prevLyOn) lyScrollReset();             // vua bat loi: hien dung cau hien tai, khong cuon tu vi tri cu
  prevLyOn = lyrOn;
  bool lyBand = lyrOn && lyrAvail && lyrPool && lyrImg && !viewMap && !aodActive && !shadeOpen && !pop.on && !callOn && !recOpen && !spdOver && !sleepOn && !otaOn
      && nowMs >= flashUntil && nowMs >= volFlashUntil;
  bool lyDrew = false;
  if (lyBand) {
    static int lastCi = -2; static uint32_t lyNext = 0;
    int ci = lyCurIdx();
    bool want = ci != lastCi || lyNeedFrame();
    if (want && nowMs >= lyNext) {
      lastCi = ci;
      lyBlit(0, 28);
      lyPartialFlush();
      lyDrew = true;
      lyNext = nowMs + (lyNeedFrame() ? 16 : 0);
    }
  }
  if (millis() < flashUntil || flashUntil) { if (millis() >= flashUntil && flashUntil) { flashUntil = 0; dirty = true; } }
  if (volFlashUntil && millis() >= volFlashUntil) { volFlashUntil = 0; dirty = true; }
  if (shAnimDir) {                                   // muc thong bao truot ra (3 px/ms) roi xoa
    int off = shAnimFrom + shAnimDir * (int)(millis() - shAnimAt) * 3;
    if (!shadeOpen || abs(off) >= sg.w) {
      if (shadeOpen) {
        if (shAnimGroup) userDelKey(shAnimKey);
        else for (int i = 0; i < notifN; i++) if (notifs[i].id == shAnimId) { userDelNotif(i); break; }
        shadeClamp();
      }
      shAnimDir = 0; shDragRow = -1; shDragX = 0; dirty = true; aodNeedDraw = true;
    } else { shDragX = off; shFrame = true; }
  }
  if (shFrame) { shFrame = false; if (shadeOpen && !sleepOn) { drawShade(); gfx->flush(); } }   // chi ve lai bang (muot)
  if (popAnimDir) {                                  // popup truot ra roi xoa
    int off = popAnimFrom + popAnimDir * (int)(millis() - popAnimAt) * 3;
    if (!pop.on || abs(off) > SW) {
      if (pop.on) for (int i = 0; i < notifN; i++)
        if (notifs[i].key == pop.key && !strcmp(notifs[i].title, pop.title) && !strcmp(notifs[i].text, pop.text)) { userDelNotif(i); break; }
      popHide();
    } else { popDragX = off; fastUntil = millis() + 100; dirty = true; aodNeedDraw = true; }
  }
  { static uint32_t lastSp = 0, overSince = 0;      // canh bao toc do (qua gioi han >= 2 s; het khi <= gioi han - 3)
    if (millis() - lastSp >= 250) {
      lastSp = millis();
      float sp; bool ok;
      portENTER_CRITICAL(&mux); sp = gps.speed; ok = gps.valid && (millis() - gps.lastMs < 5000); portEXIT_CRITICAL(&mux);
      bool wzOk = wzAt && millis() - wzAt < 3000;
      if (!ok && wzOk && wzSpd >= 0) { sp = (float)wzSpd; ok = true; }      // khong co GPS tu app: dung toc do Waze
      // Gioi han dang dung: Waze > OpenStreetMap > muc co dinh. Xe may: gioi han theo duong khong vuot muc co dinh.
      int src = 0; char sc = 'F';
      if (spdLimit && limRoad) {
        if (wzOk && wzLim > 0) { src = wzLim; sc = 'W'; }
        else if (appWzLim > 0) { src = appWzLim; sc = 'W'; }
      }
      int eff = !spdLimit ? 0 : (src ? ((limCapMoto && src > spdLimit) ? spdLimit : src) : spdLimit);
      if (eff != effLimit || sc != effSrc) { effLimit = eff; effSrc = sc; dirty = true; }
      bool was = spdOver;
      if (!eff || !ok) { spdOver = false; overSince = 0; }
      else if (sp > eff) { if (!overSince) overSince = millis(); if (millis() - overSince >= 2000) spdOver = true; }
      else { overSince = 0; if (sp <= eff - 3) spdOver = false; }
      if (spdOver != was) dirty = true;
    }
    static bool ph = false;
    if (spdOver && !aodActive) { bool p = ((millis() / 500) & 1) != 0; if (p != ph) { ph = p; dirty = true; fastUntil = millis() + 100; } }
  }
  if (callOn && millis() - callAt > 90000) { callOn = false; dirty = true; }   // an toan: tu an sau 90 s
  if (sleepOn) {
    dirty = false;                                   // dang ngu: khong ve
  } else if (aodActive) {
    aodTick();
    dirty = false;
  } else if (dirty && !lyDrew && !(lyBand && lyNeedFrame()) && millis() - lastRender > (millis() < fastUntil ? 30UL : 150UL)) {
    dirty = false;
    lastRender = millis();
    render();
  }
  if (viewDirty || rotDirty || millis() - lastView > 5000) {   // bao man hinh + huong cho dien thoai
    viewDirty = false; rotDirty = false;
    lastView = millis();
    if (bleConnected) { sendView(); sendRot(); aodStateDirty = true; popDirty = true; sleepDirty = true; }
  }
  delay(sleepOn ? 40 : ((lyBand && lyNeedFrame()) ? 3 : 10));
}
