/*
 * App.m - app iOS "thuan" cho client Avatar 250 (2.5.8): client J2ME da dich san sang ma may ARM64,
 * KHONG chay qua gia lap / bo thong dich.
 *   - man hinh game phu vung an toan: Canvas rong 240 / 320 / 360 (cai dat), cao theo ti le man hinh
 *   - ban ban ca ve gap doi (vd 480 x 930) cho net
 *   - nut "Aa": cham = bat/tat ban phim iPhone (go thang vao o chu cua game), giu 1 giay = cai dat (chi co giao dien)
 *   - may chu: dien san trong app (server.dat ma hoa do DoiMayChu / trang cai VPS ghi); khong co o nhap, khong hien IP o dau
 *   - hop nhap chu cua game (Form / TextBox) = UIAlertController
 *   - "-autotest": tu dang nhap + chup man hinh (CI iOS Simulator), "-avatar.server host:cong" dat may chu
 */
#import <UIKit/UIKit.h>
#import <AVFoundation/AVFoundation.h>
#import <AudioToolbox/AudioToolbox.h>
#include <pthread.h>
#include <unistd.h>
#include <execinfo.h>
#include <fcntl.h>
#include <signal.h>
#include <time.h>
#include <mach/mach.h>
#include <mach-o/dyld.h>
#include <sys/ucontext.h>
#include "platform.h"
#ifdef J2N_GL
#define GLES_SILENCE_DEPRECATION 1
#import <OpenGLES/EAGL.h>
#import <OpenGLES/EAGLDrawable.h>
#include <OpenGLES/ES3/gl.h>
#import <QuartzCore/CAEAGLLayer.h>
#endif

#define MIDLET "main.GameMidlet"
#define HD_CANVAS "FishGame"

static int gW = 240, gH = 426;          /* Canvas co so (man phong to = gap 2) */
/* ban 91b (31/12 "phai muot hon, nhanh hon"): khung hinh xoay vong. Luong ve chep khung vao 1 bo dem ranh ; luc hien, CGImage doc THANG bo dem do. Truoc day moi khung phai chep them 1 lan, xin
 * moi 10 - 14 MB bo nho, va luong ve cho luong giao dien chep xong. He thong dung xong anh thi goi khung_tra: bo dem ranh lai. */
#define KH_SO 5
typedef struct { uint32_t *px; size_t cap; int w, h, ban; } khung_t;            /* ban: dang ve vao / cho hien / he thong dang doc */
static khung_t gKh[KH_SO];
static int gKhMoi = -1;                 /* khung moi nhat chua hien */
static pthread_mutex_t gKhMu = PTHREAD_MUTEX_INITIALIZER;
void gfx_chep_lon(uint32_t *d, const uint32_t *s, size_t n);
static volatile int gFrameNo, gShownNo;
static NSString *gDataDir;
static NSString *gJar;
static BOOL gStarted, gAutotest;
static NSString *gArgServer;
/* Ban "Avatar 250 HD" (trong goi app co tep hd.cfg): man NGANG + may ve net cao (moi diem game = gHdK diem anh that, anh
   phong to thong minh, chu / khung net), dieu khien cham thang tren man hinh. Ban thuong (khong co tep) giu nguyen nhu cu. */
static BOOL gBanHd;
/* ban man NGANG ("Avatar 250 HD", goi co hd.cfg). Tu lan 42 ban thuong (man DOC) cung chay may ve net cao (gBanHd luon bat):
   giu man doc, khung game nam trong vung an toan, giu ban phim ao cua game (client tu nhan ra theo hinh dang man). */
static BOOL gBanNgang;
static int gHdK;
/* ban 75: ban DOC xoay ngang khi vao Chien Truong Sinh Ton (plat_xoay). gXoay = game dang muon man ngang ; gDaNgang = khung logic da doi sang co man ngang ;
   gW0 x gH0 = khung man doc de tra ve ; Doi cac bien nay va gW, gH phai giu xoay_mu */
static pthread_mutex_t xoay_mu = PTHREAD_MUTEX_INITIALIZER;
static volatile int gXoay;
static int gDaNgang, gW0, gH0, gLe[5];

@class GameVC;
static void log_roots(const char *when);
static void autotest(void);
static void lm_khoi_dong(void);
static __weak GameVC *gVC;
/* game dang xin ban phim (KbHook: o go chu cua game). 0 = ban phim do nguoi choi tu bat bang nut Aa */
static int gGameXinPhim = 0;
/* lan 62 - ban doc do hoa "Thuong": chat xong ban phim iPhone khong tu dong, cham ra ngoai cung khong dong (tester).
   gXinPhimLuc = lan gan nhat game xin ban phim (KbHook); dong_phim_thuong() dong ban phim khi cham vao man choi. */
static NSTimeInterval gXinPhimLuc = 0;
static void dong_phim_thuong(void) __attribute__((unused));

static const int SIZES[] = {240, 320, 360};
static NSString *const SIZE_NAMES[] = {@"To (240)", @"Vừa (320)", @"Nhỏ (360)"};

/* ============================================================ cai dat */
static NSUserDefaults *prefs(void) { return NSUserDefaults.standardUserDefaults; }

/* may chu dien san trong app: server.dat (ma hoa + xac thuc, do DoiMayChu / trang cai dat VPS ghi). Giai ma o ma may C,
   dia chi khong nam o dang chu trong IPA va khong ghi log. 1 = hop le (da dat may chu). */
static BOOL gEncOk;
static BOOL loadBundledEnc(void) {
    NSString *p = [NSBundle.mainBundle pathForResource:@"server" ofType:@"dat"];
    NSData *d = p ? [NSData dataWithContentsOfFile:p] : nil;
    if (!d.length || d.length > 512) return NO;
    return j2n_set_server_enc((const unsigned char *)d.bytes, (int)d.length) ? YES : NO;
}

/* chi cho ban chua gan may chu: tham so -avatar.server (CI chay thu) > da luu.
   Trong app khong co o nhap va khong hien dia chi may chu o dau (chu server khong muon lo IP). */
static NSString *savedServer(void) {
    if (gArgServer.length) return gArgServer;
    NSString *s = [prefs() stringForKey:@"server"];
    return s ?: @"";
}

/* bo http://, duong dan, khoang trang neu nguoi choi dan ca link */
static NSString *normalizeServer(NSString *s) {
    s = [s stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
    NSRange r = [s rangeOfString:@"://"];
    if (r.location != NSNotFound) s = [s substringFromIndex:r.location + 3];
    r = [s rangeOfString:@"/"];
    if (r.location != NSNotFound) s = [s substringToIndex:r.location];
    return [s stringByReplacingOccurrencesOfString:@" " withString:@""];
}

static int savedWidth(void) {
    NSInteger v = [prefs() integerForKey:@"vw"];
    for (int i = 0; i < 3; i++) {
        if (SIZES[i] == v) return (int)v;
    }
    return SIZES[0];
}

/* ============================================================ man hinh */
@interface ScreenView : UIView
@end

@implementation ScreenView {
    BOOL _down;
    UITouch *_t1;            /* ngon dau (con tro cua game) */
    UITouch *_t2;            /* ngon thu hai (ban 26) */
    int _ma2;                /* ma phim da gui cho ngon thu hai (tha phai gui dung ma nay) */
}

- (instancetype)initWithFrame:(CGRect)f {
    if ((self = [super initWithFrame:f])) {
        self.layer.magnificationFilter = kCAFilterNearest;
        self.layer.minificationFilter = kCAFilterLinear;
        self.backgroundColor = UIColor.blackColor;
        self.multipleTouchEnabled = YES;     /* ban 26: ngon thu hai tren ban phim ao cua game (di cheo) */
        self.layer.contentsGravity = kCAGravityResize;
    }
    return self;
}

- (CGPoint)gamePoint:(UITouch *)t {
    CGPoint p = [t locationInView:self];
    CGSize s = self.bounds.size;
    int x = (int)(p.x * gW / MAX(s.width, 1));
    int y = (int)(p.y * gH / MAX(s.height, 1));
    return CGPointMake(MAX(0, MIN(gW - 1, x)), MAX(0, MIN(gH - 1, y)));
}

/* Ban 26: ngon DAU = con tro cua game (nhu truoc). Ngon THU HAI (cham them trong luc ngon dau con giu) gui bang ma phim rieng
   -(1 << 24) - (y << 12 | x) (toa do man game): KbHook.ngon2 doi ra phim cua o ban phim ao dang cham -> giu duoc 2 phim huong
   cung luc (di cheo), hoac vua di vua bam OK. Ngon thu ba tro di bo qua. */
- (void)touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)e {
    if (!gStarted) return;
    for (UITouch *t in touches) {
        CGPoint p = [self gamePoint:t];
        if (!_t1) {
            _t1 = t;
            _down = YES;
            /* (lan 62 dong ban phim o day; lan 63 bo: game con o che do go chu thi vung ban phim ao bi den - de KbHook tu thoat che do go chu) */
            j2n_post(J2N_POINTER_PRESS, (int)p.x, (int)p.y);
        } else if (!_t2 && t != _t1) {
            _t2 = t;
            _ma2 = -((1 << 24) + (((int)p.y & 0xFFF) << 12 | ((int)p.x & 0xFFF)));
            j2n_post(J2N_KEY_PRESS, _ma2, 0);
        }
    }
}

/* Ban 69 (Dua Xe, can tron): ngon thu hai cung bao luot keo - giu nut Nhay / Nitro truoc roi moi dat ngon kia vao can van lai duoc */
- (void)touchesMoved:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)e {
    if (_down && _t1 && [touches containsObject:_t1]) {
        CGPoint p = [self gamePoint:_t1];
        j2n_post(J2N_POINTER_DRAG, (int)p.x, (int)p.y);
    }
    if (_t2 && [touches containsObject:_t2]) {
        CGPoint p = [self gamePoint:_t2];
        j2n_post(J2N_POINTER2_DRAG, -((2 << 24) + (((int)p.y & 0xFFF) << 12 | ((int)p.x & 0xFFF))), 0);
    }
}

- (void)touchesEnded:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)e {
    if (_t2 && [touches containsObject:_t2]) {
        _t2 = nil;
        j2n_post(J2N_KEY_RELEASE, _ma2, 0);
    }
    if (_t1 && [touches containsObject:_t1]) {
        CGPoint p = [self gamePoint:_t1];
        _t1 = nil;
        if (_down) {
            _down = NO;
            j2n_post(J2N_POINTER_RELEASE, (int)p.x, (int)p.y);
        }
    }
}

- (void)touchesCancelled:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)e {
    [self touchesEnded:touches withEvent:e];
}
@end

#ifdef J2N_GL
/* ============================================================ mat ve GL (ban 75: Chien Truong Sinh Ton ve bang OpenGL ES 3)
 * GlView nam trong khung game (khong nhan cham), chi co mat khi dang o Chien Truong. Moi lenh GL chay o luong ve cua game giua plat_gl_lay va
 * plat_gl_xong / plat_gl_nha (giu gl_mu). iPhone dong ngay app nao goi GL luc o nen: ra nen thi doi xong khung dang ve, glFinish roi khoa lai. */
static char gDataDirC[1024];
static pthread_mutex_t gl_mu = PTHREAD_MUTEX_INITIALIZER;
static EAGLContext *gl_c;
static CAEAGLLayer *gl_lop;
static int gl_doi, gl_co_doi, gl_nen, gl_xin;
static GLuint gl_fb, gl_rb;
static GLint gl_w, gl_h;

static void gl_dat_lop(CAEAGLLayer *l) {
    pthread_mutex_lock(&gl_mu);
    gl_lop = l;
    gl_doi++;
    pthread_mutex_unlock(&gl_mu);
}

static void gl_ra_nen(int nen) {
    pthread_mutex_lock(&gl_mu);
    if (nen && gl_c) {
        EAGLContext *cu = [EAGLContext currentContext];
        [EAGLContext setCurrentContext:gl_c];
        glFinish();
        [EAGLContext setCurrentContext:cu];
    }
    gl_nen = nen;
    pthread_mutex_unlock(&gl_mu);
}

@interface GlView : UIView
@end

@implementation GlView {
    CGSize _co;
}
+ (Class)layerClass { return CAEAGLLayer.class; }

- (instancetype)initWithFrame:(CGRect)f {
    if ((self = [super initWithFrame:f])) {
        self.userInteractionEnabled = NO;
        self.opaque = YES;
        self.backgroundColor = UIColor.blackColor;
        self.contentScaleFactor = UIScreen.mainScreen.nativeScale;
        self.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
        CAEAGLLayer *l = (CAEAGLLayer *)self.layer;
        l.opaque = YES;
        l.drawableProperties = @{kEAGLDrawablePropertyRetainedBacking: @NO, kEAGLDrawablePropertyColorFormat: kEAGLColorFormatRGBA8};
    }
    return self;
}

- (void)layoutSubviews {
    [super layoutSubviews];
    CGSize s = self.bounds.size;
    if (!CGSizeEqualToSize(s, _co) && s.width > 1 && s.height > 1) {
        _co = s;
        gl_dat_lop((CAEAGLLayer *)self.layer);
    }
}
@end
#endif

static void khung_tra(void *k, const void *d, size_t n) {
    (void)d; (void)n;
    pthread_mutex_lock(&gKhMu);
    ((khung_t *)k)->ban = 0;
    pthread_mutex_unlock(&gKhMu);
}

