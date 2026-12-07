#include "rabbitizer.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char** argv)
{
    const bool context = argc == 2 && strcmp(argv[1], "--context") == 0;
    const bool force_render = argc == 2 && strcmp(argv[1], "--force-render") == 0;
    if (argc != 1 && !context && !force_render)
    {
        return 5;
    }
    RabbitizerConfig_Cfg.pseudos.enablePseudos = false;
    RabbitizerConfig_Cfg.regNames.namedRegisters = false;
    RabbitizerConfig_Cfg.toolchainTweaks.gnuMode = true;
    RabbitizerConfig_Cfg.toolchainTweaks.r5900ProdgSnAsInvertedRegs = false;
    RabbitizerConfig_Cfg.misc.unknownInstrComment = false;
    uint32_t word = 0;
    size_t count = 0;
    int read_status = 0;
    for (; (read_status = scanf("%" SCNx32, &word)) == 1; )
    {
        if (++count > 65536u)
        {
            return 1;
        }
        RabbitizerInstruction ins;
        RabbitizerInstructionR5900_init(&ins, word, 0x00100000u);
        RabbitizerInstructionR5900_processUniqueId(&ins);
        const bool implemented = RabbitizerInstruction_isImplemented(&ins);
        const bool valid = RabbitizerInstruction_isValid(&ins);
        const char* name = implemented ?
            RabbitizerInstrId_getOpcodeName(ins.uniqueId) : "-";
        if (context)
        {
            printf("%08" PRIx32 "\t",word);
            if (implemented)
            {
                const RabbitizerInstrDescriptor* d = ins.descriptor;
                printf("%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d",
                    RabbitizerInstrDescriptor_doesLoad(d),
                    RabbitizerInstrDescriptor_doesStore(d),
                    RabbitizerInstrDescriptor_doesDereference(d),
                    RabbitizerInstrDescriptor_isBranch(d),
                    RabbitizerInstrDescriptor_isBranchLikely(d),
                    RabbitizerInstrDescriptor_isJump(d),
                    RabbitizerInstrDescriptor_doesLink(d),
                    RabbitizerInstruction_hasDelaySlot(&ins),
                    RabbitizerInstrDescriptor_readsRs(d),
                    RabbitizerInstrDescriptor_readsRt(d),
                    RabbitizerInstrDescriptor_readsRd(d),
                    RabbitizerInstrDescriptor_modifiesRs(d),
                    RabbitizerInstrDescriptor_modifiesRt(d),
                    RabbitizerInstrDescriptor_modifiesRd(d),
                    RabbitizerInstrDescriptor_isTrap(d));
            }
            else
            {
                putchar('-');
            }
            putchar('\n');
            RabbitizerInstructionR5900_destroy(&ins);
            continue;
        }
        if (force_render)
        {
            // Override rendering policy only; invalid words still render as data.
            RAB_INSTR_FLAGS_SET_r5900DisasmAsData(&ins, RAB_TRINARY_VAL_FALSE);
        }
        const size_t size = RabbitizerInstruction_getSizeForBuffer(&ins, 0u, 0);
        if (size > 4096u)
        {
            return 2;
        }
        char* buffer = malloc(size + 1u);
        if (!buffer)
        {
            return 3;
        }
        RabbitizerInstruction_disassemble(&ins,buffer,NULL,0u,0);
        printf("%08" PRIx32 "\t%d\t%d\t%s\t",word,implemented,valid,name);
        // Preserve text without ambiguous TSV escaping.
        for (const unsigned char* p = (const unsigned char*)buffer; *p; ++p)
        {
            printf("%02x",(unsigned)*p);
        }
        putchar('\n');
        free(buffer);
        RabbitizerInstructionR5900_destroy(&ins);
    }
    return read_status == EOF && !ferror(stdin) && !ferror(stdout) && count != 0u ? 0 : 4;
}
