// Original C++98-compatible dispatch, adjustment and initialization probes.
extern "C" unsigned probe_initial_value();

class c_left
{
public:
    c_left(unsigned value);
    virtual unsigned evaluate(unsigned value) const;
protected:
    unsigned m_left;
};

class c_right
{
public:
    c_right(unsigned value);
    virtual unsigned evaluate(unsigned value) const;
protected:
    unsigned m_right;
};

class c_combined : public c_left, public c_right
{
public:
    c_combined(unsigned value);
    virtual unsigned evaluate(unsigned value) const;
};

c_left::c_left(unsigned value) : m_left(value) {}
c_right::c_right(unsigned value) : m_right(value) {}
c_combined::c_combined(unsigned value) : c_left(value), c_right(value + 1u) {}

unsigned c_left::evaluate(unsigned value) const
{
    return m_left + value;
}

unsigned c_right::evaluate(unsigned value) const
{
    return m_right + value;
}

unsigned c_combined::evaluate(unsigned value) const
{
    return m_left + m_right + value;
}

extern "C" unsigned probe_virtual_left(const c_left* receiver, unsigned value)
{
    return receiver->evaluate(value);
}

extern "C" unsigned probe_virtual_right(const c_right* receiver, unsigned value)
{
    return receiver->evaluate(value);
}

extern "C" c_right* probe_adjust_base(c_combined* receiver)
{
    return receiver;
}

// Dynamic initialization is intentional; the object file need not link.
c_combined g_probe_object(probe_initial_value());

extern "C" const c_right* probe_global_base()
{
    return &g_probe_object;
}