/* anh tro thang vao bo dem cua khung k ; anh bi huy (ke ca khi tao hong) thi khung_tra chay */
static CGImageRef khung_anh(khung_t *k) {
    static CGColorSpaceRef cs;
    if (!cs) cs = CGColorSpaceCreateDeviceRGB();
    CGDataProviderRef dp = CGDataProviderCreateWithData(k, k->px, (size_t)k->w * k->h * 4, khung_tra);
    if (!dp) {
        khung_tra(k, NULL, 0);
        return NULL;
    }
    CGImageRef img = CGImageCreate(k->w, k->h, 8, 32, (size_t)k->w * 4, cs, kCGBitmapByteOrder32Little | kCGImageAlphaNoneSkipFirst, dp, NULL, false, kCGRenderingIntentDefault);
    CGDataProviderRelease(dp);
    return img;
}

static CGImageRef make_image(const uint32_t *px, int w, int h) {
    CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
    CFDataRef data = CFDataCreate(NULL, (const UInt8 *)px, (CFIndex)w * h * 4);
    CGDataProviderRef dp = CGDataProviderCreateWithCFData(data);
    CGImageRef img = CGImageCreate(w, h, 8, 32, w * 4, cs,
                                   kCGBitmapByteOrder32Little | kCGImageAlphaNoneSkipFirst, dp, NULL, false,
                                   kCGRenderingIntentDefault);
    CGDataProviderRelease(dp);
    CFRelease(data);
    CGColorSpaceRelease(cs);
    return img;
}

/* ============================================================ ban phim iPhone -> phim cua game
 * Client da va: phim -1000 = o chu chuyen sang go thang ky tu (khong T9). Ky tu gui bang ma Unicode,
 * xoa = -8, xuong dong = -5 (chon). */
static void key_tap(int code) {
    j2n_post(J2N_KEY_PRESS, code, 0);
    j2n_post(J2N_KEY_RELEASE, code, 0);
}

/* ky tu game nhan duoc (font game: khong co ky tu dieu khien, emoji / cap thay the UTF-16) */
static BOOL ky_tu_game(unichar c) {
    return c >= 32 && !(c >= 0xD800 && c <= 0xDFFF);
}

static void type_text(NSString *text) {
    if (!gStarted || !text.length) return;
    BOOL mode = NO;
    for (NSUInteger i = 0; i < text.length; i++) {
        unichar c = [text characterAtIndex:i];
        if (c == '\n' || c == '\r') {
            key_tap(-5);
            continue;
        }
        if (!ky_tu_game(c)) continue;
        if (!mode) {
            key_tap(-1000);
            mode = YES;
        }
        key_tap((int)c);
    }
}

/* so ky tu cua doan chu da thuc su vao o chu game (de xoa dung bang so lan -8) */
static NSUInteger so_ky_tu_game(NSString *s, NSUInteger tu) {
    NSUInteger n = 0;
    for (NSUInteger i = tu; i < s.length; i++) {
        if (ky_tu_game([s characterAtIndex:i])) n++;
    }
    return n;
}

/* O chu an (UITextField that, khong phai UIKeyInput tron): ban phim iPhone go duoc tieng Viet Telex / VNI (ban phim
 * can doc chu truoc con tro de ghep dau), go nhieu ngon ngu, ban phim mat khau. Moi lan chu trong o doi: so voi chu da
 * gui vao game -> gui so lan xoa (-8) + phan chu moi. Vd Telex "tie" + "e" -> "tiê": xoa 1, go "ê". */
@interface KeyView : UITextField <UITextFieldDelegate>
- (void)datLai;
- (void)kieuMatKhau:(BOOL)mk;
- (void)doiChu;
@end

@implementation KeyView {
    NSString *_daGui;   /* chu cua o nay da gui vao game */
}

- (instancetype)initWithFrame:(CGRect)f {
    if ((self = [super initWithFrame:f])) {
        _daGui = @"";
        self.delegate = self;
        self.autocorrectionType = UITextAutocorrectionTypeNo;
        self.autocapitalizationType = UITextAutocapitalizationTypeNone;
        self.spellCheckingType = UITextSpellCheckingTypeNo;
        self.smartQuotesType = UITextSmartQuotesTypeNo;
        self.smartDashesType = UITextSmartDashesTypeNo;
        self.smartInsertDeleteType = UITextSmartInsertDeleteTypeNo;
        self.keyboardType = UIKeyboardTypeDefault;
        self.returnKeyType = UIReturnKeyDefault;
        self.keyboardAppearance = UIKeyboardAppearanceDark;
        self.textColor = UIColor.clearColor;
        self.tintColor = UIColor.clearColor;
        self.backgroundColor = UIColor.clearColor;
        self.borderStyle = UITextBorderStyleNone;
        [self addTarget:self action:@selector(doiChu) forControlEvents:UIControlEventEditingChanged];
    }
    return self;
}

/* o moi / kieu moi / mo lai ban phim: bat dau lai tu o trong (ban phim khong ghep dau voi chu cua o truoc; o mat khau
 * iPhone tu xoa chu cu khi go tiep - o trong thi khong co gi bi xoa nham trong game) */
- (void)datLai {
    _daGui = @"";
    self.text = @"";
}

- (void)kieuMatKhau:(BOOL)mk {
    if (self.secureTextEntry == mk) return;
    self.secureTextEntry = mk;
    [self datLai];
    if (self.isFirstResponder) [self reloadInputViews];
}

- (BOOL)becomeFirstResponder {
    if (!self.isFirstResponder) [self datLai];
    return [super becomeFirstResponder];
}

- (void)doiChu {
    NSString *t = self.text ?: @"";
    NSString *cu = _daGui ?: @"";
    if ([t isEqualToString:cu]) return;
    NSUInteger p = 0, n = MIN(t.length, cu.length);
    while (p < n && [t characterAtIndex:p] == [cu characterAtIndex:p]) p++;
    /* khong cat giua cap thay the UTF-16 (emoji) */
    if (p > 0 && p < cu.length && CFStringIsSurrogateLowCharacter([cu characterAtIndex:p])) p--;
    _daGui = [t copy];
    if (!gStarted) return;
    NSUInteger xoa = so_ky_tu_game(cu, p);
    for (NSUInteger i = 0; i < xoa; i++) key_tap(-8);
    if (t.length > p) type_text([t substringFromIndex:p]);
    if (t.length > 200 && !self.markedTextRange) [self datLai];  /* chat dai: khong giu mai */
}

- (void)insertText:(NSString *)text {
    [super insertText:text];
    [self doiChu];
}

- (void)deleteBackward {
    if (self.text.length == 0) {
        if (gStarted) key_tap(-8);   /* o an da trong (chu cu tu o truoc / da gui): van xoa trong o game */
        return;
    }
    [super deleteBackward];
    [self doiChu];
}

- (BOOL)textFieldShouldReturn:(UITextField *)tf {
    [self doiChu];
    if (gStarted) key_tap(-5);
    [self datLai];
    /* ban phim bat bang nut Aa (game khong xin): bam Gui / Xong la xong cau chat -> dong ban phim (tester: chat xong ban
     * phim van mo che man hinh). Game dang xin ban phim (o go chu cua game) thi de game tu dong (KbHook) - vd dang nhap
     * xong o tai khoan con sang o mat khau. */
    if (!gGameXinPhim) [self resignFirstResponder];
    else if (!gBanHd) {
        /* do hoa Thuong: game xin ban phim (bam bong chat) ma gui xong khong bao dong. Cho 0,7 giay: game khong xin lai
           (khong phai sang o chu khac nhu tai khoan -> mat khau) thi dong ban phim. */
        NSTimeInterval luc = gXinPhimLuc;
        __weak KeyView *toi = self;
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(0.7 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
            KeyView *k = toi;
            if (k && gXinPhimLuc == luc && k.isFirstResponder) [k resignFirstResponder];
        });
    }
    return NO;
}

/* khong hien menu Chep / Dan, kinh lup... cho o an */
- (BOOL)canPerformAction:(SEL)action withSender:(id)sender { return NO; }
- (CGRect)caretRectForPosition:(UITextPosition *)position { return CGRectZero; }
@end

/* ============================================================ man cai dat (chi co giao dien, giu nut Aa 1 giay) */
@interface SettingsVC : UIViewController
@property (nonatomic, copy) void (^onDone)(void);
@end

@implementation SettingsVC {
    UISegmentedControl *_size;
    UIScrollView *_scroll;
}

- (UILabel *)label:(NSString *)t size:(CGFloat)sz bold:(BOOL)bold {
    UILabel *l = [UILabel new];
    l.text = t;
    l.numberOfLines = 0;
    l.textColor = UIColor.whiteColor;
    l.font = bold ? [UIFont boldSystemFontOfSize:sz] : [UIFont systemFontOfSize:sz];
    return l;
}

- (UIButton *)button:(NSString *)t primary:(BOOL)primary action:(SEL)sel {
    UIButton *b = [UIButton buttonWithType:UIButtonTypeSystem];
    [b setTitle:t forState:UIControlStateNormal];
    b.titleLabel.font = [UIFont boldSystemFontOfSize:18];
    b.layer.cornerRadius = 10;
    b.backgroundColor = primary ? [UIColor colorWithRed:0.16 green:0.55 blue:0.95 alpha:1] : [UIColor colorWithWhite:1 alpha:0.15];
    [b setTitleColor:UIColor.whiteColor forState:UIControlStateNormal];
    [b.heightAnchor constraintEqualToConstant:48].active = YES;
    [b addTarget:self action:sel forControlEvents:UIControlEventTouchUpInside];
    return b;
}

- (void)viewDidLoad {
    [super viewDidLoad];
    self.view.backgroundColor = [UIColor colorWithRed:0.05 green:0.16 blue:0.30 alpha:0.97];
    _scroll = [UIScrollView new];
    _scroll.translatesAutoresizingMaskIntoConstraints = NO;
    [self.view addSubview:_scroll];
    UIStackView *st = [UIStackView new];
    st.axis = UILayoutConstraintAxisVertical;
    st.spacing = 12;
    st.translatesAutoresizingMaskIntoConstraints = NO;
    [_scroll addSubview:st];
    UILayoutGuide *g = self.view.safeAreaLayoutGuide;
    [NSLayoutConstraint activateConstraints:@[
        [_scroll.topAnchor constraintEqualToAnchor:g.topAnchor],
        [_scroll.bottomAnchor constraintEqualToAnchor:g.bottomAnchor],
        [_scroll.leadingAnchor constraintEqualToAnchor:g.leadingAnchor],
        [_scroll.trailingAnchor constraintEqualToAnchor:g.trailingAnchor],
        [st.topAnchor constraintEqualToAnchor:_scroll.contentLayoutGuide.topAnchor constant:24],
        [st.bottomAnchor constraintEqualToAnchor:_scroll.contentLayoutGuide.bottomAnchor constant:-24],
        [st.leadingAnchor constraintEqualToAnchor:_scroll.frameLayoutGuide.leadingAnchor constant:22],
        [st.trailingAnchor constraintEqualToAnchor:_scroll.frameLayoutGuide.trailingAnchor constant:-22],
    ]];

    [st addArrangedSubview:[self label:@"Avatar 250" size:26 bold:YES]];
    [st addArrangedSubview:[self label:@"Cỡ giao diện" size:15 bold:YES]];
    _size = [[UISegmentedControl alloc] initWithItems:@[SIZE_NAMES[0], SIZE_NAMES[1], SIZE_NAMES[2]]];
    int vw = savedWidth();
    _size.selectedSegmentIndex = vw == 320 ? 1 : vw == 360 ? 2 : 0;
    [_size setTitleTextAttributes:@{NSForegroundColorAttributeName: UIColor.whiteColor} forState:UIControlStateNormal];
    [_size setTitleTextAttributes:@{NSForegroundColorAttributeName: UIColor.blackColor} forState:UIControlStateSelected];
    [st addArrangedSubview:_size];
    [st setCustomSpacing:22 afterView:_size];
    [st addArrangedSubview:[self button:@"Lưu" primary:YES action:@selector(pressSave)]];
    [st addArrangedSubview:[self button:@"Đóng" primary:NO action:@selector(pressCancel)]];
    [st addArrangedSubview:[self button:@"Thoát game" primary:NO action:@selector(pressQuit)]];
}

- (UIStatusBarStyle)preferredStatusBarStyle { return UIStatusBarStyleLightContent; }

- (void)pressSave {
    NSInteger sel = _size.selectedSegmentIndex;
    int nvw = SIZES[sel >= 0 && sel < 3 ? sel : 0];
    BOOL sizeChanged = nvw != savedWidth();
    if (sizeChanged || [prefs() boolForKey:@"vwSet"]) {
        [prefs() setInteger:nvw forKey:@"vw"];
        [prefs() setBool:YES forKey:@"vwSet"]; /* nguoi choi tu chon co giao dien */
    }
    void (^done)(void) = self.onDone;
    UIViewController *parent = self.presentingViewController;
    [self dismissViewControllerAnimated:YES completion:^{
        if (sizeChanged && parent) {
            UIAlertController *a = [UIAlertController alertControllerWithTitle:nil
                message:@"Mở lại app để đổi cỡ giao diện" preferredStyle:UIAlertControllerStyleAlert];
            [a addAction:[UIAlertAction actionWithTitle:@"OK" style:UIAlertActionStyleDefault handler:nil]];
            [parent presentViewController:a animated:YES completion:nil];
        }
        if (done) done();
    }];
}

- (void)pressCancel {
    void (^done)(void) = self.onDone;
    [self dismissViewControllerAnimated:YES completion:^{
        if (done) done();
    }];
}

- (void)pressQuit {
    exit(0);
}
@end

