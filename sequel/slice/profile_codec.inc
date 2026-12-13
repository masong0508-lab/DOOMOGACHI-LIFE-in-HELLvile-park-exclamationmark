/* HFS1-P overlays the eight vacant 16-byte member slots in this fixed
 * two-person slice. The outer checksum covers the overlay. Restore the
 * original zero padding before checking both embedded world checksums.
 * The portable world and unrelated households never see profile bytes. */
enum { PROFILE_AT = WORLD_AT + 16 + 88 + HOOF_SLICE_PEOPLE * 16,
       PROFILE_BYTES = 64, PROFILE_DATA = HOOF_NAME + 2 * HOOF_RACES };
typedef char profile_slots_fit[(PROFILE_AT + 2 * PROFILE_BYTES ==
                               WORLD_AT + 16 + HOOF_HOME_WIRE - 4) ? 1 : -1];

static int profile_used(const HoofProfile *p)
{
    return p->name[0] || p->best[0] || p->best[1] || p->best[2];
}

static int profile_valid(const HoofProfile *p)
{
    int end=0;
    for (unsigned i=0;i<=HOOF_NAME;++i) {
        if (!p->name[i]) end=1;
        else if (end || i==HOOF_NAME || !hoof_letter(p->name[i]) || (!i && p->name[i]==' ')) return 0;
    }
    for (unsigned i=0;i<HOOF_PROFILE_FIELDS;++i)
        if (p->v[i]>=hoof_options(i) || (!p->name[0] && p->v[i])) return 0;
    return hoof_trail_available(p,p->v[HP_trail]) && p->v[HP_day] < hoof_month_days(p->v[HP_month]);
}

static int profile_write(uint8_t *out, const HoofProfile *p)
{
    memcpy(out,p->name,HOOF_NAME);
    for (unsigned i=0;i<HOOF_RACES;++i) write_le(out+HOOF_NAME+2*i,p->best[i],2);
    unsigned bit=PROFILE_DATA*8;
    for (unsigned i=0;i<HOOF_PROFILE_FIELDS;++i) {
        for (unsigned mask=1;mask<hoof_options(i);mask<<=1) {
            if (bit>=PROFILE_BYTES*8) return 0;
            if (p->v[i]&mask) out[bit>>3] |= (uint8_t)(1u<<(bit&7));
            ++bit;
        }
    }
    return 1;
}

static HoofRecordStatus profile_read(HoofProfile *p, const uint8_t *in)
{
    memcpy(p->name,in,HOOF_NAME);
    for (unsigned i=0;i<HOOF_RACES;++i) p->best[i]=(uint16_t)read_le(in+HOOF_NAME+2*i,2);
    unsigned bit=PROFILE_DATA*8;
    for (unsigned i=0;i<HOOF_PROFILE_FIELDS;++i) {
        for (unsigned mask=1;mask<hoof_options(i);mask<<=1) {
            if (bit>=PROFILE_BYTES*8) return HOOF_RECORD_DAMAGED;
            if (in[bit>>3] & (1u<<(bit&7))) p->v[i] |= (uint8_t)mask;
            ++bit;
        }
    }
    for (;bit<PROFILE_BYTES*8;++bit)
        if (in[bit>>3] & (1u<<(bit&7))) return HOOF_RECORD_UNKNOWN;
    return profile_valid(p) ? HOOF_RECORD_VALID : HOOF_RECORD_DAMAGED;
}

static int decode_profile_world(HoofSlice *s, const uint8_t *in)
{
    uint8_t world[WORLD_SIZE];
    memcpy(world,in+WORLD_AT,sizeof world);
    memset(world+PROFILE_AT-WORLD_AT,0,PROFILE_BYTES*2);
    return hoof_world_decode(&s->world,s->people,HOOF_SLICE_PEOPLE,world,sizeof world);
}
