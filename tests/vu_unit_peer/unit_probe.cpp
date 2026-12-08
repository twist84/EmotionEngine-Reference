#include <ee_reference/primary_constraints.hpp>
#include <array>
#include <iostream>

int main()
{
    namespace ee=ee_reference;
    constexpr std::array words{0x80001efcu,0x800406bcu,0x800506bdu,
        0x800007bfu,0x8187067cu,0x81e01f7eu,0x8000033cu};
    using s=ee::e_spec_constraint;
    for (const auto unit:{ee::e_vu_unit::vu0,ee::e_vu_unit::vu1})
    {
        for (std::size_t i=0u;i<words.size();++i)
        {
            const auto row=ee::audit_vu_encoding(ee::e_domain::vu_lower,words[i],unit);
            const auto delay=ee::audit_vu_encoding(ee::e_domain::vu_lower,words[i],unit,true);
            const bool allowed=unit==ee::e_vu_unit::vu1 || i==2u || i==6u;
            const bool e_delay_forbidden=i<3u;
            const bool ok=row.decoded.instruction!=nullptr &&
                row.unit==(allowed?s::matches:s::outside) &&
                (delay.e_delay==s::outside)==e_delay_forbidden;
            std::cout << "{\"unit\":\"" << (unit==ee::e_vu_unit::vu0?"vu0":"vu1")
                << "\",\"word\":" << words[i] << ",\"available\":" << (row.unit==s::matches?"true":"false")
                << ",\"e_delay_outside\":" << (delay.e_delay==s::outside?"true":"false")
                << ",\"passed\":" << (ok?"true":"false") << "}\n";
            if (!ok)
            {
                return 1;
            }
        }
    }
    return 0;
}
