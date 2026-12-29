/* nv_clt.h - canh long that (ban 84). Quan tri 29/12 xem ban dung tu manh cat cua hinh: "phia sau chua dep, chua giong canh that, nhin nhua nhua qua, no phai la 3d".
 * Cach moi: hinh canh cua game chi cho biet DANG (dau long o dau, long moc huong nao, bao nhieu hang) va MAU ; con tung cai long thi dung that: mot la mong cong co than long nam giua, hai ben la soi long nho xien,
 * mep to nhe, xep nhieu hang chong len nhau nhu canh chim, canh tay canh day tron boc long nho. Khong dan hinh ve len than nua nen khong con vet den, cuc lon nhu dat nan.
 *
 * 3 tang, moi tang 1 tep:
 *   nv_clbc.h  bo cuc: hinh -> danh sach long (clt) + xuong canh         clt_bo_cuc     (luong phu)
 *   nv_cllu.h  luoi: danh sach -> dinh + tam giac (cltd)                 clt_luoi       (luong phu)
 *   nv_clve.h  tam hinh long dung san bang phep tinh, chuong trinh, ve    clt_*          (luong ve)
 * Canh khong phai long (buom, mang, may, vat deo lung) khong qua day: clt_bo_cuc tra 0 va moi thu di duong cu. Vat trang tri tren canh long (ngoc, ngoi sao, vong vang, xuong kim loai) van la manh cua duong cu, nam tren long */
#define CLT_DIEM 8          /* so diem doc truc 1 cai long, 0 = goc, 7 = dau */
#define CLT_TOIDA 320       /* so long toi da cua ca 2 canh (minh) */
#define CLT_XUONG 12
typedef struct {
    float p[CLT_DIEM][2];   /* truc cua long, toa do d cua hinh canh (X phai man, Y len, chan nguoi = 0 0), cong theo dang ve */
    float mau[CLT_DIEM][3]; /* mau than doc truc 0..1 (nhu trong hinh, khong doi he mau), da bo net vien den va dom sang le */
    float vien[3];          /* mau mep long (vien vang, vien trang...) ; hinh khong co vien rieng thi = mau than o dau long */
    float rong;             /* nua be rong lon nhat (d) */
    float sang;             /* 0..1 tu phat sang (lua, nang luong, neon) */
    short hang;             /* 1 = long bay ngoai cung ; 2, 3... long phu, cang lon cang gan vai va nam ngoai cung (de len hang truoc) */
    unsigned char ben;      /* 0 canh ben trai hinh (ben phai nguoi), 1 ben phai hinh */
    unsigned char loai;     /* 0 long bay dai dau nhon, 1 long canh dau tron, 2 long phu ngan, 3 long to mem, 4 phien bang / ngoc / kim loai (cung, canh thang) */
} clt;
typedef struct {
    clt *l; int so;                         /* xep san: hang 1 truoc ; trong 1 hang tu mep truoc (dau canh) ve mep sau (sat than) */
    float xg[2][CLT_XUONG][3];              /* xuong canh tay: x, y, ban kinh (d), tu vai (0) ra dau canh (11) */
    float mx[2][CLT_XUONG][3];              /* mau long boc xuong */
    int co[2];                              /* canh ben nao co */
} cltb;
/* dinh gui GPU, 32 byte, moi thuoc tinh bat dau o boi so cua 4 */
typedef struct {
    int16_t p[4];           /* x y (x 200), z (x 800, > 0 = ra truoc nguc) , w: cach song long co dau (x 200) */
    int8_t n[4];            /* phap tuyen mat sau lung cua la (chuong trinh tu lat khi nhin mat kia), n[3]: huong soi long: goc xien so voi truc */
    uint8_t b[4];           /* xa goc canh 0..255 ; doc long goc -> dau 0..255 (rung) ; pha ngau nhien cua long ; khuat 0..255 (255 = thoang) */
    uint8_t t[4];           /* cho trong tam hinh long: u (0 mep trai, 128 song, 255 mep phai), v (0 goc, 255 dau) ; loai ; sang */
    uint8_t m[4];           /* mau than ; m[3]: do mong (nang xuyen qua) */
    uint8_t v[4];           /* mau vien ; v[3]: hang */
    uint8_t c[4];           /* nhom 1 / 2 (canh ben phai / trai nguoi), tam xoay x y + 128 (gap quat), du phong */
} cltd;
typedef struct { cltd *v; uint16_t *t; int nv, nt, mv, mt; } cltlu;