/* ============================================================ view controller game */
static CGFloat screen_scale(void) {
    CGFloat sc = UIScreen.mainScreen.nativeScale;
    return sc > 0 ? sc : UIScreen.mainScreen.scale;
}

static void ios_kb_hook(int show, int area);

@interface GameVC : UIViewController
@property (nonatomic, readonly) KeyView *keyView;
- (void)showTextBox:(NSString *)title text:(NSString *)text max:(int)max cons:(int)cons;
- (void)showSettings;
- (void)gameKeyboard:(int)show area:(int)area;
#ifdef J2N_GL
- (void)batGl:(BOOL)bat;
- (void)xoay;
#endif
@end

@implementation GameVC {
    ScreenView *_screen;
    KeyView *_keys;
    UIButton *_aa;
    CADisplayLink *_link;
    CGFloat _kbTop;          /* mep tren ban phim (toa do view), 0 = khong co ban phim */
    int _px;                 /* > 0: moi diem game = _px x _px diem anh that (net, khong rung khi cuon) */
    int _gameKbArea;         /* > 0: game o o go chu, day vung game (diem anh Canvas) dat ngay tren ban phim */
    BOOL _settingsShown;
    int _shownW;
    BOOL _aaAn;              /* ban 26: game bao khong co o chu nao tren man -> an nut "Aa" */
#ifdef J2N_GL
    GlView *_gl;
#endif
}

#ifdef J2N_GL
- (void)batGl:(BOOL)bat {
    if (bat && !_gl) {
        _gl = [[GlView alloc] initWithFrame:_screen.bounds];
        [_screen addSubview:_gl];
        _screen.layer.contents = nil;            /* luc dong canh 3D khong loe lai hinh nap cu nam duoi */
        [_gl setNeedsLayout];
    } else if (!bat && _gl) {
        [_gl removeFromSuperview];
        _gl = nil;
        gl_dat_lop(nil);
    }
}
#endif

- (KeyView *)keyView { return _keys; }
- (BOOL)prefersStatusBarHidden { return YES; }
/* man ngang: de vach Home hien mo. Cho an han thi iOS bo luon viec "vuot 2 lan moi thoat" o duoi: day can chay sat mep duoi la vang khoi tran */
- (BOOL)prefersHomeIndicatorAutoHidden { return !(gBanNgang || gXoay); }
- (UIInterfaceOrientationMask)supportedInterfaceOrientations {
    return gBanNgang || gXoay ? UIInterfaceOrientationMaskLandscape : UIInterfaceOrientationMaskPortrait;
}
/* ban 69: ca hai mep ben (man ngang: ngon cai dat can tron sat mep trai), cham o mep khong bi may giu lai cho cu chi he thong */
- (UIRectEdge)preferredScreenEdgesDeferringSystemGestures { return UIRectEdgeBottom | UIRectEdgeLeft | UIRectEdgeRight; }

- (void)viewDidLoad {
    [super viewDidLoad];
    self.view.backgroundColor = UIColor.blackColor;
    _screen = [[ScreenView alloc] initWithFrame:CGRectZero];
    [self.view addSubview:_screen];
    _keys = [[KeyView alloc] initWithFrame:CGRectMake(0, 0, 1, 1)];
    _keys.alpha = 0.01;
    [self.view addSubview:_keys];
    _aa = [UIButton buttonWithType:UIButtonTypeCustom];
    [_aa setTitle:@"Aa" forState:UIControlStateNormal];
    _aa.titleLabel.font = [UIFont boldSystemFontOfSize:15];
    [_aa setTitleColor:[UIColor colorWithWhite:1 alpha:0.9] forState:UIControlStateNormal];
    _aa.backgroundColor = [UIColor colorWithWhite:0 alpha:0.42];
    _aa.layer.cornerRadius = 9;
    _aa.layer.borderWidth = 1;
    _aa.layer.borderColor = [UIColor colorWithWhite:1 alpha:0.35].CGColor;
    [_aa addTarget:self action:@selector(toggleKeyboard) forControlEvents:UIControlEventTouchUpInside];
    UILongPressGestureRecognizer *lp = [[UILongPressGestureRecognizer alloc] initWithTarget:self action:@selector(aaHold:)];
    lp.minimumPressDuration = 1.0;
    [_aa addGestureRecognizer:lp];
    _aa.hidden = YES;
    [self.view addSubview:_aa];
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(kbChange:)
                                               name:UIKeyboardWillChangeFrameNotification object:nil];
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(kbHide:)
                                               name:UIKeyboardWillHideNotification object:nil];
    _link = [CADisplayLink displayLinkWithTarget:self selector:@selector(tick)];
    if (@available(iOS 15.0, *)) {
        _link.preferredFrameRateRange = CAFrameRateRangeMake(30, 60, 60);
    }
    [_link addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
}

- (void)viewDidAppear:(BOOL)animated {
    [super viewDidAppear:animated];
#if defined(J2N_GL) && TARGET_OS_SIMULATOR
    /* may ao cua CI: "-ct3d thu-muc" = chi tu kiem thu canh 3D (g3tt.c), khong vao game */
    NSArray<NSString *> *ts = NSProcessInfo.processInfo.arguments;
    NSUInteger ci = [ts indexOfObject:@"-ct3d"];
    if (ci != NSNotFound && ci + 1 < ts.count) {
        extern void j2n_g3_tuthu(const char *dir);
        extern void tr_tu_thu(const char *dir);
        _screen.frame = self.view.bounds;
        strlcpy(gDataDirC, ts[ci + 1].fileSystemRepresentation, sizeof gDataDirC);
        dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
            tr_tu_thu(gDataDirC);
            j2n_g3_tuthu(gDataDirC);
        });
        return;
    }
#endif
    if (gStarted || _settingsShown) return;
    gEncOk = gEncOk || loadBundledEnc();
    if (gEncOk || savedServer().length) {
        /* may chu dien san trong app: vao thang game (khong co man nhap dia chi) */
        [self startGame];
    } else {
        [self showNoServer];
    }
}

/* ban app chua gan may chu (chua qua DoiMayChu / trang cai dat VPS): bao tai app tu trang web, khong co o nhap IP */
- (void)showNoServer {
    _settingsShown = YES;
    UIAlertController *a = [UIAlertController alertControllerWithTitle:@"Avatar 250"
        message:@"Bản app này chưa được gắn máy chủ.\nHãy tải app ở trang web của máy chủ rồi cài lại."
        preferredStyle:UIAlertControllerStyleAlert];
    [a addAction:[UIAlertAction actionWithTitle:@"Thoát" style:UIAlertActionStyleDefault handler:^(UIAlertAction *x) { exit(0); }]];
    [self presentViewController:a animated:YES completion:nil];
    plat_log("[app] chua gan may chu");
}

- (void)showSettings {
    if (_settingsShown) return;
    _settingsShown = YES;
    [_keys resignFirstResponder];
    SettingsVC *s = [SettingsVC new];
    s.modalPresentationStyle = UIModalPresentationOverFullScreen;
    s.modalTransitionStyle = UIModalTransitionStyleCrossDissolve;
    __weak GameVC *ws = self;
    s.onDone = ^{
        GameVC *me = ws;
        if (me) me->_settingsShown = NO;
    };
    [self presentViewController:s animated:YES completion:nil];
}

/* Canvas: rong theo cai dat, cao theo ti le vung an toan (giong ban Android) */
- (void)startGame {
    if (gStarted) return;
    UIEdgeInsets in = self.view.safeAreaInsets;
    CGSize s = self.view.bounds.size;
    CGFloat sw = MAX(1, s.width - in.left - in.right), sh = MAX(1, s.height - in.top - in.bottom);
    if (gBanHd) {
        if (gBanNgang) [self startGameHd:s.width cao:s.height];     /* ban ngang: tran ca man hinh (ke ca vung tai tho / thanh Home) */
        else [self startGameHd:sw cao:sh];                           /* ban doc net cao: trong vung an toan (duoi tai tho, tren thanh Home) */
        return;
    }
    int h;
    if ([prefs() boolForKey:@"vwSet"]) {
        gW = savedWidth();
        h = (int)lround(gW * sh / sw);
        _px = 0;
    } else {
        /* moi diem anh game = n x n diem anh that (n nguyen): net deu, khong nhoe / rung khi cuon ban do */
        CGFloat sc = screen_scale();
        int pw = (int)floor(sw * sc), ph = (int)floor(sh * sc);
        int n = MAX(2, pw / 220);
        gW = pw / n;
        h = ph / n;
        _px = n;
    }
    h = MAX(gW * 4 / 3, MIN(gW * 12 / 5, h));
    gH = h - (h % 2);
    j2n_set_keyboard_hook(ios_kb_hook);
    if (!gEncOk) j2n_set_server(savedServer().UTF8String);
    j2n_set_hd(HD_CANVAS, 2);
    plat_log([[NSString stringWithFormat:@"[app] vao game: man %dx%d (vung an toan %.0fx%.0f diem)",
               gW, gH, sw, sh] UTF8String]);
    lm_khoi_dong();
    gStarted = YES;
    j2n_cap_nhat(1);            /* ban 91: app tu cap nhat tu may chu */
    j2n_start(MIDLET, gW, gH);
    log_roots("khoi dong");
    _aa.hidden = NO;
    [self.view setNeedsLayout];
    if (gAutotest) autotest();
}

/* khung logic man ngang cua man pw x ph diem anh: cao 270, rong toi da 544 thi cao giam theo (khong duoi 240) */
static void co_ngang(int pw, int ph, int *rong, int *cao) {
    int vh = 270, vw = (int)floor(270.0 * pw / MAX(1, ph));
    if (vw > 544) {
        vh = MAX(240, (int)lround(544.0 * ph / pw));
        vh -= vh % 2;
        vw = (int)floor((double)vh * pw / ph);
    }
    *rong = vw - vw % 2;
    *cao = vh;
}

/* ban 75: man da xoay ngang (hoac le an toan vua doi): doi khung logic sang co man ngang nhu ban "Avatar 250 HD" */
- (void)doiNgang {
    CGSize s = self.view.bounds.size;
    if (!gXoay || !gStarted || s.width <= s.height) return;
    CGFloat sc = screen_scale();
    int vw, vh;
    co_ngang((int)floor(s.width * sc), (int)floor(s.height * sc), &vw, &vh);
    UIEdgeInsets in = self.view.safeAreaInsets;
    int l = (int)lround(in.left * vw / MAX(1, s.width)), r = (int)lround(in.right * vw / MAX(1, s.width)), b = (int)lround(in.bottom * vh / MAX(1, s.height));
    int le[5] = {l, r, b, l > 0 ? l * 55 / 100 + 2 : 0, r > 0 ? r * 55 / 100 + 2 : 0};
    pthread_mutex_lock(&xoay_mu);
    if (gXoay && (!gDaNgang || gW != vw || gH != vh || memcmp(le, gLe, sizeof le))) {
        memcpy(gLe, le, sizeof le);
        j2n_set_hd_inset(le[0], le[1], le[2], le[3], le[4]);
        if (!gDaNgang || gW != vw || gH != vh) {
            gDaNgang = 1;
            gW = vw;
            gH = vh;
            j2n_dat_co(vw, vh);
        }
        plat_log([[NSString stringWithFormat:@"[app] xoay ngang: man %dx%d, le %d %d %d", vw, vh, l, r, b] UTF8String]);
    }
    pthread_mutex_unlock(&xoay_mu);
}

/* xin he thong xoay man theo gXoay (goi o luong giao dien) */
- (void)xoay {
    [_keys resignFirstResponder];
    [self setNeedsUpdateOfHomeIndicatorAutoHidden];
    BOOL ngang = gXoay != 0;
#if __IPHONE_OS_VERSION_MAX_ALLOWED >= 160000
    if (@available(iOS 16.0, *)) {
        [self setNeedsUpdateOfSupportedInterfaceOrientations];
        UIWindowScene *sc = self.view.window.windowScene;
        UIWindowSceneGeometryPreferencesIOS *p = [[UIWindowSceneGeometryPreferencesIOS alloc]
            initWithInterfaceOrientations:ngang ? UIInterfaceOrientationMaskLandscape : UIInterfaceOrientationMaskPortrait];
        [sc requestGeometryUpdateWithPreferences:p errorHandler:^(NSError *e) {
            plat_log([[NSString stringWithFormat:@"[app] he thong khong xoay man: %@", e.localizedDescription] UTF8String]);
        }];
        [self.view setNeedsLayout];
        return;
    }
#endif
    [UIDevice.currentDevice setValue:@(ngang ? UIInterfaceOrientationLandscapeRight : UIInterfaceOrientationPortrait) forKey:@"orientation"];
    [UIViewController attemptRotationToDeviceOrientation];
    [self.view setNeedsLayout];
}

/* Ban HD: Canvas ngang TRAN CA MAN HINH (sw x sh = ca view, khong tru vung an toan). Kich thuoc logic: cao 270, rong theo
   ti le man; man dai (rong > 544) thi rong toi da 544 - ban do thanh pho rong 544 phai kin man - va cao giam theo (khong duoi
   240). Khung ve net K lan (2..4) roi he thong keo ra vua khit man hinh (loc tuyen tinh). Le an toan (tai tho, goc bo tron,
   thanh Home) doi ra diem logic va bao cho game de nut / phim mem tranh ra. Man chua xoay ngang xong (rong < cao) thi doi
   them toi da ~1,5 giay roi moi chay. */
