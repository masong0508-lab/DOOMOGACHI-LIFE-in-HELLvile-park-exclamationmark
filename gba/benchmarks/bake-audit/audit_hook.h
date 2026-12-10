/* Host-only observer for the unchanged ARM ROM. Included in a scratch copy
 * of gba/harness/harness.c, after ticks()/vframes() and before run_frame(). */
#ifndef STUDIO_AUDIT_SONG_BYTES
#error Build this diagnostic with make_harness.py (it probes the GBA layout).
#endif
#define BA_OWNER 0x53424b45u
#define BA_ENTRY_BYTES 24u
#define BA_ENTRIES 40u
#define BA_PIX_PREFIX (4u + BA_ENTRIES * BA_ENTRY_BYTES + 64u)
typedef struct {
    uint32_t ret, sp, k0, k1, gen, ptr;
    unsigned top, n, valid, hit;
} BaCall;
static struct {
    uint32_t fn, ptr_addr, owner_addr, size_addr, gen_addr;
    uint32_t last_gen, last_owner;
    unsigned enabled, memo, pool, claim, depth, begin_tick, last_tick;
    unsigned calls, returns, hits, allocations, resets, fallbacks, claims;
    unsigned checked_images, max_top, max_n, max_image, frames, errors, drained_steps, entry_reprobes;
    char label[64];
    BaCall stack[8];
} ba;

static void bake_audit_error(const char *s)
{
    fprintf(stderr, "bake-audit: FAIL %s: %s (tick %u)\n", ba.label, s, (unsigned)ticks());
    ba.errors++;
    failed = 1;
}

static void bake_audit_nm(uint32_t a, char type, const char *name)
{
    (void)type;
    if (!strcmp(name, "st_bake")) ba.fn = a & ~1u;
    else if (!strcmp(name, "bake_st")) ba.ptr_addr = a;
    else if (!strcmp(name, "ss_owner")) ba.owner_addr = a;
    else if (!strcmp(name, "ss_size")) ba.size_addr = a;
    else if (!strcmp(name, "ss_gen")) ba.gen_addr = a;
}

static uint32_t ba_rd(uint32_t at) { return core->busRead32(core, at); }
static unsigned ba_half(uint32_t at) { return core->busRead16(core, at); }

static void bake_audit_claim(void)
{
    uint32_t owner = ba_rd(ba.owner_addr), gen = ba_rd(ba.gen_addr);
    if (gen != ba.last_gen && owner == BA_OWNER) ba.claims++;
    ba.last_gen = gen;
    ba.last_owner = owner;
}

/* Validate every retained image, not only the entry this call used. The
 * ARM layout is explicit: {u32 k0,k1; u16 w,h; u32 pix,uid; s16 bx,by}. */
static int bake_audit_snapshot(BaCall *f)
{
    uint32_t p, pixel, next;
    unsigned n, top, i;
    f->valid = 0;
    bake_audit_claim();
    if (ba.last_owner != BA_OWNER) return 0;
    p = ba_rd(ba.ptr_addr);
    if (p < 0x02000000u || p >= 0x02040000u || (p & 3u) ||
        ba_rd(ba.size_addr) != ba.claim || p + ba.claim > 0x02040000u) {
        bake_audit_error("scratch pointer, alignment or total claim differs from the checked layout");
        return 0;
    }
    n = ba_half(p + 2u); top = ba_half(p);
    if (n > BA_ENTRIES || top > ba.pool) {
        bake_audit_error("entry count or pixel top exceeds its allocation");
        return 0;
    }
    pixel = p + BA_PIX_PREFIX + ba.memo;
    next = pixel;
    f->hit = 0;
    for (i = 0; i < n; i++) {
        uint32_t e = p + 4u + i * BA_ENTRY_BYTES, pix = ba_rd(e + 12u);
        unsigned w = ba_half(e + 8u), h = ba_half(e + 10u);
        unsigned raw = w * h, padded = (raw + 3u) & ~3u;
        if (!w || !h || w > 1024u || h > 1024u || pix != next || (pix & 3u) ||
            padded > ba.pool || pix + padded > pixel + top || pix + padded > pixel + ba.pool) {
            bake_audit_error("retained image is incomplete, unaligned, overlapping or outside the pixel pool");
            return 0;
        }
        next += padded;
        if (raw > ba.max_image) ba.max_image = raw;
        ba.checked_images++;
        if (ba_rd(e) == f->k0 && ba_rd(e + 4u) == f->k1) f->hit = 1;
    }
    if (next != pixel + top) {
        bake_audit_error("pixel top does not equal the sum of complete aligned images");
        return 0;
    }
    if (top > ba.max_top) ba.max_top = top;
    if (n > ba.max_n) ba.max_n = n;
    f->ptr = p; f->top = top; f->n = n; f->gen = ba.last_gen; f->valid = 1;
    return 1;
}

