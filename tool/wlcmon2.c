/* wlcmon2 — монитор и инъекция для Broadcom dhd (BCM4375b1, nexmon).
 * Режимы:
 *   moncap <chanspec> <frames>   — включить монитор (драйвер + nexmon), канал, захват
 *   cap <if> <frames>            — только захват
 *   io <cmd> <set> <len>         — произвольный ioctl, дамп буфера
 *   inject <hexframe>            — инъекция кадра 802.11 через nexmon (cmd 408)
 */
typedef unsigned long u64;
typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;

static long sc3(long n, long a, long b, long c) {
    register long x8 asm("x8") = n;
    register long x0 asm("x0") = a;
    register long x1 asm("x1") = b;
    register long x2 asm("x2") = c;
    asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2) : "memory");
    return x0;
}
static long sc4(long n, long a, long b, long c, long d) {
    register long x8 asm("x8") = n;
    register long x0 asm("x0") = a;
    register long x1 asm("x1") = b;
    register long x2 asm("x2") = c;
    register long x3 asm("x3") = d;
    asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3) : "memory");
    return x0;
}
static void wr(const char *s, long n) { sc3(64, 1, (long)s, n); }
static void puts_(const char *s) { long n = 0; while (s[n]) n++; wr(s, n); }
static void nums(long v) {
    char b[24]; int i = 23; b[i--] = 0;
    if (v < 0) { wr("-", 1); v = -v; }
    if (v == 0) { wr("0", 1); return; }
    while (v > 0 && i >= 0) { b[i--] = '0' + (v % 10); v /= 10; }
    wr(b + i + 1, 22 - i);
}
static long atoi_(const char *s) {
    long v = 0; const char *p = s;
    if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) {
        p += 2;
        while (*p) { long d; char c = *p;
            if (c >= '0' && c <= '9') d = c - '0';
            else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') d = c - 'A' + 10; else break;
            v = v * 16 + d; p++; }
        return v;
    }
    while (*p >= '0' && *p <= '9') { v = v * 10 + (*p - '0'); p++; }
    return v;
}
static int eq_(const char *a, const char *b) {
    long i = 0; while (a[i] && b[i]) { if (a[i] != b[i]) return 0; i++; } return a[i] == b[i];
}
static int hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

struct wl_ioctl {
    u32 cmd;
    void *buf;
    u32 len;
    u8 set;
    u32 used;
    u32 needed;
    u32 driver;
};

static void mk_ifr(char *ifr, const char *name) {
    for (int i = 0; i < 64; i++) ifr[i] = 0;
    for (int i = 0; name[i] && i < 15; i++) ifr[i] = name[i];
}
static long wl_call(long s, char *ifr, struct wl_ioctl *ioc) {
    *(void **)(ifr + 16) = ioc;
    return sc3(29, s, 0x89F0, (long)ifr);
}
static long if_up(long s, const char *name, int up) {
    char ifr[64]; mk_ifr(ifr, name);
    *(u16 *)(ifr + 16) = up ? 1 : 0;
    return sc3(29, s, 0x8914, (long)ifr);
}

static long mon_on(long s) {
    char ifr[64]; mk_ifr(ifr, "wlan0");
    int one = 1;
    struct wl_ioctl d; d.cmd = 108; d.buf = &one; d.len = 4; d.set = 1; d.used = 0; d.needed = 0; d.driver = 0;
    long r = wl_call(s, ifr, &d);
    puts_("drv_monitor="); nums(r);
    int two = 2;
    struct wl_ioctl n; n.cmd = 0x613; n.buf = &two; n.len = 4; n.set = 1; n.used = 0; n.needed = 0; n.driver = 0;
    long r2 = wl_call(s, ifr, &n);
    puts_(" nex_monitor="); nums(r2); puts_("\n");
    return r2;
}
static long set_chanspec(long s, long spec) {
    char ifr[64]; mk_ifr(ifr, "wlan0");
    char cs[13];
    for (int i = 0; i < 13; i++) cs[i] = 0;
    const char *nm = "chanspec";
    for (int i = 0; nm[i]; i++) cs[i] = nm[i];
    *(u32 *)(cs + 9) = (u32)spec;
    struct wl_ioctl v; v.cmd = 263; v.buf = cs; v.len = 13; v.set = 1; v.used = 0; v.needed = 0; v.driver = 0;
    return wl_call(s, ifr, &v);
}