- (void)startGameHd:(CGFloat)sw cao:(CGFloat)sh {
    static int doi = 0;
    if (gBanNgang && sw < sh && doi < 5) {
        doi++;
        __weak GameVC *ws = self;
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(0.3 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
            GameVC *me = ws;
            if (me && !gStarted) [me startGame];
        });
        return;
    }
    CGFloat sc = screen_scale();
    int pw = (int)floor(sw * sc), ph = (int)floor(sh * sc);
    if (pw < 1) pw = 1;
    if (ph < 1) ph = 1;
    int vw, vh;
    if (pw >= ph) {
        co_ngang(pw, ph, &vw, &vh);
    } else {
        /* khong xoay ngang duoc: giu ti le man doc */
        vw = 270;
        vh = (int)floor(270.0 * ph / pw);
        vh = MIN(vh, 648);
        vh -= vh % 2;
    }
    gW = vw;
    gH = vh;
    _px = 0;
    /* ban 74: truoc toi da x4 roi he thong keo dan 1,17 - 1,5 lan (iPhone 12 tro len, iPad) -> mo ca man. Nay ve toi x5 (x6 cho man rat net,
       may tu 5,5 GB RAM) cho khop diem anh that; may ve khong kip thi Ui.java tu ha ve x4 */
    {
        int km = NSProcessInfo.processInfo.physicalMemory > 5500000000ULL ? 6 : NSProcessInfo.processInfo.physicalMemory > 2500000000ULL ? 5 : 4;
        double tl = (double)MIN(pw, ph) / MIN(vw, vh);
        gHdK = MAX(2, (int)ceil(tl - 0.15));
        if (gHdK > 4) gHdK = MIN(km, MAX(4, (int)ceil(tl - 0.30)));
    }
    if (!gBanNgang) {
        j2n_set_hd_inset(0, 0, 0, 0, 0);        /* ban doc: khung game da nam trong vung an toan */
    } else {
        UIEdgeInsets in = self.view.safeAreaInsets;
        int l = (int)lround(in.left * vw / MAX(1, sw)), r = (int)lround(in.right * vw / MAX(1, sw));
        int b = (int)lround(in.bottom * vh / MAX(1, sh));
        /* tai tho / dao dong nam GIUA canh man hinh: vat o goc chi can tranh goc bo tron (~55% le) */
        j2n_set_hd_inset(l, r, b, l > 0 ? l * 55 / 100 + 2 : 0, r > 0 ? r * 55 / 100 + 2 : 0);
        plat_log([[NSString stringWithFormat:@"[app] le an toan: trai %d phai %d duoi %d (diem game)", l, r, b] UTF8String]);
    }
    j2n_set_keyboard_hook(ios_kb_hook);
    if (!gEncOk) j2n_set_server(savedServer().UTF8String);
    j2n_set_hd(HD_CANVAS, 2);
    j2n_set_hd_k(gHdK);
    j2n_set_hd_anh(1);
    {
        /* han muc bo nho kho anh net cao theo RAM may: 1/13 RAM, 96..448 MB (ban 72: canh 5S 16 khung) */
        long long mb = (long long)(NSProcessInfo.processInfo.physicalMemory / (gHdK > 4 ? 10 : 13) / (1024 * 1024));      /* ban 74: net x5 thi hinh to hon 1,5 lan */
        j2n_set_hd_budget((int)MAX(96, MIN(gHdK > 4 ? 640 : 448, mb)));
    }
    plat_log([[NSString stringWithFormat:@"[app] vao game HD: man %dx%d net x%d (tran man %.0fx%.0f diem)",
               gW, gH, gHdK, sw, sh] UTF8String]);
    lm_khoi_dong();
    gStarted = YES;
    j2n_cap_nhat(1);            /* ban 91: app tu cap nhat tu may chu */
    j2n_start(MIDLET, gW, gH);
    log_roots("khoi dong");
    _aa.hidden = YES;       /* ban HD khong co nut "Aa": cham bong chat / o nhap la ban phim tu hien */
    [self.view setNeedsLayout];
    if (gAutotest) autotest();
}

- (void)viewDidLayoutSubviews {
    [super viewDidLayoutSubviews];
    [self layoutScreen];
}

/* xoay ngang: le tai tho co the toi sau co man */
- (void)viewSafeAreaInsetsDidChange {
    [super viewSafeAreaInsetsDidChange];
    if (gXoay) [self.view setNeedsLayout];
}

/* khung game vua phan con thay (ban phim bat thi thu nho lai, khong bi che) */
- (void)layoutScreen {
    UIEdgeInsets in = self.view.safeAreaInsets;
    CGSize s = self.view.bounds.size;
    [self doiNgang];
    if ((gBanHd || gDaNgang) && gStarted && gW > 0 && gH > 0) {
        /* Ban HD: khung game tran ca man hinh. Game xin ban phim (o chat): day ca khung len de day vung game nam ngay tren
           ban phim (o chat + phim mem van to ro); ban phim do hop nhap khac: thu khung vua phan con thay */
        CGRect f = CGRectMake(0, 0, s.width, s.height);
        if (!gBanNgang && !(gDaNgang && s.width > s.height)) {
            /* ban doc net cao: khung game trong vung an toan, giu dung ti le khung logic */
            CGFloat aw0 = MAX(1, s.width - in.left - in.right), ah0 = MAX(1, s.height - in.top - in.bottom);
            CGFloat k0 = MIN(aw0 / gW, ah0 / gH);
            CGFloat dw0 = round(gW * k0), dh0 = round(gH * k0);
            f = CGRectMake(in.left + round((aw0 - dw0) / 2), in.top + round((ah0 - dh0) / 2), dw0, dh0);
        }
        if (_kbTop > 0 && _kbTop < s.height) {
            if (_gameKbArea > 0) {
                CGFloat y = _kbTop - f.size.height * MIN(_gameKbArea, gH) / gH;
                f.origin.y = MIN(f.origin.y, floor(y));
            } else {
                CGFloat cao = MAX(1, _kbTop - f.origin.y);
                CGFloat k = MIN(f.size.width / gW, cao / gH);
                CGFloat dw = round(gW * k), dh = round(gH * k);
                f = CGRectMake(round((s.width - dw) / 2), f.origin.y + round((cao - dh) / 2), dw, dh);
            }
        }
        _screen.frame = f;
        _aa.hidden = YES;
        return;
    }
    CGFloat top = in.top, bottom = s.height - in.bottom;
    CGFloat fullH = MAX(1, bottom - top);
    if (_kbTop > 0 && _kbTop < bottom) bottom = _kbTop;
    CGFloat availW = s.width - in.left - in.right, availH = MAX(1, bottom - top);
    CGFloat sc = screen_scale();
    if (_px > 0 && gW > 0 && gH > 0 && (_kbTop <= 0 || _gameKbArea > 0)) {
        /* dung n x n diem anh that moi diem game, goc khung dat dung ranh diem anh */
        CGFloat dw = gW * _px / sc, dh = gH * _px / sc;
        CGFloat x = in.left + floor((availW - dw) / 2 * sc) / sc;
        CGFloat y = top + floor((fullH - dh) / 2 * sc) / sc;
        if (_kbTop > 0 && _gameKbArea > 0) {
            /* o chat ngay tren ban phim: day khung game len (vung duoi cua game nam sau ban phim) */
            y = MIN(y, floor((_kbTop - _gameKbArea * _px / sc) * sc) / sc);
        }
        _screen.frame = CGRectMake(x, y, dw, dh);
    } else {
        CGFloat k = MIN(availW / gW, availH / gH);
        CGFloat dw = round(gW * k), dh = round(gH * k);
        _screen.frame = CGRectMake(in.left + round((availW - dw) / 2), top + round((availH - dh) / 2), dw, dh);
    }
    CGFloat aw = 38, ah = 34;
    CGFloat ay = in.top + (s.height - in.top - in.bottom) * 0.42;
    if (_kbTop > 0) ay = MIN(ay, _kbTop - ah - 8);
    _aa.frame = CGRectMake(s.width - in.right - aw - 3, ay, aw, ah);
    _aa.hidden = _aaAn || !gStarted;
}

- (void)kbChange:(NSNotification *)n {
    CGRect r = [n.userInfo[UIKeyboardFrameEndUserInfoKey] CGRectValue];
    CGRect v = [self.view convertRect:r fromCoordinateSpace:UIScreen.mainScreen.coordinateSpace];
    CGFloat top = v.origin.y;
    _kbTop = (top < self.view.bounds.size.height - 1 && v.size.height > 1) ? top : 0;
    double dur = [n.userInfo[UIKeyboardAnimationDurationUserInfoKey] doubleValue];
    [UIView animateWithDuration:dur animations:^{
        [self layoutScreen];
    }];
}

- (void)kbHide:(NSNotification *)n {
    _kbTop = 0;
    double dur = [n.userInfo[UIKeyboardAnimationDurationUserInfoKey] doubleValue];
    [UIView animateWithDuration:dur animations:^{
        [self layoutScreen];
    }];
}

/* game vao / ra o go chu (KbHook): bat / tat ban phim iPhone, dat o chat ngay tren ban phim */
- (void)gameKeyboard:(int)show area:(int)area {
    if (!gStarted) return;
    if (show >= 10) {
        /* ban 26 (quan tri: "Xoa cai nay luon" - nut Aa tren man choi): 10 = an nut "Aa" (man khong co o chu / khong o che do
           go chu), 11 = hien lai. Ban HD von khong co nut nay. */
        _aaAn = (show == 10);
        if (!gBanHd) _aa.hidden = _aaAn;        /* may ve net cao (ban HD / ban doc net cao) von khong co nut Aa */
        return;
    }
    _gameKbArea = show ? MAX(1, area) : 0;
    gGameXinPhim = show ? 1 : 0;
    if (show) {
        gXinPhimLuc = [NSDate timeIntervalSinceReferenceDate];
        /* KbHook: 1 o chu thuong, 2 o mat khau; goi lai khi doi o -> o an bat dau lai tu dau */
        [_keys kieuMatKhau:(show == 2)];
        [_keys datLai];
        if (!_keys.isFirstResponder) [_keys becomeFirstResponder];
    } else if (_keys.isFirstResponder) {
        [_keys resignFirstResponder];
    }
    [UIView animateWithDuration:0.2 animations:^{
        [self layoutScreen];
    }];
}

- (void)toggleKeyboard {
    if (!gStarted) return;
    if (_keys.isFirstResponder) [_keys resignFirstResponder];
    else [_keys becomeFirstResponder];
}

- (void)aaHold:(UILongPressGestureRecognizer *)g {
    if (g.state == UIGestureRecognizerStateBegan) [self showSettings];
}

- (void)tick {
    j2n_vsync((int64_t)(_link.timestamp * 1e9));
    int f = gFrameNo;
    if (f == gShownNo) return;
    pthread_mutex_lock(&gKhMu);
    int i = gKhMoi;
    gKhMoi = -1;
    pthread_mutex_unlock(&gKhMu);
    if (i < 0) return;
    gShownNo = f;
    int w = gKh[i].w;
    CGImageRef img = khung_anh(&gKh[i]);
    if (!img) return;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    if (w != _shownW) {
        /* man thuong (anh diem anh) phong to sac net; man phong to (ban ban ca) phong min */
        _shownW = w;
        _screen.layer.magnificationFilter = w > gW ? kCAFilterLinear : kCAFilterNearest;
    }
    _screen.layer.contents = (__bridge id)img;
    [CATransaction commit];
    CGImageRelease(img);
}

- (void)showTextBox:(NSString *)title text:(NSString *)text max:(int)max cons:(int)cons {
    [_keys resignFirstResponder];
    UIAlertController *a = [UIAlertController alertControllerWithTitle:(title.length ? title : @"Nhập")
                                                               message:nil
                                                        preferredStyle:UIAlertControllerStyleAlert];
    [a addTextFieldWithConfigurationHandler:^(UITextField *tf) {
        tf.text = text;
        int c = cons & 0xFFFF;
        if (c == 2) tf.keyboardType = UIKeyboardTypeNumberPad;
        else if (c == 5) tf.keyboardType = UIKeyboardTypeDecimalPad;
        else if (c == 3) tf.keyboardType = UIKeyboardTypePhonePad;
        else if (c == 1) tf.keyboardType = UIKeyboardTypeEmailAddress;
        else if (c == 4) tf.keyboardType = UIKeyboardTypeURL;
        tf.secureTextEntry = (cons & 0x10000) != 0;
        tf.autocorrectionType = UITextAutocorrectionTypeNo;
        tf.autocapitalizationType = UITextAutocapitalizationTypeNone;
        tf.clearButtonMode = UITextFieldViewModeWhileEditing;
    }];
    __weak UIAlertController *wa = a;
    [a addAction:[UIAlertAction actionWithTitle:@"Hủy" style:UIAlertActionStyleCancel handler:^(UIAlertAction *x) {
        j2n_text_done(0, NULL);
    }]];
    [a addAction:[UIAlertAction actionWithTitle:@"OK" style:UIAlertActionStyleDefault handler:^(UIAlertAction *x) {
        NSString *s = wa.textFields.firstObject.text ?: @"";
        if ((int)s.length > max && max > 0) s = [s substringToIndex:max];
        j2n_text_done(1, s.UTF8String);
    }]];
    plat_log([[NSString stringWithFormat:@"[app] hop nhap chu (kieu %d, toi da %d)", cons, max] UTF8String]);
    UIViewController *top = self;
    while (top.presentedViewController) top = top.presentedViewController;
    [top presentViewController:a animated:YES completion:nil];
}
@end