static void bake_audit_step(void)
{
    struct ARMCore *cpu = core->cpu;
    uint32_t pc;
    /* ARMRun (the core->step implementation) handles pending events before
     * choosing its next instruction. Observe that same instruction, after
     * an event may have redirected execution into an interrupt handler. */
    while (cpu->cycles >= cpu->nextEvent) cpu->irqh.processEvents(cpu);
    pc = (uint32_t)cpu->gprs[15] - (cpu->executionMode == MODE_THUMB ? 2u : 4u);
    if (ba.depth && pc == ba.stack[ba.depth - 1u].ret &&
        (uint32_t)cpu->gprs[13] == ba.stack[ba.depth - 1u].sp) {
        BaCall before = ba.stack[--ba.depth], after = before;
        unsigned result = (unsigned)cpu->gprs[0];
        ba.returns++;
        bake_audit_snapshot(&after);
        if (result > 1u) bake_audit_error("st_bake returned neither success nor fallback");
        else if (!result) ba.fallbacks++;
        else if (!after.valid || !after.hit) bake_audit_error("successful bake has no complete retained image");
        else if (before.valid && before.gen == after.gen && before.hit) {
            ba.hits++;
            if (before.n != after.n || before.top != after.top)
                bake_audit_error("a cache hit changed allocation metadata");
        } else {
            ba.allocations++;
            if (before.valid && before.gen == after.gen) {
                if (after.n == 1u && before.n) ba.resets++;
                else if (after.n != before.n + 1u || after.top <= before.top)
                    bake_audit_error("a cache miss neither appended one image nor reset the complete pool");
            }
        }
    }
    if (pc == ba.fn) {
        BaCall *f;
        uint32_t sp = (uint32_t)cpu->gprs[13], ret = (uint32_t)cpu->gprs[14] & ~1u;
        /* core->step may process a scheduled CPU event before executing
         * the instruction just probed. Both checked ROMs start with PUSH
         * including LR: once it executes SP must change. Same SP/LR/keys
         * at this entry therefore names the same, still-unexecuted frame,
         * not a second call. Distinct/nested frames remain separate. */
        if (ba.depth && ba.stack[ba.depth - 1u].sp == sp && ba.stack[ba.depth - 1u].ret == ret) {
            f = &ba.stack[ba.depth - 1u];
            if (f->k0 != (uint32_t)cpu->gprs[0] || f->k1 != (uint32_t)cpu->gprs[1])
                bake_audit_error("re-probed call frame changed its arguments before PUSH");
            else {
                ba.entry_reprobes++;
                printf("BAKE_REPROBE tick=%u sp=%08x return=%08x\n", (unsigned)ticks(), sp, ret);
            }
            if (!failed) core->step(core);
            return;
        }
        if (ba.depth >= sizeof(ba.stack) / sizeof(ba.stack[0])) {
            bake_audit_error("unexpected nested bake depth");
            return;
        }
        f = &ba.stack[ba.depth++];
        memset(f, 0, sizeof(*f));
        f->ret = ret; f->sp = sp;
        f->k0 = (uint32_t)cpu->gprs[0]; f->k1 = (uint32_t)cpu->gprs[1];
        bake_audit_snapshot(f);
        ba.calls++;
        if (ba.last_tick != ticks()) { ba.last_tick = ticks(); ba.frames++; }
    }
    if (!failed) core->step(core);
}

static void bake_audit_run_frame(void)
{
    uint32_t start = vframes();
    unsigned guard = 0;
    while (!failed && vframes() == start) {
        bake_audit_step();
        if (++guard == 4000000u) { bake_audit_error("instruction guard before a video frame"); break; }
    }
}

