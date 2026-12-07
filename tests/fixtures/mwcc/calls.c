/* Original source-only probes; no target SDK headers or game data. */
volatile unsigned g_probe_sink;
extern void probe_external_touch(unsigned value);
extern unsigned probe_external_consume(unsigned value);
extern unsigned probe_external_buffer(volatile unsigned char* bytes, unsigned size);

static void probe_local_touch(unsigned value)
{
    g_probe_sink = value;
}

unsigned probe_known_call(unsigned value)
{
    probe_local_touch(value);
    return probe_external_consume(value) + g_probe_sink;
}

unsigned probe_unknown_call(unsigned value)
{
    probe_external_touch(value);
    return probe_external_consume(value) + g_probe_sink;
}

unsigned probe_leaf_frame(unsigned value)
{
    volatile unsigned char bytes[32];
    bytes[0] = (unsigned char)value;
    bytes[31] = (unsigned char)(value >> 8);
    return (unsigned)bytes[0] + (unsigned)bytes[31];
}

unsigned probe_nonleaf_frame(unsigned value)
{
    volatile unsigned char bytes[32];
    unsigned i;
    for (i = 0; i < 32; ++i)
    {
        bytes[i] = (unsigned char)(value + i);
    }
    return probe_external_buffer(bytes, 32) + (unsigned)bytes[0];
}