#ifdef J2N_GL
/* Chien Truong Sinh Ton mo (1) / dong (0) o app man DOC. Tra ve man doc: khung logic doi ngay o day de man game ve dung co, man xoay sau */
int plat_xoay(int ngang) {
    if (gBanNgang || !gStarted) return 0;
    int doi = 0;
    pthread_mutex_lock(&xoay_mu);
    if (ngang && !gXoay) {
        gXoay = doi = 1;
        gDaNgang = 0;
        gW0 = gW;
        gH0 = gH;
    } else if (!ngang && gXoay) {
        gXoay = 0;
        doi = 1;
        if (gDaNgang) {
            gDaNgang = 0;
            gW = gW0;
            gH = gH0;
            j2n_set_hd_inset(0, 0, 0, 0, 0);
            j2n_dat_co(gW0, gH0);
        }
    }
    pthread_mutex_unlock(&xoay_mu);
    if (doi) dispatch_async(dispatch_get_main_queue(), ^{
        [gVC xoay];
    });
    return 1;
}

int plat_gl_co(void) {
    static int co = -1;
    if (co < 0) {
        @autoreleasepool {
            EAGLContext *c = [[EAGLContext alloc] initWithAPI:kEAGLRenderingAPIOpenGLES3];
            co = c != nil;
        }
    }
    return co;
}

static void gl_bo_khung(void) {
    if (gl_fb) glDeleteFramebuffers(1, &gl_fb);
    if (gl_rb) glDeleteRenderbuffers(1, &gl_rb);
    gl_fb = gl_rb = 0;
}

int plat_gl_bat(int bat) {
    @autoreleasepool {
        if (!bat) {
            pthread_mutex_lock(&gl_mu);
            if (gl_c) {
                if (!gl_nen) {
                    [EAGLContext setCurrentContext:gl_c];
                    gl_bo_khung();
                }
                gl_fb = gl_rb = 0;
                [EAGLContext setCurrentContext:nil];
            }
            gl_c = nil;
            gl_lop = nil;
            pthread_mutex_unlock(&gl_mu);
            if (gl_xin) dispatch_async(dispatch_get_main_queue(), ^{
                [gVC batGl:NO];
            });
            gl_xin = 0;
            return 1;
        }
        if (!gl_xin) {
            gl_xin = 1;
            dispatch_async(dispatch_get_main_queue(), ^{
                [gVC batGl:YES];
            });
        }
        pthread_mutex_lock(&gl_mu);
        int co = gl_lop != nil;
        if (co && !gl_c) {
            gl_c = [[EAGLContext alloc] initWithAPI:kEAGLRenderingAPIOpenGLES3];
            if (!gl_c) co = -1;
        }
        pthread_mutex_unlock(&gl_mu);
        return co;
    }
}

int plat_gl_lay(int *w, int *h, unsigned *dich) {
    pthread_mutex_lock(&gl_mu);
    if (!gl_c || !gl_lop || gl_nen) {
        pthread_mutex_unlock(&gl_mu);
        return 0;
    }
    @autoreleasepool {
        if ([EAGLContext currentContext] != gl_c) [EAGLContext setCurrentContext:gl_c];
        if (!gl_fb || gl_co_doi != gl_doi) {
            gl_bo_khung();
            glGenFramebuffers(1, &gl_fb);
            glGenRenderbuffers(1, &gl_rb);
            glBindRenderbuffer(GL_RENDERBUFFER, gl_rb);
            [gl_c renderbufferStorage:GL_RENDERBUFFER fromDrawable:gl_lop];
            glGetRenderbufferParameteriv(GL_RENDERBUFFER, GL_RENDERBUFFER_WIDTH, &gl_w);
            glGetRenderbufferParameteriv(GL_RENDERBUFFER, GL_RENDERBUFFER_HEIGHT, &gl_h);
            glBindFramebuffer(GL_FRAMEBUFFER, gl_fb);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, gl_rb);
            gl_co_doi = gl_doi;
        }
    }
    if (gl_w < 8 || gl_h < 8) {
        gl_co_doi = gl_doi - 1;
        pthread_mutex_unlock(&gl_mu);
        return 0;
    }
    *w = gl_w;
    *h = gl_h;
    *dich = gl_fb;
    return 1;
}

void plat_gl_nha(void) { pthread_mutex_unlock(&gl_mu); }

void plat_gl_xong(void) {
    @autoreleasepool {
        glBindRenderbuffer(GL_RENDERBUFFER, gl_rb);
        [gl_c presentRenderbuffer:GL_RENDERBUFFER];
    }
    pthread_mutex_unlock(&gl_mu);
}
#endif

/* luong game (KbHook trong client) -> luong giao dien */
static void ios_kb_hook(int show, int area) {
    dispatch_async(dispatch_get_main_queue(), ^{
        [gVC gameKeyboard:show area:area];
    });
}

/* ============================================================ nen tang */
void plat_present(const uint32_t *fb, int w, int h) {
    size_t n = (size_t)w * (size_t)h;
    khung_t *k = NULL;
    pthread_mutex_lock(&gKhMu);
    for (int i = 0; i < KH_SO && !k; i++) if (!gKh[i].ban) k = &gKh[i];
    if (!k && gKhMoi >= 0) {                    /* he thong con giu het: de len khung chua kip hien */
        k = &gKh[gKhMoi];
        gKhMoi = -1;
    }
    if (k) k->ban = 1;
    pthread_mutex_unlock(&gKhMu);
    if (!k) return;
    if (!k->px || n > k->cap) {
        free(k->px);
        k->px = NULL;
        void *m = NULL;
        if (posix_memalign(&m, 16384, (n * 4 + 16383) & ~(size_t)16383) == 0) k->px = (uint32_t *)m;
        k->cap = k->px ? n : 0;
    }
    if (k->px) {
        gfx_chep_lon(k->px, fb, n);
        k->w = w;
        k->h = h;
    }
    pthread_mutex_lock(&gKhMu);
    if (k->px) {
        if (gKhMoi >= 0) gKh[gKhMoi].ban = 0;   /* khung truoc chua kip hien: bo */
        gKhMoi = (int)(k - gKh);
    } else {
        k->ban = 0;
    }
    pthread_mutex_unlock(&gKhMu);
    __atomic_add_fetch(&gFrameNo, 1, __ATOMIC_RELEASE);
}

void plat_show_textbox(const char *title, const char *text, int max, int cons) {
    @autoreleasepool {
    NSString *t = [NSString stringWithUTF8String:title ?: ""] ?: @"";
    NSString *x = [NSString stringWithUTF8String:text ?: ""] ?: @"";
    dispatch_async(dispatch_get_main_queue(), ^{
        GameVC *vc = gVC;
        if (vc) [vc showTextBox:t text:x max:max cons:cons];
        else j2n_text_done(0, NULL);
    });
    }
}

int plat_open_url(const char *url) {
    @autoreleasepool {
    NSString *s = [NSString stringWithUTF8String:url ?: ""];
    NSURL *u = [NSURL URLWithString:s];
    if (!u) return 0;
    dispatch_async(dispatch_get_main_queue(), ^{
        [UIApplication.sharedApplication openURL:u options:@{} completionHandler:nil];
    });
    return 1;
    }
}

int plat_sms(const char *number, const char *text) {
    @autoreleasepool {
    NSString *n = [NSString stringWithUTF8String:number ?: ""];
    NSString *b = [[NSString stringWithUTF8String:text ?: ""] stringByAddingPercentEncodingWithAllowedCharacters:NSCharacterSet.URLQueryAllowedCharacterSet];
    NSString *u = [NSString stringWithFormat:@"sms:%@&body=%@", n, b ?: @""];
    return plat_open_url(u.UTF8String);
    }
}

/* rung goi dich vu cua he thong, co luc mat vai chuc ms: khong lam tren luong giao dien (luong do bao nhip quet man hinh cho game) */
void plat_vibrate(int ms) {
    (void)ms;
    static double cu;
    double nay = CACurrentMediaTime();
    if (nay - cu < .15) return;
    cu = nay;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^{
        AudioServicesPlaySystemSound(kSystemSoundID_Vibrate);
    });
}

/* do nong cua may 0..3 cho muc net cua chien truong 3D (runtime/g3muc.h) */
int plat_nong(void) { return (int)NSProcessInfo.processInfo.thermalState; }
void plat_exit(void) {
    exit(0);
}

/* duong dan C chep san mot lan (fileSystemRepresentation la bo nho autorelease) */
static char gDataDirC[1024], gJarC[1024];
const char *plat_data_dir(void) { return gDataDirC; }
const char *plat_jar_path(void) { return gJarC[0] ? gJarC : NULL; }
const uint8_t *plat_jar_mem(size_t *len) { (void)len; return NULL; }

/* nhat ky ra Documents/log.txt, loi sap ra Documents/crash.txt (xem trong app Tep: "Tren iPhone" > Avatar) */
static FILE *gLog;
static pthread_mutex_t gLogMu = PTHREAD_MUTEX_INITIALIZER;
static int gCrashFd = -1, gLogFd = -1;
static uintptr_t gImgBase;
static char gImgInfo[200];

static void raw_write(int fd, const char *s) {
    if (fd < 0 || !s) return;
    size_t n = strlen(s);
    while (n > 0) {
        ssize_t w = write(fd, s, n);
        if (w <= 0) return;
        s += w;
        n -= (size_t)w;
    }
}