static void bake_audit_run_loop(void)
{
    unsigned i;
    for (i = 0; i < 256u && !failed; i++) bake_audit_step();
}

static void bake_audit_begin(const char *label)
{
    const char *env = getenv("STUDIO_AUDIT_MEMO_BYTES");
    unsigned i;
    if (ba.enabled || !ba.fn || !ba.ptr_addr || !ba.owner_addr || !ba.size_addr || !ba.gen_addr ||
        !env || (strcmp(env, "0") && strcmp(env, "48"))) {
        bake_audit_error("missing exact nm symbols, nested window or explicit memo size 0/48");
        return;
    }
    for (i = 0; label[i]; i++) if (i >= sizeof(ba.label) - 1u ||
        !(isalnum((unsigned char)label[i]) || label[i] == '_' || label[i] == '-')) {
        bake_audit_error("invalid diagnostic label");
        return;
    }
    strcpy(ba.label, label);
    if ((ba_half(ba.fn) & 0xff00u) != 0xb500u) {
        bake_audit_error("st_bake no longer starts with the checked Thumb PUSH including LR");
        return;
    }
    ba.memo = (unsigned)atoi(env);
    ba.pool = 10752u - 64u - ba.memo - STUDIO_AUDIT_SONG_BYTES;
    ba.claim = BA_PIX_PREFIX + ba.memo + ba.pool + STUDIO_AUDIT_EZ_BYTES;
    ba.calls = ba.returns = ba.hits = ba.allocations = ba.resets = ba.fallbacks = ba.claims = 0;
    ba.checked_images = ba.max_top = ba.max_n = ba.max_image = ba.frames = ba.errors = ba.depth = ba.drained_steps = ba.entry_reprobes = 0;
    ba.begin_tick = ticks(); ba.last_tick = ~0u;
    ba.last_gen = ba_rd(ba.gen_addr); ba.last_owner = ba_rd(ba.owner_addr);
    ba.enabled = 1;
}

static void bake_audit_end(void)
{
    if (!ba.enabled) { bake_audit_error("window ended without a matching begin"); return; }
    /* The mailbox tick can advance before the current draw call returns.
     * Finish only calls already observed at this boundary, with unchanged
     * keys/ROM and a bounded instruction budget. Their returns still run
     * the full metadata checks above; a missing return is still fatal. */
    while (ba.depth && !failed && ba.drained_steps < 1000000u) {
        bake_audit_step();
        ba.drained_steps++;
    }
    if (ba.depth && !failed) {
        struct ARMCore *cpu = core->cpu;
        BaCall *f = &ba.stack[ba.depth - 1u];
        fprintf(stderr, "BAKE_PENDING depth=%u entry_sp=%08x return=%08x current_sp=%08x current_pc=%08x\n",
                ba.depth, f->sp, f->ret, (uint32_t)cpu->gprs[13], (uint32_t)cpu->gprs[15]);
        bake_audit_error("in-flight bake did not return within the closing instruction budget");
    }
    if (!ba.calls || ba.returns != ba.calls || ba.depth || !ba.checked_images || !ba.frames)
        bake_audit_error("missing entry, return, frame or image-bounds observations");
    printf("BAKE_AUDIT {\"window\":\"%s\",\"memo_bytes\":%u,\"pool_bytes\":%u,\"claim_bytes\":%u,"
           "\"first_tick\":%u,\"last_tick\":%u,\"frames_with_calls\":%u,\"calls\":%u,\"returns\":%u,"
           "\"hits\":%u,\"allocations\":%u,\"pool_resets\":%u,\"fallbacks\":%u,\"studio_claims\":%u,"
           "\"images_checked\":%u,\"max_top\":%u,\"max_entries\":%u,\"max_image_pixels\":%u,\"closing_instructions\":%u,\"entry_reprobes\":%u,\"errors\":%u}\n",
           ba.label, ba.memo, ba.pool, ba.claim, ba.begin_tick, (unsigned)ticks(), ba.frames,
           ba.calls, ba.returns, ba.hits, ba.allocations, ba.resets, ba.fallbacks, ba.claims,
           ba.checked_images, ba.max_top, ba.max_n, ba.max_image, ba.drained_steps, ba.entry_reprobes, ba.errors);
    ba.enabled = 0;
}
