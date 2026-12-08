/* Original synthetic adapter. The pinned C body and header are supplied
 * only at build time, outside the repository and evidence archive. */
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "srxfixup_internal.h"
#include "srxgen_isolated.inc"

int main(void)
{
    uint32_t base;
    unsigned int word_count, record_count;
    uint32_t words[32] = {0};
    elf_rel records[16] = {0};
    elf_syment *symbol = NULL;
    elf_section target = {0}, symbols = {0}, rel = {0};

    if (scanf("%" SCNx32 " %u %u", &base, &word_count, &record_count) != 3 ||
        word_count == 0 || word_count > 32 || record_count > 15)
    {
        return 2;
    }
    for (unsigned int i = 0; i < word_count; ++i)
    {
        if (scanf("%" SCNx32, &words[i]) != 1)
        {
            return 2;
        }
    }
    for (unsigned int i = 0; i < record_count; ++i)
    {
        uint32_t offset, info;
        if (scanf("%" SCNx32 " %" SCNx32, &offset, &info) != 2 ||
            (info != 250 && info != 251 && info != 6))
        {
            return 2;
        }
        records[i].rel.r_offset = offset;
        records[i].rel.r_info = info;
        records[i].type = info;
    }
    target.data = (uint8_t *)words;
    target.shr.sh_size = word_count * sizeof(words[0]);
    symbols.data = (uint8_t *)&symbol;
    rel.data = (uint8_t *)records;
    rel.shr.sh_size = record_count * sizeof(records[0]);
    rel.shr.sh_entsize = sizeof(records[0]);
    rel.info = &target;
    rel.link = &symbols;
    fixlocation_an_rel(&rel, base);
    for (unsigned int i = 0; i < word_count; ++i)
    {
        printf("%08" PRIx32 "\n", words[i]);
    }
    return 0;
}