static void log_open(void) {
    NSString *docs = NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, YES).firstObject;
    NSString *p = [docs stringByAppendingPathComponent:@"log.txt"];
    NSDictionary *at = [NSFileManager.defaultManager attributesOfItemAtPath:p error:nil];
    if (at && at.fileSize > 2 * 1024 * 1024) {
        NSString *old = [docs stringByAppendingPathComponent:@"log_cu.txt"];
        [NSFileManager.defaultManager removeItemAtPath:old error:nil];
        [NSFileManager.defaultManager moveItemAtPath:p toPath:old error:nil];
    }
    gLog = fopen(p.fileSystemRepresentation, "a");
    gLogFd = open(p.fileSystemRepresentation, O_WRONLY | O_CREAT | O_APPEND, 0644);
    NSString *c = [docs stringByAppendingPathComponent:@"crash.txt"];
    gCrashFd = open(c.fileSystemRepresentation, O_WRONLY | O_CREAT | O_APPEND, 0644);
    gImgBase = (uintptr_t)_dyld_get_image_header(0);
    snprintf(gImgInfo, sizeof gImgInfo, "app %s build %s: base=0x%lx slide=0x%lx",
             [[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleShortVersionString"] UTF8String] ?: "?",
             [[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleVersion"] UTF8String] ?: "?",
             (unsigned long)gImgBase, (unsigned long)_dyld_get_image_vmaddr_slide(0));
}

void plat_log(const char *s) {
    @autoreleasepool { NSLog(@"%s", s); }
    pthread_mutex_lock(&gLogMu);
    if (gLog) {
        time_t now = time(NULL);
        struct tm tm;
        localtime_r(&now, &tm);
        fprintf(gLog, "%02d/%02d %02d:%02d:%02d %s\n", tm.tm_mday, tm.tm_mon + 1, tm.tm_hour, tm.tm_min, tm.tm_sec, s);
        fflush(gLog);
    }
    pthread_mutex_unlock(&gLogMu);
}

/* khong khoa, khong cap phat: dung duoc trong GC / khi sap */
void plat_log_raw(const char *s) {
    raw_write(2, s);
    raw_write(2, "\n");
    raw_write(gLogFd, s);
    raw_write(gLogFd, "\n");
}

static struct sigaction gOld[32];

static void crash_line(const char *s) {
    raw_write(gCrashFd, s);
    raw_write(gLogFd, s);
}

static void on_crash(int sig, siginfo_t *si, void *ucv) {
    char b[512];
    uintptr_t pc = 0, lr = 0, sp = 0, fp = 0;
#if defined(__arm64__)
    ucontext_t *uc = (ucontext_t *)ucv;
    if (uc && uc->uc_mcontext) {
        pc = (uintptr_t)arm_thread_state64_get_pc(uc->uc_mcontext->__ss);
        lr = (uintptr_t)arm_thread_state64_get_lr(uc->uc_mcontext->__ss);
        sp = (uintptr_t)arm_thread_state64_get_sp(uc->uc_mcontext->__ss);
        fp = (uintptr_t)arm_thread_state64_get_fp(uc->uc_mcontext->__ss);
    }
#endif
    snprintf(b, sizeof b, "\n=== SAP: tin hieu %d ma %d dia chi %p luc %ld, luong %s\n%s\npc=0x%lx (app+0x%lx) lr=0x%lx (app+0x%lx) sp=0x%lx\n",
             sig, si ? si->si_code : 0, si ? si->si_addr : 0, (long)time(NULL),
             pthread_main_np() ? "chinh" : "phu", gImgInfo, (unsigned long)pc, (unsigned long)(pc - gImgBase),
             (unsigned long)lr, (unsigned long)(lr - gImgBase), (unsigned long)sp);
    crash_line(b);
    uintptr_t hi = (uintptr_t)pthread_get_stackaddr_np(pthread_self());
    uintptr_t lo = hi - pthread_get_stacksize_np(pthread_self());
    for (int i = 0; i < 40 && fp >= lo && fp + 16 <= hi && (fp & 7) == 0; i++) {
        uintptr_t next = ((uintptr_t *)fp)[0], ret = ((uintptr_t *)fp)[1];
        snprintf(b, sizeof b, "  #%d 0x%lx (app+0x%lx)\n", i, (unsigned long)ret, (unsigned long)(ret - gImgBase));
        crash_line(b);
        if (next <= fp) break;
        fp = next;
    }
    void *bt[64];
    int k = backtrace(bt, 64);
    if (gCrashFd >= 0) backtrace_symbols_fd(bt, k, gCrashFd);
    if (gLogFd >= 0) backtrace_symbols_fd(bt, k, gLogFd);
    sigaction(sig, &gOld[sig], NULL);
    raise(sig);
}

static void on_objc_exception(NSException *e) {
    NSString *s = [NSString stringWithFormat:@"\n=== NGOAI LE ObjC %@: %@\n%@\n", e.name, e.reason,
                                             [e.callStackSymbols componentsJoinedByString:@"\n"]];
    crash_line(s.UTF8String);
}

static void crash_install(void) {
    NSSetUncaughtExceptionHandler(&on_objc_exception);
    int sigs[] = {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT, SIGTRAP};
    for (size_t i = 0; i < sizeof sigs / sizeof sigs[0]; i++) {
        struct sigaction sa;
        memset(&sa, 0, sizeof sa);
        sa.sa_sigaction = on_crash;
        sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
        sigaction(sigs[i], &sa, &gOld[sigs[i]]);
    }
}

static void log_roots(const char *when) {
    unsigned seen = 0, kept = 0;
    rt_gc_roots_stats(&seen, &kept);
    char b[256];
    snprintf(b, sizeof b, "[gc] %s: %u thu vien da nap, GC xet %u vung du lieu (giu %u cua app, bo %u cua he thong)",
             when, _dyld_image_count(), seen, kept, seen - kept);
    plat_log(b);
}

/* ---- am thanh. MIDI da duoc runtime/midi.c tong hop san thanh WAV.
 * Ban 84: moi tieng WAV do app tu tron (runtime/amtron.c) va chi mo MOT duong ra loa (phan "duong ra loa" ben duoi). Truoc day moi tieng la 1 AVAudioPlayer, dung roi phat lai mat
 * 5 - 60 ms ngay tren luong game / luong ve: dong nguoi ban nhau, gap boss la khung hinh dung cho tieng. AVAudioPlayer chi con cho loai tep khong phai WAV PCM, chay tren hang doi rieng gAmQ. */
#define AM_TRON 0x10000                         /* so hieu tieng tu tron = AM_TRON + so cua tron_tao */
static NSMutableDictionary<NSNumber *, AVAudioPlayer *> *gSounds;
static int gSoundNext;
static pthread_mutex_t gSoundMu = PTHREAD_MUTEX_INITIALIZER;
static NSMutableSet<NSNumber *> *gSoundTo;      /* ban 79: tieng loai "...;to" (man Mo hop) dang mo */
static void am_to(int d);
static void tr_xin(void);
static dispatch_queue_t am_q(void) {
    static dispatch_queue_t q;
    static dispatch_once_t mot;
    dispatch_once(&mot, ^{ q = dispatch_queue_create("vn.avatar.amthanh", DISPATCH_QUEUE_SERIAL); });
    return q;
}

int plat_sound_create(const uint8_t *data, int len, const char *type) {
    @autoreleasepool {
    int h = tron_tao(data, len);
    AVAudioPlayer *p = nil;
    if (h >= 0) h += AM_TRON;
    else {
        p = [[AVAudioPlayer alloc] initWithData:[NSData dataWithBytes:data length:(NSUInteger)len] error:nil];
        [p prepareToPlay];
    }
    pthread_mutex_lock(&gSoundMu);
    if (h < 0) h = gSoundNext++;
    BOOL to = (p || h >= AM_TRON) && type && strstr(type, ";to");
    if (p) {
        if (!gSounds) gSounds = [NSMutableDictionary dictionary];
        gSounds[@(h)] = p;
    }
    if (to) {
        if (!gSoundTo) gSoundTo = [NSMutableSet set];
        [gSoundTo addObject:@(h)];
    }
    pthread_mutex_unlock(&gSoundMu);
    if (to) am_to(1);
    return h;
    }
}

static AVAudioPlayer *snd(int h) {
    pthread_mutex_lock(&gSoundMu);
    AVAudioPlayer *p = gSounds[@(h)];
    pthread_mutex_unlock(&gSoundMu);
    return p;
}

void plat_sound_start(int h, int loops) {
    if (h >= AM_TRON) {
        tron_phat(h - AM_TRON, loops);
        tr_xin();
        return;
    }
    @autoreleasepool {
    AVAudioPlayer *p = snd(h);
    if (!p) return;
    dispatch_async(am_q(), ^{
        p.numberOfLoops = loops < 0 ? -1 : MAX(0, loops - 1);
        p.currentTime = 0;
        [p play];
    });
    }
}

void plat_sound_stop(int h) {
    if (h >= AM_TRON) {
        tron_dung(h - AM_TRON);
        return;
    }
    @autoreleasepool {
    AVAudioPlayer *p = snd(h);
    if (p) dispatch_async(am_q(), ^{ [p stop]; });
    }
}

void plat_sound_close(int h) {
    @autoreleasepool {
    pthread_mutex_lock(&gSoundMu);
    AVAudioPlayer *p = h < AM_TRON ? gSounds[@(h)] : nil;
    if (p) [gSounds removeObjectForKey:@(h)];
    BOOL to = [gSoundTo containsObject:@(h)];
    if (to) [gSoundTo removeObject:@(h)];
    pthread_mutex_unlock(&gSoundMu);
    if (h >= AM_TRON) tron_dong(h - AM_TRON);
    if (p) dispatch_async(am_q(), ^{ [p stop]; });
    if (to) am_to(-1);
    }
}

void plat_sound_volume(int h, int level) {
    if (h >= AM_TRON) {
        tron_to(h - AM_TRON, level);
        return;
    }
    @autoreleasepool {
    AVAudioPlayer *p = snd(h);
    if (p) dispatch_async(am_q(), ^{ p.volume = MAX(0, MIN(100, level)) / 100.0f; });
    }
}

/* ============================================================ loa mic (ban 72, Chien Truong Sinh Ton): thu / phat 16 kHz mono cho runtime/tieng.c
 *   - Chi nghe: RemoteIO chi co dau ra, phien am thanh giu nguyen Ambient nhu ca game (gat im lang thi cung im nhu tieng game).
 *   - Bat mic: phien doi sang PlayAndRecord + VoiceChat (loa ngoai, tai nghe Bluetooth, tron voi tieng game), thu va phat cung qua VoiceProcessingIO de
 *     iPhone tu chong vong, loc on. Tat mic: tra phien ve Ambient ngay.
 *   - Rieng tu: micro chi mo trong luc nguoi choi bat. Co cuoc goi toi, khoa man, ra khoi app: tat, phai tu bat lai.
 * Moi viec voi phien am thanh va AudioUnit lam tren hang doi rieng gLmQ (khong chan luong game, khong dam chan nhau). */
enum { LM_KHONG = 0, LM_NGHE = 1, LM_NOI = 2 };
static dispatch_queue_t gLmQ;
static AudioUnit gLmAU;                 /* tu day tro xuong: chi dung tren gLmQ */
static int gLmDang = LM_KHONG;          /* AudioUnit dang chay kieu nao */
static BOOL gLmMuonLoa, gLmMuonMic, gLmNen;
static int gLmLuot;                     /* moi lan bat / tat mic tang 1: tra loi hop hoi quyen cua lan cu thi bo */

/* ban 79 (quan tri 29/12 "am thanh khi quay hop nghe rat nho hoac khong nghe gi"): phien Ambient bi nut im lang cua iPhone tat tieng. Trong luc man Mo hop dang mo
 * (co tieng loai ";to") thi dung Playback, tron voi nhac cua app khac ; nut loa tren man do de tat. Dong man thi tra ve Ambient nhu ca game. */
static int gAmTo;                       /* so tieng ";to" dang mo ; chi doi tren gLmQ */
static void am_nen(AVAudioSession *s, NSError **e) {
    if (gAmTo > 0) [s setCategory:AVAudioSessionCategoryPlayback mode:AVAudioSessionModeDefault options:AVAudioSessionCategoryOptionMixWithOthers error:e];
    else [s setCategory:AVAudioSessionCategoryAmbient mode:AVAudioSessionModeDefault options:0 error:e];
}
static void tr_dat(BOOL lai);
static void am_to(int d) {
    if (!gLmQ) return;
    dispatch_async(gLmQ, ^{
        BOOL cu = gAmTo > 0;
        gAmTo = MAX(0, gAmTo + d);
        if (cu == (gAmTo > 0) || gLmDang == LM_NOI) return;
        AVAudioSession *s = AVAudioSession.sharedInstance;
        am_nen(s, nil);
        if (gAmTo > 0) [s setActive:YES error:nil];
        tr_dat(YES);
    });
}

static OSStatus lm_phat(void *ref, AudioUnitRenderActionFlags *co, const AudioTimeStamp *ts, UInt32 bus, UInt32 n, AudioBufferList *io) {
    (void)ref; (void)co; (void)ts; (void)bus;
    for (UInt32 i = 0; i < io->mNumberBuffers; i++) {
        AudioBuffer *b = &io->mBuffers[i];
        UInt32 co_ = b->mDataByteSize / 2;
        if (!b->mData) continue;
        if (i == 0) j2n_loa_lay((int16_t *)b->mData, (int)(n < co_ ? n : co_));
        else memset(b->mData, 0, b->mDataByteSize);
    }
    return noErr;
}

static OSStatus lm_thu(void *ref, AudioUnitRenderActionFlags *co, const AudioTimeStamp *ts, UInt32 bus, UInt32 n, AudioBufferList *io) {
    (void)bus; (void)io;
    static int16_t dem[4096];           /* chi luong thu cua he thong dung */
    if (n == 0 || n > 4096) return noErr;
    AudioBufferList bl;
    bl.mNumberBuffers = 1;
    bl.mBuffers[0].mNumberChannels = 1;
    bl.mBuffers[0].mDataByteSize = n * 2;
    bl.mBuffers[0].mData = dem;
    OSStatus r = AudioUnitRender((AudioUnit)ref, co, ts, 1, n, &bl);
    if (r == noErr) j2n_mic_dua(dem, (int)n);
    return r;
}

static void lm_bo(void) {
    if (!gLmAU) return;
    AudioOutputUnitStop(gLmAU);
    AudioUnitUninitialize(gLmAU);
    AudioComponentInstanceDispose(gLmAU);
    gLmAU = NULL;
}

/* ---- duong ra loa cua tieng game (ban 84): 1 RemoteIO chay lien tuc trong luc co tieng, lay mau tu tron_lay. Moi viec mo / dong lam tren gLmQ, luong game chi xin (tr_xin) roi di ngay.
 * Im qua 8 giay thi dong cho do pin, co tieng moi thi mo lai (tieng dau tien tre vai chuc ms). */
static AudioUnit gTrAU;
static int gTrHz, gTrXin, gTrCanh, gTrLan;      /* gTrXin 1: da xin mo hoac dang mo ; gTrLan: so lan tron_lay (tu kiem thu) */

static OSStatus tr_lay(void *ref, AudioUnitRenderActionFlags *co, const AudioTimeStamp *ts, UInt32 bus, UInt32 n, AudioBufferList *io) {
    (void)ref; (void)ts; (void)bus;
    AudioBuffer *b = &io->mBuffers[0];
    if (!b->mData) return noErr;
    UInt32 m = b->mDataByteSize / 4;
    if (m > n) m = n;
    if (!tron_lay((int16_t *)b->mData, (int)m, gTrHz)) *co |= kAudioUnitRenderAction_OutputIsSilence;
    __atomic_add_fetch(&gTrLan, 1, __ATOMIC_RELAXED);
    return noErr;
}

static void tr_bo(void) {
    if (!gTrAU) return;
    AudioOutputUnitStop(gTrAU);         /* tra ve roi thi chac chan khong con goi tr_lay */
    AudioUnitUninitialize(gTrAU);
    AudioComponentInstanceDispose(gTrAU);
    gTrAU = NULL;
    tron_dang(0);
}

static BOOL tr_tao(void) {
    AVAudioSession *s = AVAudioSession.sharedInstance;
    [s setActive:YES error:nil];
    double hz = s.sampleRate;
    gTrHz = hz >= 8000 && hz <= 96000 ? (int)(hz + .5) : 44100;
    AudioComponentDescription d = {kAudioUnitType_Output, kAudioUnitSubType_RemoteIO, kAudioUnitManufacturer_Apple, 0, 0};
    AudioComponent c = AudioComponentFindNext(NULL, &d);
    AudioUnit u = NULL;
    if (!c || AudioComponentInstanceNew(c, &u) != noErr || !u) return NO;
    AudioStreamBasicDescription f;
    memset(&f, 0, sizeof f);
    f.mSampleRate = gTrHz;
    f.mFormatID = kAudioFormatLinearPCM;
    f.mFormatFlags = kAudioFormatFlagIsSignedInteger | kAudioFormatFlagIsPacked;
    f.mBytesPerPacket = f.mBytesPerFrame = 4;
    f.mFramesPerPacket = 1;
    f.mChannelsPerFrame = 2;
    f.mBitsPerChannel = 16;
    UInt32 mx = 4096;                   /* khoa man, doi tai nghe: he thong co the xin 1 lan nhieu khung */
    AURenderCallbackStruct cb = {tr_lay, NULL};
    OSStatus r = AudioUnitSetProperty(u, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &f, sizeof f);
    if (r == noErr) r = AudioUnitSetProperty(u, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0, &cb, sizeof cb);
    if (r == noErr) AudioUnitSetProperty(u, kAudioUnitProperty_MaximumFramesPerSlice, kAudioUnitScope_Global, 0, &mx, sizeof mx);
    if (r == noErr) r = AudioUnitInitialize(u);
    if (r == noErr) {
        tron_dang(1);
        r = AudioOutputUnitStart(u);
        if (r != noErr) {
            tron_dang(0);
            AudioUnitUninitialize(u);
        }
    }
    if (r != noErr) {
        AudioComponentInstanceDispose(u);
        plat_log([[NSString stringWithFormat:@"[am thanh] khong mo duoc duong ra loa (loi %d)", (int)r] UTF8String]);
        return NO;
    }
    gTrAU = u;
    return YES;
}

/* 3 giay xem 1 lan: im lau thi dong */
static void tr_canh(void) {
    if (gTrCanh) return;
    gTrCanh = 1;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 3 * NSEC_PER_SEC), gLmQ, ^{
        gTrCanh = 0;
        if (!gTrAU) return;
        if (tron_im_lau() > gTrHz * 8) {
            __atomic_store_n(&gTrXin, 0, __ATOMIC_SEQ_CST);
            tr_bo();
            if (!tron_can()) return;    /* luong game vua xin dung luc dong: mo lai ngay */
            __atomic_store_n(&gTrXin, 1, __ATOMIC_SEQ_CST);
            if (!tr_tao()) {
                __atomic_store_n(&gTrXin, 0, __ATOMIC_SEQ_CST);
                return;
            }
        }
        tr_canh();
    });
}

/* tren gLmQ: mo (hoac mo lai: doi mic, tai nghe, het cuoc goi) duong ra loa neu dang can */
static void tr_dat(BOOL lai) {
    if (gLmNen) {
        tr_bo();
        __atomic_store_n(&gTrXin, 0, __ATOMIC_SEQ_CST);
        return;
    }
    BOOL dang = gTrAU != NULL;
    if (dang && !lai) return;
    tr_bo();
    if (!dang && !tron_can()) {
        __atomic_store_n(&gTrXin, 0, __ATOMIC_SEQ_CST);
        return;
    }
    __atomic_store_n(&gTrXin, 1, __ATOMIC_SEQ_CST);
    if (tr_tao()) tr_canh();
    else {                              /* cuoc goi dang giu loa...: nua giay sau moi cho xin lai, khong xin don dap theo tung tieng sung */
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, NSEC_PER_SEC / 2), gLmQ, ^{
            if (!gTrAU) __atomic_store_n(&gTrXin, 0, __ATOMIC_SEQ_CST);
        });
    }
}