static long cap_frames(const char *ifname, long want) {
    char ifr[64]; mk_ifr(ifr, ifname);
    long fd = sc3(198, 2, 2, 0);
    sc3(29, fd, 0x8933, (long)ifr);
    long idx = *(int *)(ifr + 16);
    unsigned char sll[20];
    for (int i = 0; i < 20; i++) sll[i] = 0;
    *(u16 *)(sll + 0) = 17;
    *(u16 *)(sll + 2) = 0x0300;
    *(int *)(sll + 4) = (int)idx;
    long pf = sc3(198, 17, 3, 0);
    long br = sc3(200, pf, (long)sll, 20);
    puts_("cap pfd="); nums(pf); puts_(" idx="); nums(idx); puts_(" bind="); nums(br); puts_("\n");
    char pkt[2048];
    long got = 0;
    for (long k = 0; k < want; k++) {
        long n = sc3(63, pf, (long)pkt, 2048);
        if (n <= 0) { puts_("frame "); nums(k); puts_(" len="); nums(n); puts_("\n"); continue; }
        got++;
        puts_("frame "); nums(k); puts_(" len="); nums(n); puts_(" hdr=");
        for (int j = 0; j < 8 && j < n; j++) {
            unsigned char b = pkt[j];
            const char *hx = "0123456789abcdef";
            char h2[2]; h2[0] = hx[b >> 4]; h2[1] = hx[b & 15];
            sc3(64, 1, (long)h2, 2);
        }
        puts_("\n");
    }
    sc3(57, pf, 0, 0);
    return got;
}

