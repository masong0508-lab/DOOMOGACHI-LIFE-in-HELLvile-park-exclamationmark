/* Minimal host self-check of allocation/hit classification and fail-closed
 * bounds rejection. The actual ARM audit is performed by run_pair.py. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <assert.h>
#define MODE_THUMB 1
#define MODE_ARM 0
#define STUDIO_AUDIT_SONG_BYTES 864
#define STUDIO_AUDIT_EZ_BYTES 1376
struct ARMCore {
    int32_t gprs[16]; int executionMode;
    int32_t cycles, nextEvent;
    struct { void (*processEvents)(struct ARMCore *); } irqh;
};
struct mCore {
    void *cpu;
    uint32_t (*busRead32)(struct mCore *, uint32_t);
    uint16_t (*busRead16)(struct mCore *, uint32_t);
    void (*step)(struct mCore *);
};
static struct mCore *core;
static int failed;
static uint32_t ticks(void) { return 10; }
static uint32_t vframes(void) { return 10; }
#include "audit_hook.h"
static uint8_t ram[0x40000];
static uint32_t read32(struct mCore *c, uint32_t at)
{
    uint32_t v; (void)c; assert(at >= 0x02000000u && at < 0x0203fffdu);
    memcpy(&v, ram + at - 0x02000000u, sizeof(v)); return v;
}
static uint16_t read16(struct mCore *c, uint32_t at)
{
    uint16_t v; (void)c;
    if (at == ba.fn) return 0xb5f0;
    assert(at >= 0x02000000u && at < 0x0203ffffu);
    memcpy(&v, ram + at - 0x02000000u, sizeof(v)); return v;
}
static void write32(uint32_t at, uint32_t v) { memcpy(ram + at - 0x02000000u, &v, 4); }
static void write16(uint32_t at, uint16_t v) { memcpy(ram + at - 0x02000000u, &v, 2); }
static unsigned return_after;
static unsigned events_seen;
static void service_event(struct ARMCore *cpu)
{
    events_seen++;
    cpu->nextEvent = 100;
    cpu->executionMode = MODE_ARM;
    cpu->gprs[15] = 0x00000004;
}
static void step(struct mCore *c)
{
    struct ARMCore *cpu = c->cpu;
    cpu->gprs[15] += 2;
    if (return_after && --return_after == 0) { cpu->gprs[15] = 0x08123402; cpu->gprs[0] = 1; }
}
static void enter(struct ARMCore *cpu)
{
    cpu->gprs[15] = (int32_t)ba.fn + 2; cpu->gprs[14] = 0x08123401;
    cpu->gprs[0] = 7; cpu->gprs[1] = 9;
    bake_audit_step();
}
static void leave(struct ARMCore *cpu)
{
    cpu->gprs[15] = 0x08123402; cpu->gprs[0] = 1;
    bake_audit_step();
}
int main(void)
{
    struct ARMCore cpu = { .executionMode = MODE_THUMB, .nextEvent = 1,
                           .irqh = { .processEvents = service_event } };
    struct mCore machine = { &cpu, read32, read16, step };
    uint32_t p = 0x02001000u, e = p + 4u;
    core = &machine;
    (void)bake_audit_run_frame; (void)bake_audit_run_loop;
    bake_audit_nm(0x08100000u, 'T', "st_bake");
    bake_audit_nm(0x02000000u, 'b', "bake_st");
    bake_audit_nm(0x02000004u, 'b', "ss_owner");
    bake_audit_nm(0x02000008u, 'b', "ss_size");
    bake_audit_nm(0x0200000cu, 'b', "ss_gen");
    write32(ba.ptr_addr, p); write32(ba.owner_addr, BA_OWNER);
    write32(ba.gen_addr, 1); write32(ba.size_addr, 12228);
    assert(setenv("STUDIO_AUDIT_MEMO_BYTES", "48", 1) == 0);
    bake_audit_begin("self_check");
    assert(ba.pool == 9776 && ba.claim == 12228);
    enter(&cpu);
    write16(p, 16); write16(p + 2u, 1);
    write32(e, 7); write32(e + 4u, 9); write16(e + 8u, 4); write16(e + 10u, 4);
    write32(e + 12u, p + BA_PIX_PREFIX + 48); write32(e + 16u, 1);
    leave(&cpu);
    enter(&cpu); leave(&cpu);
    assert(!failed && ba.calls == 2 && ba.returns == 2 && ba.allocations == 1 && ba.hits == 1);
    bake_audit_end();
    bake_audit_begin("event_before_probed_instruction");
    cpu.cycles = cpu.nextEvent;
    enter(&cpu);
    assert(events_seen == 1 && ba.calls == 0);       /* IRQ runs before the entry's PUSH */
    cpu.executionMode = MODE_THUMB;
    enter(&cpu); leave(&cpu);
    bake_audit_end();
    assert(!failed && ba.calls == 1 && ba.returns == 1 && ba.hits == 1);
    bake_audit_begin("same_entry_sampled_twice");
    enter(&cpu); enter(&cpu); leave(&cpu);
    bake_audit_end();
    assert(!failed && ba.calls == 1 && ba.returns == 1 && ba.hits == 1 && ba.entry_reprobes == 1);
    bake_audit_begin("pending_return_at_boundary");
    enter(&cpu);
    return_after = 3;
    bake_audit_end();
    assert(!failed && ba.calls == 1 && ba.returns == 1 && ba.hits == 1 && ba.drained_steps == 4);
    bake_audit_begin("expected_bad_bounds");
    write32(e + 12u, p + BA_PIX_PREFIX + 48 + ba.pool - 4);
    enter(&cpu);
    assert(failed && ba.errors == 1);
    puts("observer self-check passed: allocation, hit, event-before-instruction, identical-frame re-probe, bounded pending return and invalid-image rejection");
    return 0;
}