/* luong game: co tieng vua xin phat. Dang chay san thi chi ton 1 phep doc */
static void tr_xin(void) {
    if (__atomic_load_n(&gTrXin, __ATOMIC_SEQ_CST) || !gLmQ) return;
    if (__atomic_exchange_n(&gTrXin, 1, __ATOMIC_SEQ_CST)) return;
    dispatch_async(gLmQ, ^{ tr_dat(NO); });
}

/* tao va chay AudioUnit ; loi thi tra ve NO, khong de lai gi */
static BOOL lm_tao(OSType kieu, BOOL mic) {
    AudioComponentDescription d = {kAudioUnitType_Output, kieu, kAudioUnitManufacturer_Apple, 0, 0};
    AudioComponent c = AudioComponentFindNext(NULL, &d);
    AudioUnit u = NULL;
    if (!c || AudioComponentInstanceNew(c, &u) != noErr || !u) return NO;
    AudioStreamBasicDescription f;
    memset(&f, 0, sizeof f);
    f.mSampleRate = 16000;
    f.mFormatID = kAudioFormatLinearPCM;
    f.mFormatFlags = kAudioFormatFlagIsSignedInteger | kAudioFormatFlagIsPacked;
    f.mBytesPerPacket = f.mBytesPerFrame = 2;
    f.mFramesPerPacket = 1;
    f.mChannelsPerFrame = 1;
    f.mBitsPerChannel = 16;
    UInt32 mot = 1;
    AURenderCallbackStruct cb;
    OSStatus r = noErr;
    if (mic) {
        r = AudioUnitSetProperty(u, kAudioOutputUnitProperty_EnableIO, kAudioUnitScope_Input, 1, &mot, sizeof mot);
        if (r == noErr) r = AudioUnitSetProperty(u, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Output, 1, &f, sizeof f);
        cb.inputProc = lm_thu;
        cb.inputProcRefCon = u;
        if (r == noErr) r = AudioUnitSetProperty(u, kAudioOutputUnitProperty_SetInputCallback, kAudioUnitScope_Global, 0, &cb, sizeof cb);
    }
    if (r == noErr) r = AudioUnitSetProperty(u, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &f, sizeof f);
    cb.inputProc = lm_phat;
    cb.inputProcRefCon = NULL;
    if (r == noErr) r = AudioUnitSetProperty(u, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0, &cb, sizeof cb);
#if defined(__IPHONE_17_0) && __IPHONE_OS_VERSION_MAX_ALLOWED >= __IPHONE_17_0
    if (r == noErr && kieu == kAudioUnitSubType_VoiceProcessingIO) {
        if (@available(iOS 17.0, *)) {  /* may tu ha tieng game khi noi chuyen: ha it nhat co the (iOS 15 - 16 khong chinh duoc) */
            AUVoiceIOOtherAudioDuckingConfiguration nho = {.mEnableAdvancedDucking = false, .mDuckingLevel = kAUVoiceIOOtherAudioDuckingLevelMin};
            AudioUnitSetProperty(u, kAUVoiceIOProperty_OtherAudioDuckingConfiguration, kAudioUnitScope_Global, 0, &nho, sizeof nho);
        }
    }
#endif
    if (r == noErr) r = AudioUnitInitialize(u);
    if (r == noErr) {
        r = AudioOutputUnitStart(u);
        if (r != noErr) AudioUnitUninitialize(u);
    }
    if (r != noErr) {
        AudioComponentInstanceDispose(u);
        plat_log([[NSString stringWithFormat:@"[loa mic] khong mo duoc am thanh (mic %d, loi %d)", mic, (int)r] UTF8String]);
        return NO;
    }
    gLmAU = u;
    return YES;
}

/* dua am thanh ve dung kieu dang can ; lai = YES: dung lai tu dau (doi tai nghe, het cuoc goi) */
static void lm_dat(BOOL lai) {
    int can = gLmNen ? LM_KHONG : gLmMuonMic ? LM_NOI : gLmMuonLoa ? LM_NGHE : LM_KHONG;
    if (can == gLmDang && !lai) return;
    AVAudioSession *s = AVAudioSession.sharedInstance;
    NSError *e = nil;
    lm_bo();
    if (gLmDang == LM_NOI && can != LM_NOI) {
        am_nen(s, &e);
        plat_log("[loa mic] micro dong");
    }
    gLmDang = LM_KHONG;
    if (can == LM_NOI) {
        AVAudioSessionCategoryOptions o = AVAudioSessionCategoryOptionDefaultToSpeaker | AVAudioSessionCategoryOptionMixWithOthers
            | AVAudioSessionCategoryOptionAllowBluetooth | AVAudioSessionCategoryOptionAllowBluetoothA2DP;
        BOOL ok = [s setCategory:AVAudioSessionCategoryPlayAndRecord mode:AVAudioSessionModeVoiceChat options:o error:&e];
        if (ok) {
            [s setPreferredIOBufferDuration:0.02 error:nil];
            ok = [s setActive:YES error:&e];
        }
        if (ok) ok = lm_tao(kAudioUnitSubType_VoiceProcessingIO, YES) || lm_tao(kAudioUnitSubType_RemoteIO, YES);
        if (!ok) {
            plat_log([[NSString stringWithFormat:@"[loa mic] khong mo duoc micro: %@", e.localizedDescription ?: @"?"] UTF8String]);
            gLmMuonMic = NO;
            gLmLuot++;
            am_nen(s, nil);
            j2n_mic_tt(J2N_MIC_LOI);
            can = gLmMuonLoa ? LM_NGHE : LM_KHONG;
        } else {
            gLmDang = LM_NOI;
            plat_log("[loa mic] micro mo");
            j2n_mic_tt(J2N_MIC_THU);
        }
    }
    if (can == LM_NGHE) {
        [s setActive:YES error:nil];    /* sau cuoc goi phien bi tat ; Ambient tron voi nhac cua app khac nen bat lai khong lam ngat ai */
        if (lm_tao(kAudioUnitSubType_RemoteIO, NO)) gLmDang = LM_NGHE;
    }
}

/* doi kieu phien (bat / tat mic), het cuoc goi, doi tai nghe: duong ra loa cua tieng game cung phai mo lai theo tan so mau moi */
static void lm_dat2(BOOL lai) {
    int cu = gLmDang;
    lm_dat(lai);
    tr_dat(lai || (cu == LM_NOI) != (gLmDang == LM_NOI));
}

/* cuoc goi toi, khoa man, ra khoi app: tat mic va bao game (nguoi choi phai tu bat lai) */
static void lm_ngat_mic(void) {
    if (!gLmMuonMic) return;
    gLmMuonMic = NO;
    gLmLuot++;
    j2n_mic_tt(J2N_MIC_NGAT);
}

/* hai ham nay goi tu luong game (tieng.c): chi xep viec roi ve ngay */
static void lm_loa(int bat) {
    dispatch_async(gLmQ, ^{
        gLmMuonLoa = bat != 0;
        lm_dat2(NO);
    });
}

static void lm_mic(int bat) {
    dispatch_async(gLmQ, ^{
        gLmLuot++;
        gLmMuonMic = NO;
        if (!bat) {
            lm_dat2(NO);
            return;
        }
        if (gLmNen) {
            j2n_mic_tt(J2N_MIC_NGAT);
            return;
        }
        int luot = gLmLuot;
        AVAudioSession *s = AVAudioSession.sharedInstance;
        AVAudioSessionRecordPermission q = s.recordPermission;
        if (q == AVAudioSessionRecordPermissionGranted) {
            gLmMuonMic = YES;
            lm_dat2(NO);
        } else if (q == AVAudioSessionRecordPermissionDenied) {
            j2n_mic_tt(J2N_MIC_CAM);
        } else {                        /* lan dau: hop hoi quyen cua iPhone (cau giai thich: Info.plist NSMicrophoneUsageDescription) */
            dispatch_async(dispatch_get_main_queue(), ^{
                [s requestRecordPermission:^(BOOL cho) {
                    dispatch_async(gLmQ, ^{
                        if (luot != gLmLuot) return;    /* da doi y trong luc hop con mo */
                        if (cho && !gLmNen) {
                            gLmMuonMic = YES;
                            lm_dat2(NO);
                        } else {
                            j2n_mic_tt(cho ? J2N_MIC_NGAT : J2N_MIC_CAM);
                        }
                    });
                }];
            });
        }
    });
}

/* goi truoc j2n_start */
static void lm_khoi_dong(void) {
    if (gLmQ) return;
    gLmQ = dispatch_queue_create("vn.avatar.loamic", DISPATCH_QUEUE_SERIAL);
    NSNotificationCenter *nc = NSNotificationCenter.defaultCenter;
    [nc addObserverForName:AVAudioSessionInterruptionNotification object:nil queue:nil usingBlock:^(NSNotification *n) {
        BOOL dau = [n.userInfo[AVAudioSessionInterruptionTypeKey] unsignedIntegerValue] == AVAudioSessionInterruptionTypeBegan;
        dispatch_async(gLmQ, ^{
            if (dau) lm_ngat_mic();
            lm_dat2(YES);
        });
    }];
    [nc addObserverForName:AVAudioSessionRouteChangeNotification object:nil queue:nil usingBlock:^(NSNotification *n) {
        NSUInteger vi = [n.userInfo[AVAudioSessionRouteChangeReasonKey] unsignedIntegerValue];
        if (vi != AVAudioSessionRouteChangeReasonNewDeviceAvailable && vi != AVAudioSessionRouteChangeReasonOldDeviceUnavailable) return;
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(0.3 * NSEC_PER_SEC)), gLmQ, ^{
            if (gLmDang != LM_KHONG || gTrAU) lm_dat2(YES);       /* cam / rut tai nghe: mo lai theo duong ra moi */
        });
    }];
    [nc addObserverForName:AVAudioSessionMediaServicesWereResetNotification object:nil queue:nil usingBlock:^(NSNotification *n) {
        dispatch_async(gLmQ, ^{
            lm_ngat_mic();
            lm_dat2(YES);
        });
    }];
    [nc addObserverForName:UIApplicationDidEnterBackgroundNotification object:nil queue:nil usingBlock:^(NSNotification *n) {
        dispatch_sync(gLmQ, ^{          /* cho xong han truoc khi iPhone cho app ngu: micro chac chan da dong */
            gLmNen = YES;
            lm_ngat_mic();
            lm_dat2(NO);
        });
    }];
    /* DidBecomeActive: phong khi iPhone khong bao "het cuoc goi" (co luc no khong bao) thi quay lai app van mo lai duoc loa */
    for (NSNotificationName ten in @[UIApplicationWillEnterForegroundNotification, UIApplicationDidBecomeActiveNotification]) {
        [nc addObserverForName:ten object:nil queue:nil usingBlock:^(NSNotification *n) {
            dispatch_async(gLmQ, ^{
                gLmNen = NO;
                lm_dat2(NO);
            });
        }];
    }
    int co = J2N_LM_LOA;
    /* iPhone, iPad nao cung co micro ; chi khi chay tren may Mac moi phai hoi (phien con la Ambient thi inputAvailable co the bao thieu) */
    BOOL coMic = ![NSProcessInfo.processInfo isiOSAppOnMac] || AVAudioSession.sharedInstance.inputAvailable;
    /* thieu cau giai thich trong Info.plist ma hoi quyen thi iPhone dong app ngay: khi do coi nhu khong co mic */
    if (coMic && [NSBundle.mainBundle objectForInfoDictionaryKey:@"NSMicrophoneUsageDescription"]) co |= J2N_LM_MIC;
    j2n_set_loa_mic(co, lm_loa, lm_mic);
}