__attribute__((used)) void start_c(long *p) {
    long argc = p[0];
    char **argv = (char **)&p[1];
    if (argc < 2) { puts_("usage: wlcmon2 moncap|cap|io|inject ...\n"); sc3(93, 1, 0, 0); }
    long s = sc3(198, 2, 2, 0);

    if (eq_(argv[1], "moncap")) {
        long spec = argc > 2 ? atoi_(argv[2]) : 0x1006;
        long want = argc > 3 ? atoi_(argv[3]) : 10;
        mon_on(s);
        long cr = set_chanspec(s, spec);
        puts_("chanspec="); nums(cr); puts_("\n");
        long ur = if_up(s, "radiotap0", 1);
        puts_("up="); nums(ur); puts_("\n");
        long got = cap_frames("radiotap0", want);
        puts_("got="); nums(got); puts_("\n");
        sc3(93, 0, 0, 0);
    }
    if (eq_(argv[1], "monstate")) {
        char ifr[64]; mk_ifr(ifr, "wlan0");
        int two = 2;
        struct wl_ioctl n; n.cmd = 0x613; n.buf = &two; n.len = 4; n.set = 1; n.used = 0; n.needed = 0; n.driver = 0;
        long r1 = wl_call(s, ifr, &n);
        int st = 0;
        struct wl_ioctl g; g.cmd = 107; g.buf = &st; g.len = 4; g.set = 0; g.used = 0; g.needed = 0; g.driver = 0;
        long r2 = wl_call(s, ifr, &g);
        puts_("set613="); nums(r1); puts_(" get107="); nums(r2); puts_(" val="); nums(st); puts_("\n");
        sc3(93, 0, 0, 0);
    }
    if (eq_(argv[1], "moncap2")) {
        long spec = argc > 2 ? atoi_(argv[2]) : 0x1006;
        long want = argc > 3 ? atoi_(argv[3]) : 8;
        long cr = set_chanspec(s, spec);
        puts_("chanspec="); nums(cr); puts_("\n");
        char ifr[64]; mk_ifr(ifr, "wlan0");
        int two = 2;
        struct wl_ioctl n; n.cmd = 0x613; n.buf = &two; n.len = 4; n.set = 1; n.used = 0; n.needed = 0; n.driver = 0;
        long r2 = wl_call(s, ifr, &n);
        puts_("nex_monitor="); nums(r2); puts_("\n");
        int st = 0;
        struct wl_ioctl g; g.cmd = 107; g.buf = &st; g.len = 4; g.set = 0; g.used = 0; g.needed = 0; g.driver = 0;
        long rg = wl_call(s, ifr, &g);
        puts_("get107="); nums(rg); puts_(" val="); nums(st); puts_("\n");
        int one = 1;
        struct wl_ioctl d; d.cmd = 108; d.buf = &one; d.len = 4; d.set = 1; d.used = 0; d.needed = 0; d.driver = 0;
        long rd = wl_call(s, ifr, &d);
        puts_("drv_monitor="); nums(rd); puts_("\n");
        long ur = if_up(s, "radiotap0", 1);
        puts_("up="); nums(ur); puts_("\n");
        long got = cap_frames("radiotap0", want);
        puts_("got="); nums(got); puts_("\n");
        sc3(93, 0, 0, 0);
    }
    if (eq_(argv[1], "montest")) {
        char ifr[64]; mk_ifr(ifr, "wlan0");
        for (int v = 0; v <= 3; v++) {
            int val = v;
            struct wl_ioctl n; n.cmd = 0x613; n.buf = &val; n.len = 4; n.set = 1; n.used = 0; n.needed = 0; n.driver = 0;
            long r1 = wl_call(s, ifr, &n);
            int st = -12345;
            struct wl_ioctl g; g.cmd = 107; g.buf = &st; g.len = 4; g.set = 0; g.used = 0; g.needed = 0; g.driver = 0;
            long r2 = wl_call(s, ifr, &g);
            puts_("val="); nums(val); puts_(" set="); nums(r1); puts_(" get="); nums(r2); puts_(" mon="); nums(st); puts_("\n");
        }
        sc3(93, 0, 0, 0);
    }
    if (eq_(argv[1], "nexwlan")) {
        long spec = argc > 2 ? atoi_(argv[2]) : 0x1006;
        long want = argc > 3 ? atoi_(argv[3]) : 8;
        long cr = set_chanspec(s, spec);
        puts_("chanspec="); nums(cr); puts_("\n");
        char ifr[64]; mk_ifr(ifr, "wlan0");
        int two = 2;
        struct wl_ioctl n; n.cmd = 0x613; n.buf = &two; n.len = 4; n.set = 1; n.used = 0; n.needed = 0; n.driver = 0;
        long r2 = wl_call(s, ifr, &n);
        puts_("nex_monitor="); nums(r2); puts_("\n");
        long got = cap_frames("wlan0", want);
        puts_("got="); nums(got); puts_("\n");
        sc3(93, 0, 0, 0);
    }
    if (eq_(argv[1], "mondown")) {
        long spec = argc > 2 ? atoi_(argv[2]) : 0x1006;
        long want = argc > 3 ? atoi_(argv[3]) : 8;
        long dn = if_up(s, "wlan0", 0);
        puts_("down="); nums(dn); puts_("\n");
        long cr = set_chanspec(s, spec);
        puts_("chanspec="); nums(cr); puts_("\n");
        char ifr[64]; mk_ifr(ifr, "wlan0");
        int two = 2;
        struct wl_ioctl n; n.cmd = 0x613; n.buf = &two; n.len = 4; n.set = 1; n.used = 0; n.needed = 0; n.driver = 0;
        long r2 = wl_call(s, ifr, &n);
        puts_("nex_monitor="); nums(r2); puts_("\n");
        long up = if_up(s, "wlan0", 1);
        puts_("up="); nums(up); puts_("\n");
        long got = cap_frames("wlan0", want);
        puts_("got="); nums(got); puts_("\n");
        sc3(93, 0, 0, 0);
    }
    if (eq_(argv[1], "nexall")) {
        long spec = argc > 2 ? atoi_(argv[2]) : 0x1006;
        long want = argc > 3 ? atoi_(argv[3]) : 8;
        char ifr[64]; mk_ifr(ifr, "wlan0");
        int one = 1;
        struct wl_ioctl p; p.cmd = 10; p.buf = &one; p.len = 4; p.set = 1; p.used = 0; p.needed = 0; p.driver = 0;
        puts_("promisc="); nums(wl_call(s, ifr, &p)); puts_("\n");
        struct wl_ioctl sc; sc.cmd = 116; sc.buf = &one; sc.len = 4; sc.set = 1; sc.used = 0; sc.needed = 0; sc.driver = 0;
        puts_("scansuppress="); nums(wl_call(s, ifr, &sc)); puts_("\n");
        long cr = set_chanspec(s, spec);
        puts_("chanspec="); nums(cr); puts_("\n");
        int two = 2;
        struct wl_ioctl n; n.cmd = 0x613; n.buf = &two; n.len = 4; n.set = 1; n.used = 0; n.needed = 0; n.driver = 0;
        puts_("nex_monitor="); nums(wl_call(s, ifr, &n)); puts_("\n");
        long got = cap_frames("wlan0", want);
        puts_("got="); nums(got); puts_("\n");
        sc3(93, 0, 0, 0);
    }
    if (eq_(argv[1], "monup")) {
        long spec = argc > 2 ? atoi_(argv[2]) : 0x1006;
        long up1 = if_up(s, "wlan0", 1);
        puts_("up="); nums(up1); puts_("\n");
        char ifr[64]; mk_ifr(ifr, "wlan0");
        int two = 2;
        struct wl_ioctl n; n.cmd = 0x613; n.buf = &two; n.len = 4; n.set = 1; n.used = 0; n.needed = 0; n.driver = 0;
        puts_("nex_monitor="); nums(wl_call(s, ifr, &n)); puts_("\n");
        puts_("chanspec="); nums(set_chanspec(s, spec)); puts_("\n");
        sc3(93, 0, 0, 0);
    }
    if (eq_(argv[1], "sdump")) {
        long secs = argc > 2 ? atoi_(argv[2]) : 60;
        const char *out = argc > 3 ? argv[3] : "/data/local/tmp/sam.pcap";
        long ch = argc > 4 ? atoi_(argv[4]) : 11;
        char ifr[64]; mk_ifr(ifr, "wlan0");
        long tsf[2]; tsf[0] = 1; tsf[1] = 0;
        int chv = (int)ch;
        struct wl_ioctl ci; ci.cmd = 30; ci.buf = &chv; ci.len = 4; ci.set = 1; ci.used = 0; ci.needed = 0; ci.driver = 0;
        puts_("chan1="); nums(wl_call(s, ifr, &ci)); puts_("\n");
        int one = 1;
        struct wl_ioctl d; d.cmd = 108; d.buf = &one; d.len = 4; d.set = 1; d.used = 0; d.needed = 0; d.driver = 0;
        puts_("mon="); nums(wl_call(s, ifr, &d)); puts_("\n");
        sc3(101, 0, (long)tsf, 0);
        puts_("up="); nums(if_up(s, "radiotap0", 1)); puts_("\n");
        puts_("chan2="); nums(wl_call(s, ifr, &ci)); puts_("\n");
        char cf[64]; mk_ifr(cf, "radiotap0");
        long fd0 = sc3(198, 2, 2, 0);
        sc3(29, fd0, 0x8933, (long)cf);
        long idx = *(int *)(cf + 16);
        unsigned char sll[20];
        for (int i = 0; i < 20; i++) sll[i] = 0;
        *(u16 *)(sll + 0) = 17; *(u16 *)(sll + 2) = 0x0300; *(int *)(sll + 4) = (int)idx;
        long pf = sc3(198, 17, 3, 0);
        long br = sc3(200, pf, (long)sll, 20);
        long ofd = sc4(56, -100, (long)out, 0x241, 0644);
        puts_("pfd="); nums(pf); puts_(" bind="); nums(br); puts_(" ofd="); nums(ofd); puts_("\n");
        if (ofd < 0) { sc3(93, 1, 0, 0); }
        unsigned char gh[24];
        *(int *)(gh + 0) = 0xa1b2c3d4; *(u16 *)(gh + 4) = 2; *(u16 *)(gh + 6) = 4;
        *(int *)(gh + 8) = 0; *(int *)(gh + 12) = 0; *(int *)(gh + 16) = 65535; *(int *)(gh + 20) = 127;
        sc3(64, ofd, (long)gh, 24);
        char pkt[2048]; unsigned char ph[16];
        long tbuf[2]; sc3(113, 1, (long)tbuf, 0);
        long start = tbuf[0]; long cnt = 0;
        while (1) {
            sc3(113, 1, (long)tbuf, 0);
            if (tbuf[0] - start >= secs) break;
            long n = sc3(63, pf, (long)pkt, 2048);
            if (n <= 0) continue;
            *(int *)(ph + 0) = (int)tbuf[0]; *(int *)(ph + 4) = (int)(tbuf[1] / 1000);
            *(int *)(ph + 8) = (int)n; *(int *)(ph + 12) = (int)n;
            sc3(64, ofd, (long)ph, 16);
            sc3(64, ofd, (long)pkt, n);
            cnt++;
        }
        sc3(57, ofd, 0, 0);
        puts_("frames="); nums(cnt); puts_("\n");
        int zero = 0;
        struct wl_ioctl off; off.cmd = 108; off.buf = &zero; off.len = 4; off.set = 1; off.used = 0; off.needed = 0; off.driver = 0;
        wl_call(s, ifr, &off);
        puts_("monitor off\n");
        sc3(93, 0, 0, 0);
    }
    if (eq_(argv[1], "cap")) {
        const char *ifn = argc > 2 ? argv[2] : "radiotap0";
        long want = argc > 3 ? atoi_(argv[3]) : 10;
        cap_frames(ifn, want);
        sc3(93, 0, 0, 0);
    }
    if (eq_(argv[1], "io")) {
        long cmd = argc > 2 ? atoi_(argv[2]) : 0x600;
        long setf = argc > 3 ? atoi_(argv[3]) : 0;
        long blen = argc > 4 ? atoi_(argv[4]) : 64;
        char ifr[64]; mk_ifr(ifr, "wlan0");
        char buf[512];
        for (int i = 0; i < 512; i++) buf[i] = 0;
        struct wl_ioctl io;
        io.cmd = (u32)cmd; io.buf = buf; io.len = (u32)blen; io.set = (u8)setf; io.used = 0; io.needed = 0; io.driver = 0;
        long r = wl_call(s, ifr, &io);
        puts_("ret="); nums(r); puts_(" used="); nums(io.used); puts_(" data=");
        for (int i = 0; i < 48; i++) {
            unsigned char b = (unsigned char)buf[i];
            if (b >= 32 && b < 127) { char c = (char)b; sc3(64, 1, (long)&c, 1); }
            else { const char *hx = "0123456789abcdef"; char h2[2]; h2[0] = hx[b >> 4]; h2[1] = hx[b & 15]; sc3(64, 1, (long)h2, 2); }
        }
        puts_("\n");
        sc3(93, r < 0 ? 1 : 0, 0, 0);
    }
    if (eq_(argv[1], "inject")) {
        /* inject <hex-кадр 802.11> — заголовок inject_frame: len, pad, type=0 (FW добавит radiotap) */
        const char *hex = argc > 2 ? argv[2] : "40000000ffffffffffff";
        char buf[512];
        long n = 0;
        while (hex[0] && hex[1] && n < 500) {
            int hi = hexval(hex[0]); int lo = hexval(hex[1]);
            if (hi < 0 || lo < 0) break;
            buf[4 + n] = (char)((hi << 4) | lo);
            n++; hex += 2;
        }
        long total = n + 4;
        *(u16 *)(buf + 0) = (u16)total;
        buf[2] = 0;
        buf[3] = 0;
        char ifr[64]; mk_ifr(ifr, "wlan0");
        struct wl_ioctl io;
        io.cmd = 408; io.buf = buf; io.len = (u32)total; io.set = 1; io.used = 0; io.needed = 0; io.driver = 0;
        long r = wl_call(s, ifr, &io);
        puts_("inject ret="); nums(r); puts_(" len="); nums(total); puts_("\n");
        sc3(93, r < 0 ? 1 : 0, 0, 0);
    }
    puts_("unknown mode\n");
    sc3(93, 1, 0, 0);
}
