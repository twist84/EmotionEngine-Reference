/* Original control-flow and C aggregate-return probes. */
extern unsigned probe_case_a(unsigned);
extern unsigned probe_case_b(unsigned);
extern unsigned probe_case_c(unsigned);
extern unsigned probe_case_d(unsigned);
extern unsigned probe_case_e(unsigned);
extern unsigned probe_case_f(unsigned);
extern unsigned probe_case_g(unsigned);
extern unsigned probe_case_h(unsigned);
extern unsigned probe_case_other(unsigned);

unsigned probe_dense_switch(unsigned selector, unsigned value)
{
    switch (selector)
    {
    case 0: return probe_case_a(value);
    case 1: return probe_case_b(value);
    case 2: return probe_case_c(value);
    case 3: return probe_case_d(value);
    case 4: return probe_case_e(value);
    case 5: return probe_case_f(value);
    case 6: return probe_case_g(value);
    case 7: return probe_case_h(value);
    default: return probe_case_other(value);
    }
}

unsigned probe_sparse_switch(unsigned selector, unsigned value)
{
    switch (selector)
    {
    case 0: return probe_case_a(value);
    case 17: return probe_case_b(value);
    case 129: return probe_case_c(value);
    case 513: return probe_case_d(value);
    case 1025: return probe_case_e(value);
    case 4097: return probe_case_f(value);
    case 8193: return probe_case_g(value);
    case 32769: return probe_case_h(value);
    default: return probe_case_other(value);
    }
}

struct s_probe_pair
{
    unsigned first, second;
};

struct s_probe_large
{
    unsigned words[5];
};

struct s_probe_pair probe_small_return(unsigned value)
{
    struct s_probe_pair result;
    result.first = value;
    result.second = value + 3u;
    return result;
}

struct s_probe_large probe_large_return(unsigned value)
{
    struct s_probe_large result;
    unsigned i;
    for (i = 0; i < 5; ++i)
    {
        result.words[i] = value + i;
    }
    return result;
}