/* ============================================================ tu kiem thu (CI) */
#if TARGET_OS_SIMULATOR
/* so cach cu (moi tieng 1 AVAudioPlayer) voi cach moi (app tu tron): 1 lan dung + chinh to nho + phat lam luong goi dung bao lau ; ghi am_xong.txt */
void tr_tu_thu(const char *dir) {
    if (!gLmQ) lm_khoi_dong();
    char p[1200];
    snprintf(p, sizeof p, "%s/am_xong.txt", dir);
    FILE *f = fopen(p, "w");
    int n = 22050, dl = n * 2;
    uint8_t *w = malloc((size_t)dl + 44);
    uint32_t a[11] = {0x46464952, (uint32_t)dl + 36, 0x45564157, 0x20746d66, 16, 0x00010001, 22050, 44100, 0x00100002, 0x61746164, (uint32_t)dl};
    memcpy(w, a, 44);
    for (int i = 0; i < n; i++) {
        int16_t v = (int16_t)(9000 * sin(i * .125));
        memcpy(w + 44 + i * 2, &v, 2);
    }
    @autoreleasepool {
        AVAudioPlayer *q = [[AVAudioPlayer alloc] initWithData:[NSData dataWithBytes:w length:(NSUInteger)dl + 44] error:nil];
        [q prepareToPlay];
        double t0 = CACurrentMediaTime(), mx = 0;
        for (int i = 0; i < 60; i++) {
            double t1 = CACurrentMediaTime();
            [q stop];
            q.volume = .4f;
            q.currentTime = 0;
            [q play];
            t1 = CACurrentMediaTime() - t1;
            if (t1 > mx) mx = t1;
            usleep(15000);
        }
        if (f) fprintf(f, "cach cu: %.2f ms moi tieng (lau nhat %.1f)\n", (CACurrentMediaTime() - t0) * 1e3 / 60 - 15, mx * 1e3);
        [q stop];
    }
    int h[4];
    for (int i = 0; i < 4; i++) h[i] = plat_sound_create(w, dl + 44, "audio/x-wav");
    double t0 = CACurrentMediaTime(), mx = 0;
    for (int i = 0; i < 400; i++) {
        double t1 = CACurrentMediaTime();
        plat_sound_stop(h[i & 3]);
        plat_sound_volume(h[i & 3], 40);
        plat_sound_start(h[i & 3], 1);
        t1 = CACurrentMediaTime() - t1;
        if (t1 > mx) mx = t1;
        usleep(2500);
    }
    (void)t0;
    usleep(300000);
    if (f) fprintf(f, "cach moi: lau nhat %.3f ms moi tieng ; duong ra %s, %d mau / giay, da lay %d lan, im %d khung\n", mx * 1e3, gTrAU ? "dang chay" : "KHONG MO DUOC", gTrHz, gTrLan, tron_im_lau());
    for (int i = 0; i < 4; i++) plat_sound_close(h[i]);
    free(w);
    if (f) fclose(f);
}
#endif
static void save_png(NSString *name) {
    int w = 0, h = 0, f = 0;
    uint32_t *buf = j2n_snapshot_any(&w, &h, &f);
    if (!buf) return;
    CGImageRef img = make_image(buf, w, h);
    free(buf);
    UIImage *ui = [UIImage imageWithCGImage:img];
    CGImageRelease(img);
    NSData *png = UIImagePNGRepresentation(ui);
    NSString *p = [gDataDir stringByAppendingPathComponent:[name stringByAppendingString:@".png"]];
    [png writeToFile:p atomically:YES];
    NSLog(@"[autotest] %@ %dx%d khung %d", name, w, h, f);
}

/* chup ca cua so UIKit (gom ban phim / hop nhap chu cua iOS neu co) */
static void save_window_png(NSString *name) {
    dispatch_sync(dispatch_get_main_queue(), ^{
        UIWindow *w = gVC.view.window;
        if (!w) return;
        UIGraphicsImageRenderer *r = [[UIGraphicsImageRenderer alloc] initWithBounds:w.bounds];
        UIImage *img = [r imageWithActions:^(UIGraphicsImageRendererContext *ctx) {
            [w drawViewHierarchyInRect:w.bounds afterScreenUpdates:NO];
        }];
        NSString *p = [gDataDir stringByAppendingPathComponent:[name stringByAppendingString:@".png"]];
        [UIImagePNGRepresentation(img) writeToFile:p atomically:YES];
        NSLog(@"[autotest] %@ (cua so)", name);
    });
}

static void at_tap(int x, int y) {
    j2n_post(J2N_POINTER_PRESS, x, y);
    usleep(90000);
    j2n_post(J2N_POINTER_RELEASE, x, y);
}

static void at_key(int k) {
    j2n_post(J2N_KEY_PRESS, k, 0);
    usleep(100000);
    j2n_post(J2N_KEY_RELEASE, k, 0);
}

static void dong_phim_thuong(void) {
    GameVC *vc = gVC;
    if (vc && vc.keyView.isFirstResponder) [vc.keyView resignFirstResponder];
}

/* go chu qua dung duong ban phim iPhone (KeyView.insertText) */
static void at_type(NSString *s) {
    dispatch_sync(dispatch_get_main_queue(), ^{
        [gVC.keyView becomeFirstResponder];
        [gVC.keyView insertText:s];
    });
}

static void autotest(void) {
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
        /* man mo dau: cho game ve xong (giai nen anh, nhac) */
        for (int i = 0; i < 300 && j2n_frames() < 30; i++) usleep(100000);
        usleep(6000000);
        save_png(@"t1_mo_dau");
        int f0 = j2n_frames();
        usleep(5000000);
        int f1 = j2n_frames();
        /* 2 lua chon (Choi moi / Doi tai khoan) o giua man: "Doi tai khoan" -> o dang nhap */
        at_tap(gW / 2, gH / 2 + 5);
        usleep(1500000);
        save_png(@"t2_o_dang_nhap");
        at_type(@"test1");
        usleep(1200000);
        save_window_png(@"t3_ban_phim");
        at_tap(gW / 2 + 28, gH / 2 + 4);       /* o mat khau */
        usleep(700000);
        at_type(@"123456");
        usleep(800000);
        save_png(@"t4_da_go");
        dispatch_sync(dispatch_get_main_queue(), ^{
            [gVC.keyView resignFirstResponder];
        });
        usleep(800000);
        at_key(-5);                             /* luu tai khoan -> "Choi tiep, test1" */
        usleep(1500000);
        save_png(@"t5_choi_tiep");
        at_key(-5);                             /* -> chon thanh pho */
        usleep(1500000);
        at_key(-5);                             /* -> danh sach thanh pho con */
        usleep(1500000);
        save_png(@"t6_thanh_pho");
        at_key(-5);                             /* -> ket noi (may chu gia cua CI) */
        usleep(5000000);
        save_png(@"t7_ket_noi");
        struct mach_task_basic_info ti;
        mach_msg_type_number_t tn = MACH_TASK_BASIC_INFO_COUNT;
        long ram = task_info(mach_task_self(), MACH_TASK_BASIC_INFO, (task_info_t)&ti, &tn) == KERN_SUCCESS
                       ? (long)(ti.resident_size >> 20) : -1;
        NSString *r = [NSString stringWithFormat:@"man %dx%d\nfps man mo dau %.1f\nram %ld MB\n", gW, gH, (f1 - f0) / 5.0, ram];
#ifdef J2N_GL
        if (!gBanNgang) {                       /* ban 75: app man doc xoay ngang nhu luc vao Chien Truong Sinh Ton roi tra ve */
            __block CGSize v;
            int w0 = gW, h0 = gH, co = plat_xoay(1);
            for (int i = 0; i < 80 && !gDaNgang; i++) usleep(50000);
            usleep(1500000);
            dispatch_sync(dispatch_get_main_queue(), ^{ v = gVC.view.bounds.size; });
            save_window_png(@"x1_xoay_ngang");
            r = [r stringByAppendingFormat:@"xoay ngang: nhan %d, view %.0fx%.0f, man %dx%d, le %d %d %d\n", co, v.width, v.height, gW, gH, gLe[0], gLe[1], gLe[2]];
            plat_xoay(0);
            int w1 = gW, h1 = gH;
            usleep(3000000);
            dispatch_sync(dispatch_get_main_queue(), ^{ v = gVC.view.bounds.size; });
            save_window_png(@"x2_ve_doc");
            r = [r stringByAppendingFormat:@"tra ve doc: view %.0fx%.0f, man %dx%d ngay, %dx%d sau 3 giay, %@\n", v.width, v.height, w1, h1, gW, gH, gW == w0 && gH == h0 && v.width < v.height ? @"DUNG" : @"SAI"];
        }
#endif
        [r writeToFile:[gDataDir stringByAppendingPathComponent:@"autotest.txt"] atomically:YES encoding:NSUTF8StringEncoding error:nil];
        NSLog(@"[autotest] %@", r);
        log_roots("sau tu kiem thu");
        NSLog(@"[autotest] xong");
    });
}

/* ============================================================ app */
@interface AppDelegate : UIResponder <UIApplicationDelegate>
@property (nonatomic, strong) UIWindow *window;
@end

@implementation AppDelegate
- (BOOL)application:(UIApplication *)app didFinishLaunchingWithOptions:(NSDictionary *)opts {
    NSString *docs = NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, YES).firstObject;
    gDataDir = [docs stringByAppendingPathComponent:@"rms"];
    [NSFileManager.defaultManager createDirectoryAtPath:gDataDir withIntermediateDirectories:YES attributes:nil error:nil];
    gJar = [NSBundle.mainBundle pathForResource:@"Avatar258" ofType:@"jar"];
    strlcpy(gDataDirC, gDataDir.fileSystemRepresentation, sizeof gDataDirC);
    if (gJar) strlcpy(gJarC, gJar.fileSystemRepresentation, sizeof gJarC);
    { void j2n_dat_may(const char *s); j2n_dat_may(UIDevice.currentDevice.identifierForVendor.UUIDString.UTF8String); }      /* ban 78: khoa cua kho hinh tai ve gan voi may nay (khoma.c) */
    [AVAudioSession.sharedInstance setCategory:AVAudioSessionCategoryAmbient error:nil];

    NSArray<NSString *> *args = NSProcessInfo.processInfo.arguments;
    gAutotest = [args containsObject:@"-autotest"];
    gBanNgang = [NSBundle.mainBundle pathForResource:@"hd" ofType:@"cfg"] != nil;
    /* lan 61: ban doc chon duoc do hoa (man Cai dat cua game, client DoHoa): co kho RMS "avthuong" = "Thuong" (nhu cu, khong bat
       may ve net cao); khong co = HD. Ban ngang luon HD. */
    gBanHd = gBanNgang || ![NSFileManager.defaultManager fileExistsAtPath:[gDataDir stringByAppendingPathComponent:@"rms_61767468756f6e67.db"]];
    NSUInteger i = [args indexOfObject:@"-avatar.server"];
    if (i != NSNotFound && i + 1 < args.count) gArgServer = normalizeServer(args[i + 1]);

    self.window = [[UIWindow alloc] initWithFrame:UIScreen.mainScreen.bounds];
    GameVC *vc = [GameVC new];
    gVC = vc;
    self.window.rootViewController = vc;
    [self.window makeKeyAndVisible];
    app.idleTimerDisabled = YES;
    log_open();
    plat_log([[NSString stringWithFormat:@"[app] khoi dong Avatar %@ (%@), iOS %@, ban thuan (ma may)",
               [NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleShortVersionString"],
               [NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleVersion"],
               UIDevice.currentDevice.systemVersion] UTF8String]);
    crash_install();
    return YES;
}

/* app man doc chi cho man ngang trong luc o Chien Truong Sinh Ton (Info.plist chi khai man doc: ham nay thay cho danh sach do) */
- (UIInterfaceOrientationMask)application:(UIApplication *)app supportedInterfaceOrientationsForWindow:(UIWindow *)w {
    return gBanNgang || gXoay ? UIInterfaceOrientationMaskLandscape : UIInterfaceOrientationMaskPortrait;
}

#ifdef J2N_GL
- (void)applicationDidEnterBackground:(UIApplication *)app { gl_ra_nen(1); }
- (void)applicationWillEnterForeground:(UIApplication *)app { gl_ra_nen(0); }
/* quay lai app ma man con dung khac chieu dang can (iPhone tu choi xoay luc app dang o nen): xin lai */
- (void)applicationDidBecomeActive:(UIApplication *)app {
    GameVC *vc = gVC;
    if (!vc || !gStarted || gBanNgang) return;
    CGSize s = vc.view.bounds.size;
    if ((gXoay != 0) != (s.width > s.height)) [vc xoay];
}
#endif
@end

int main(int argc, char *argv[]) {
    @autoreleasepool {
        return UIApplicationMain(argc, argv, nil, NSStringFromClass(AppDelegate.class));
    }
}
