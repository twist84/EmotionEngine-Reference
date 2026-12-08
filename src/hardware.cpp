#include "cli_output.hpp"

#include <ee_reference/primary_hardware_json.hpp>
#include <ee_reference/vu_capture_json.hpp>
#include <ee_reference/vu_uploads.hpp>
#include <ee_reference/vu_flow_json.hpp>
#include <ee_reference/vutrace.hpp>

#include <fstream>
#include <vector>
#include <set>

#include <charconv>
#include <iostream>
#include <limits>
#include <system_error>

namespace ee = ee_reference;
namespace d = ee_reference::devices;

namespace
{
template<typename t_number>
bool parse(std::string_view text, t_number& value)
{
    int base = 10;
    if (text.starts_with("0x") || text.starts_with("0X"))
    {
        text.remove_prefix(2);
        base = 16;
    }
    if (text.empty())
    {
        return false;
    }
    const auto result = std::from_chars(text.data(), text.data() + text.size(), value, base);
    return result.ec == std::errc{} && result.ptr == text.data() + text.size();
}

void fields(const ee::s_register_layout* layout, ee::s_u128 value)
{
    if (!layout)
    {
        std::cout << "layout=unavailable\n";
        return;
    }
    std::cout << "layout=" << layout->source << ':' << layout->name << '\n';
    for (const auto& field : ee::register_fields(*layout))
    {
        if (const auto extracted = ee::extract_register_field(value, field))
        {
            std::cout << "  " << field.name << '=' << *extracted << " (0x"
                      << std::hex << *extracted << std::dec << ")\n";
        }
    }
}

int usage()
{
    std::cerr << "Usage: ee-hw [--json] dma|gif LOW64 HIGH64\n"
              << "       ee-hw --json primary-inventory\n"
              << "       ee-hw vif WORD [CL WL]\n"
              << "       ee-hw gs-ad ID VALUE | gs-priv ADDRESS VALUE\n"
              << "       ee-hw ipu WORD | timer WORD | mmio ADDRESS\n"
              << "       ee-hw sif WORD0 WORD1 WORD2 WORD3\n"
              << "       ee-hw layout SOURCE NAME LOW64 [HIGH64]\n"
              << "       ee-hw vif-stream FILE [CL WL] | gif-stream FILE\n"
              << "       ee-hw dma-chain FILE BASE TADR [TIE]\n"
              << "       ee-hw mpg-stream|mpg-launches FILE vu0|vu1 [CL WL]\n"
              << "       ee-hw mpg-flow FILE vu0|vu1 [CL WL]\n"
              << "       ee-hw vu-flow FILE vu0|vu1 BASE ENTRY\n"
              << "       ee-hw vutrace FILE\n"
              << "--json supports dma, gif, vif, dma-chain, vif-stream, gif-stream,\n"
              << "       gs-ad, gs-priv, layout, ipu, sif, timer, mmio, mpg-stream, mpg-launches,\n"
              << "       vutrace, vutrace-images (streams use JSON Lines).\n"
              << "All numbers decimal or 0x-prefixed; raw low word precedes high word.\n";
    return 2;
}

std::optional<std::vector<std::uint8_t>> read_capture(const char* path)
{
    constexpr std::uint64_t max_bytes = 64ULL * 1024ULL * 1024ULL;
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    if (!input)
    {
        std::cerr << "error: cannot open stream\n";
        return std::nullopt;
    }
    const auto end = input.tellg();
    if (end < std::streampos{0} ||
        static_cast<std::uint64_t>(static_cast<std::streamoff>(end)) > max_bytes)
    {
        std::cerr << "error: invalid size or stream exceeds 64 MiB\n";
        return std::nullopt;
    }
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(static_cast<std::streamoff>(end)));
    input.seekg(0);
    if (!input || (!bytes.empty() &&
        !input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()))))
    {
        std::cerr << "error: cannot read stream\n";
        return std::nullopt;
    }
    return bytes;
}

int inspect_dma_chain(const char* path, std::uint32_t base, std::uint32_t tadr, bool tie, bool json)
{
    const auto bytes = read_capture(path);
    if (!bytes)
    {
        return 1;
    }
    constexpr std::size_t max_entries = 65536;
    d::s_dma_stack stack{};
    std::set<std::array<std::uint32_t, 4>> visited;
    for (std::size_t count = 0; count < max_entries; ++count)
    {
        // Include live return addresses in the identity: the same tag may
        // legitimately be reached under different CALL contexts.
        const std::array<std::uint32_t, 4> key{tadr, stack.size,
            stack.size > 0 ? stack.addresses[0] : 0u,
            stack.size > 1 ? stack.addresses[1] : 0u};
        if (!visited.insert(key).second)
        {
            std::cerr << "error: repeated DMA chain state\n";
            return 1;
        }
        const auto entry = d::read_dma_capture_entry(*bytes, base, tadr, stack, tie);
        if (!entry)
        {
            std::cerr << "error: " << d::dma_capture_error_name(entry.error().code);
            if (entry.error().step_error)
            {
                std::cerr << ": " << d::dma_error_name(*entry.error().step_error);
            }
            std::cerr << '\n';
            return 1;
        }
        if (json)
        {
            d::write_dma_entry_json(std::cout, *entry, base, tie);
        }
        else
        {
            std::cout << "tadr=0x" << std::hex << entry->tadr
                      << " tag=" << entry->tag.kind()->name
                      << " payload_address=0x" << entry->step.payload_address
                      << std::dec << " qwc=" << entry->tag.qwc
                      << " terminal=" << entry->step.terminal
                      << " stall_control=" << entry->step.stall_control << '\n';
        }
        if (entry->step.terminal)
        {
            if (json)
            {
                d::write_stream_summary_json(std::cout, "dma-chain", count + 1);
            }
            else
            {
                std::cout << "entries=" << count + 1 << '\n';
            }
            return std::cout ? 0 : 1;
        }
        if (!entry->step.next_tag)
        {
            std::cerr << "error: missing next tag\n";
            return 1;
        }
        stack = entry->step.stack;
        tadr = *entry->step.next_tag;
    }
    std::cerr << "error: DMA chain entry limit exceeded\n";
    return 1;
}

int inspect_stream(const char* path, bool vif, std::optional<d::s_vif_cycle> cycle, bool json)
{
    const auto capture = read_capture(path);
    if (!capture)
    {
        return 1;
    }
    const auto& bytes = *capture;
    constexpr std::size_t max_entries = 1000000;
    std::size_t count = 0;
    for (std::size_t offset = 0; offset < bytes.size();)
    {
        if (count++ >= max_entries)
        {
            std::cerr << "error: stream entry limit exceeded\n";
            return 1;
        }
        if (vif)
        {
            const auto entry = d::read_vif_entry(bytes, offset, cycle);
            if (!entry)
            {
                std::cerr << "error: offset=" << offset << ' ' << d::stream_error_name(entry.error()) << '\n';
                return 1;
            }
            if (json)
            {
                d::write_vif_entry_json(std::cout, *entry, cycle);
            }
            else
            {
                const auto* kind = entry->code.kind();
                const auto* unpack = entry->code.unpack();
                std::cout << "offset=" << offset << " command="
                          << (unpack ? "UNPACK" : kind ? kind->name : "unknown")
                          << " raw=0x" << std::hex << entry->code.raw << std::dec
                          << " payload_words=" << entry->payload.words
                          << " next_offset=" << entry->next_offset << '\n';
            }
            cycle = entry->next_cycle;
            offset = entry->next_offset;
        }
        else
        {
            const auto entry = d::read_gif_entry(bytes, offset);
            if (!entry)
            {
                std::cerr << "error: offset=" << offset << ' ' << d::stream_error_name(entry.error()) << '\n';
                return 1;
            }
            if (json)
            {
                d::write_gif_entry_json(std::cout, *entry);
            }
            else
            {
                std::cout << "offset=" << offset << " format=" << entry->tag.kind()->name
                          << " nloop=" << entry->tag.nloop << " eop=" << entry->tag.eop
                          << " payload_qwords=" << entry->payload_qwords
                          << " next_offset=" << entry->next_offset << '\n';
            }
            offset = entry->next_offset;
        }
    }
    if (json)
    {
        d::write_stream_summary_json(std::cout, vif ? "vif-stream" : "gif-stream", count);
    }
    else
    {
        std::cout << "entries=" << count << '\n';
    }
    return std::cout ? 0 : 1;
}

int inspect_mpg_flow(const char* path, ee::e_vu_unit unit, std::optional<d::s_vif_cycle> cycle)
{
    const auto bytes = read_capture(path);
    if (!bytes)
    {
        return 1;
    }
    std::size_t budget = 65536;
    const auto result = d::observe_mpg(*bytes, unit,
        [&](const d::s_mpg_launch& launch, const d::s_mpg_image& image)
        {
            if (image.launch_markers > 4096)
            {
                return false;
            }
            if (!launch.candidate_pc)
            {
                std::cout << "{\"kind\":\"vu_flow_unresolved_launch\",\"interchange_version\":"
                          << ee::interchange_version << ",\"launch_offset\":" << launch.command_offset
                          << ",\"reason\":\"mscnt_requires_tpc\"}\n";
                return static_cast<bool>(std::cout);
            }
            const auto graph = ee::analysis::inspect_vu_flow(image, *launch.candidate_pc, budget);
            if (!graph)
            {
                return false;
            }
            budget -= graph->nodes.size();
            ee::analysis::write_vu_flow_json(std::cout, *graph, launch.command_offset);
            return static_cast<bool>(std::cout);
        }, cycle);
    if (!result)
    {
        std::cerr << "error: MPG flow inspection stopped at offset=" << result.error().offset << '\n';
        return 1;
    }
    return 0;
}

int inspect_mpg(const char* path, ee::e_vu_unit unit, std::optional<d::s_vif_cycle> cycle, bool launches, bool json)
{
    const auto bytes = read_capture(path);
    if (!bytes)
    {
        return 1;
    }
    constexpr std::size_t max_launch_pairs = 1048576;
    std::size_t remaining_pairs = max_launch_pairs;
    const auto image = launches ? d::observe_mpg(*bytes, unit,
        [&](const d::s_mpg_launch& launch, const d::s_mpg_image& current)
        {
            if (current.launch_markers > 4096)
            {
                return false;
            }
            if (json)
            {
                if (current.known_pairs > remaining_pairs)
                {
                    return false;
                }
                remaining_pairs -= current.known_pairs;
                d::write_mpg_launch_json(std::cout, launch, current);
                return static_cast<bool>(std::cout);
            }
            std::cout << "launch_offset=" << launch.command_offset
                      << " command=" << launch.code.kind()->name
                      << " immediate=0x" << std::hex << launch.code.immediate;
            if (launch.candidate_pc)
            {
                std::cout << " candidate_pc=0x" << *launch.candidate_pc
                          << " entry_known=" << (current.at_pc(*launch.candidate_pc) != nullptr);
            }
            else
            {
                std::cout << " candidate_pc=unknown";
            }
            std::cout << " sparse_fnv1a64=0x" << d::mpg_fingerprint(current)
                      << std::dec << " known_pairs=" << current.known_pairs << '\n';
            return true;
        }, cycle) : d::reconstruct_mpg(*bytes, unit, cycle);
    if (!image)
    {
        std::cerr << "error: offset=" << image.error().offset << ' ';
        if (image.error().framing_error)
        {
            std::cerr << d::stream_error_name(*image.error().framing_error);
        }
        else
        {
            std::cerr << (image.error().code == d::e_mpg_error::observer_stopped ?
                "launch marker/output limit exceeded or write failed" : "command limit exceeded");
        }
        std::cerr << '\n';
        return 1;
    }
    if (json)
    {
        d::write_mpg_image_json(std::cout, *image);
        if (launches)
        {
            d::write_stream_summary_json(std::cout, "mpg-launches", image->launch_markers);
        }
        return std::cout ? 0 : 1;
    }
    std::cout << "static_mpg_image unit=" << (unit == ee::e_vu_unit::vu0 ? "vu0" : "vu1")
              << " commands=" << image->commands << " uploads=" << image->uploads
              << " known_pairs=" << image->known_pairs << " written_pairs=" << image->written_pairs
              << " overwritten_pairs=" << image->overwritten_pairs
              << " launch_markers=" << image->launch_markers << '\n';
    for (std::size_t i = 0; i < image->slots.size(); ++i)
    {
        if (const auto& slot = image->slots[i])
        {
            std::cout << "pc=0x" << std::hex << i * 8
                      << " lower=0x" << slot->lower << " upper=0x" << slot->upper
                      << std::dec << " command_offset=" << slot->command_offset
                      << " payload_offset=" << slot->payload_offset
                      << " writes=" << slot->writes << '\n';
        }
    }
    return 0;
}

int inspect_vutrace(const char* path, bool json, bool code_images = false)
{
    const auto bytes = read_capture(path);
    if (!bytes)
    {
        return 1;
    }
    auto reader = d::c_vutrace_reader::open(*bytes);
    if (!reader)
    {
        std::cerr << "error: " << d::vutrace_error_name(reader.error().code) << '\n';
        return 1;
    }
    constexpr std::size_t max_snapshots = 1000000;
    constexpr std::size_t max_code_images = 4096;
    std::size_t count = 0, images = 0;
    std::array<std::uint8_t, d::vutrace_memory_size> last_code{};
    for (;;)
    {
        const auto next = reader->next();
        if (!next)
        {
            std::cerr << "error: offset=" << reader->snapshot().packet_offset
                      << " packet_error_offset=" << next.error().offset << ' '
                      << d::vutrace_error_name(next.error().code) << '\n';
            return 1;
        }
        if (!*next)
        {
            break;
        }
        if (count++ >= max_snapshots)
        {
            std::cerr << "error: snapshot limit exceeded\n";
            return 1;
        }
        const auto& snapshot = reader->snapshot();
        if (json)
        {
            if (code_images && (images == 0 || last_code != snapshot.code))
            {
                if (images >= max_code_images)
                {
                    std::cerr << "error: trace code image limit exceeded\n";
                    return 1;
                }
                d::write_vutrace_code_json(std::cout, snapshot, images++);
                last_code = snapshot.code;
            }
            d::write_vutrace_snapshot_json(std::cout, snapshot,
                code_images ? std::optional<std::size_t>{images - 1} : std::nullopt);
            if (!std::cout)
            {
                return 1;
            }
            continue;
        }
        const auto pc = snapshot.pc();
        const auto pair = ee::decode_vu_pair(d::detail::stream_u32(snapshot.code, pc),
                                            d::detail::stream_u32(snapshot.code, pc + 4));
        std::cout << "snapshot=" << snapshot.index << " pc=0x" << std::hex << pc
                  << " lower=0x" << pair.lower.raw << " upper=0x" << pair.upper.raw << std::dec;
        if (snapshot.load)
        {
            std::cout << " load_address=0x" << std::hex << snapshot.load->address
                      << std::dec << " load_size=" << snapshot.load->size;
        }
        if (snapshot.store)
        {
            std::cout << " store_address=0x" << std::hex << snapshot.store->address
                      << std::dec << " store_size=" << snapshot.store->size;
        }
        std::cout << '\n';
    }
    if (json)
    {
        d::write_stream_summary_json(std::cout, code_images ? "vutrace-images" : "vutrace", count);
    }
    else
    {
        std::cout << "snapshots=" << count << '\n';
    }
    return std::cout ? 0 : 1;
}

int inspect_mmio(std::uint32_t address)
{
    const auto* reg = ee::find_mmio(address);
    const auto* policy = d::find_mmio_policy(address);
    const auto* privileged = d::find_gs_privileged(address);
    if (reg)
    {
        std::cout << "register=" << reg->name << '\n';
    }
    if (privileged)
    {
        std::cout << "gs_privileged=" << privileged->name << '\n';
    }
    if (policy)
    {
        std::cout << "observed_policy=" << policy->policy << " width_bytes=" << policy->width_bytes << '\n';
        if (policy->mask)
        {
            std::cout << "mask=0x" << std::hex << *policy->mask << std::dec << '\n';
        }
        for (const auto& field : d::mmio_policy_fields(*policy))
        {
            std::cout << "  mask=0x" << std::hex << field.mask << std::dec
                      << " policy=" << field.policy << '\n';
        }
        if (!policy->notes.empty())
        {
            std::cout << policy->notes << '\n';
        }
    }
    for (const auto& mailbox : d::all_sif_mailboxes())
    {
        if (address == mailbox.ee_address || address == mailbox.iop_address)
        {
            std::cout << "sif_mailbox=" << mailbox.name << " side="
                      << (address == mailbox.ee_address ? "ee" : "iop")
                      << " observed_write="
                      << (address == mailbox.ee_address ? mailbox.ee_write : mailbox.iop_write) << '\n';
            return 0;
        }
    }
    if (!reg && !policy && !privileged)
    {
        std::cout << "register=unknown\n";
    }
    return 0;
}
}

static int run_cli(int argc, char** argv)
{
    if (argc < 2)
    {
        return usage();
    }
    const bool json = std::string_view{argv[1]} == "--json";
    if (json)
    {
        --argc;
        ++argv;
        if (argc < 2)
        {
            return usage();
        }
    }
    const std::string_view mode = argv[1];
    if (mode == "primary-inventory")
    {
        if (!json || argc != 2)
        {
            return usage();
        }
        d::write_primary_hardware_inventory_json(std::cout);
        return std::cout ? 0 : 1;
    }
    if (json && mode != "dma" && mode != "gif" && mode != "vif" &&
        mode != "dma-chain" && mode != "vif-stream" && mode != "gif-stream" &&
        mode != "gs-ad" && mode != "gs-priv" && mode != "layout" &&
        mode != "ipu" && mode != "sif" && mode != "timer" && mode != "mmio" &&
        mode != "mpg-stream" && mode != "mpg-launches" && mode != "vutrace" && mode != "vutrace-images")
    {
        return usage();
    }
    std::uint32_t word = 0;
    if (mode == "vutrace-images")
    {
        return argc == 3 && json ? inspect_vutrace(argv[2], true, true) : usage();
    }
    if (mode == "vutrace")
    {
        return argc == 3 ? inspect_vutrace(argv[2], json) : usage();
    }
    if (mode == "vu-flow")
    {
        std::uint32_t base = 0, entry = 0;
        if (argc != 6 || !parse(argv[4], base) || !parse(argv[5], entry))
        {
            return usage();
        }
        const std::string_view unit = argv[3];
        if (unit != "vu0" && unit != "vu1")
        {
            return usage();
        }
        const auto bytes = read_capture(argv[2]);
        if (!bytes)
        {
            return 1;
        }
        const auto graph = ee::analysis::inspect_vu_bytes(*bytes,
            unit == "vu0" ? ee::e_vu_unit::vu0 : ee::e_vu_unit::vu1, base, entry);
        if (!graph)
        {
            std::cerr << "error: invalid VU image, entry or node limit\n";
            return 1;
        }
        ee::analysis::write_vu_flow_json(std::cout, *graph);
        return std::cout ? 0 : 1;
    }
    if (mode == "mpg-stream" || mode == "mpg-launches" || mode == "mpg-flow")
    {
        if (argc != 4 && argc != 6)
        {
            return usage();
        }
        const std::string_view unit = argv[3];
        if (unit != "vu0" && unit != "vu1")
        {
            return usage();
        }
        std::optional<d::s_vif_cycle> cycle;
        if (argc == 6)
        {
            d::s_vif_cycle initial{};
            if (!parse(argv[4], initial.cl) || !parse(argv[5], initial.wl) ||
                initial.cl > 255 || initial.wl > 255)
            {
                return usage();
            }
            cycle = initial;
        }
        if (mode == "mpg-flow")
        {
            return inspect_mpg_flow(argv[2], unit == "vu0" ? ee::e_vu_unit::vu0 : ee::e_vu_unit::vu1, cycle);
        }
        return inspect_mpg(argv[2], unit == "vu0" ? ee::e_vu_unit::vu0 : ee::e_vu_unit::vu1,
                           cycle, mode == "mpg-launches", json);
    }
    if (mode == "dma-chain")
    {
        std::uint32_t base = 0;
        std::uint32_t tadr = 0;
        unsigned tie = 0;
        if ((argc != 5 && argc != 6) || !parse(argv[3], base) || !parse(argv[4], tadr) ||
            (argc == 6 && (!parse(argv[5], tie) || tie > 1)))
        {
            return usage();
        }
        return inspect_dma_chain(argv[2], base, tadr, tie != 0, json);
    }
    if (mode == "vif-stream" || mode == "gif-stream")
    {
        std::optional<d::s_vif_cycle> cycle;
        if (mode == "vif-stream" && argc == 5)
        {
            d::s_vif_cycle initial{};
            if (!parse(argv[3], initial.cl) || !parse(argv[4], initial.wl) ||
                initial.cl > 255 || initial.wl > 255)
            {
                return usage();
            }
            cycle = initial;
        }
        else if (argc != 3)
        {
            return usage();
        }
        return inspect_stream(argv[2], mode == "vif-stream", cycle, json);
    }
    if (mode == "dma" || mode == "gif")
    {
        ee::s_u128 raw{};
        if (argc != 4 || !parse(argv[2], raw.low) || !parse(argv[3], raw.high))
        {
            return usage();
        }
        if (json)
        {
            if (mode == "dma")
            {
                d::write_dma_tag_json(std::cout, d::decode_dma_tag(raw));
            }
            else
            {
                d::write_gif_tag_json(std::cout, d::decode_gif(raw));
            }
            return std::cout ? 0 : 1;
        }
        if (mode == "dma")
        {
            const auto tag = d::decode_dma_tag(raw);
            std::cout << "tag=" << tag.kind()->name << " qwc=" << tag.qwc
                      << " irq=" << tag.irq << " spr=" << tag.spr
                      << " pinned_vif1_support=" << tag.kind()->pinned_vif1_chain_supported << '\n';
            fields(ee::find_register_layout("hardware/bitfields.json", "dmac_tag"), raw);
        }
        else
        {
            const auto tag = d::decode_gif(raw);
            std::cout << "format=" << tag.kind()->name << " nreg=" << tag.nreg()
                      << " payload_qwords=" << *d::gif_payload_qwords(tag) << '\n';
            fields(ee::find_register_layout("hardware/bitfields.json", "gif_tag"), raw);
            if (tag.flg < 2)
            {
                for (unsigned i = 0; i < tag.nreg(); ++i)
                {
                    std::cout << "  descriptor[" << i << "]=" << *tag.descriptor(i) << '\n';
                }
            }
        }
        return 0;
    }
    if (mode == "layout")
    {
        ee::s_u128 raw{};
        if ((argc != 5 && argc != 6) || !parse(argv[4], raw.low) ||
            (argc == 6 && !parse(argv[5], raw.high)))
        {
            return usage();
        }
        const auto* layout = ee::find_register_layout(argv[2], argv[3]);
        if (json)
        {
            d::write_layout_json(std::cout, argv[2], argv[3], raw);
            return layout && std::cout ? 0 : 1;
        }
        fields(layout, raw);
        return layout ? 0 : 1;
    }
    if (mode == "sif")
    {
        std::array<std::uint32_t, 4> words{};
        if (argc != 6)
        {
            return usage();
        }
        for (unsigned i = 0; i < words.size(); ++i)
        {
            if (!parse(argv[2 + i], words[i]))
            {
                return usage();
            }
        }
        if (json)
        {
            d::write_sif_header_json(std::cout, words);
            return std::cout ? 0 : 1;
        }
        const auto sif = d::decode_sif_header(words);
        const auto* command = sif.command();
        std::cout << "command=" << (command ? command->name : "unknown")
                  << " psize=" << sif.psize << " dsize=" << sif.dsize
                  << " dest=0x" << std::hex << sif.dest << " cid=0x" << sif.cid
                  << " opt=0x" << sif.opt << std::dec << '\n';
        return 0;
    }
    if (argc < 3 || !parse(argv[2], word))
    {
        return usage();
    }
    if (mode == "vif")
    {
        std::optional<d::s_vif_cycle> cycle;
        if (argc == 5)
        {
            d::s_vif_cycle state{};
            if (!parse(argv[3], state.cl) || !parse(argv[4], state.wl) ||
                state.cl > 255 || state.wl > 255)
            {
                return usage();
            }
            cycle = state;
        }
        else if (argc != 3)
        {
            return usage();
        }
        const auto code = d::decode_vif(word);
        if (json)
        {
            d::write_vif_code_json(std::cout, code, cycle);
            return std::cout ? 0 : 1;
        }
        const auto* kind = code.kind();
        const auto* unpack = code.unpack();
        std::cout << "command=" << (code.is_unpack() ? "UNPACK" : kind ? kind->name : "unknown") << '\n';
        if (unpack)
        {
            std::cout << "format=" << (unpack->defined_in_peer ? unpack->name : "undefined_in_peer")
                      << " source_bytes=" << unpack->source_bytes << '\n';
        }
        fields(ee::find_register_layout("hardware/bitfields.json", "vif_code"), {word, 0});
        if (code.is_unpack())
        {
            fields(ee::find_register_layout("hardware/bitfields.json", "vif_unpack_immediate"),
                   {code.immediate, 0});
        }
        if (const auto payload = d::vif_payload(code, cycle))
        {
            std::cout << "payload_words=" << payload->words << " consumed_vectors="
                      << payload->consumed_vectors << '\n';
        }
        else
        {
            std::cout << "payload_words=unknown\n";
        }
        return 0;
    }
    if (mode == "gs-ad" || mode == "gs-priv")
    {
        std::uint64_t value = 0;
        if (argc != 4 || !parse(argv[3], value))
        {
            return usage();
        }
        if (json)
        {
            d::write_gs_register_json(std::cout, word, value, mode == "gs-priv");
            return std::cout ? 0 : 1;
        }
        const auto* reg = mode == "gs-ad" ? d::find_gs_ad(word) : d::find_gs_privileged(word);
        std::cout << "register=" << (reg ? reg->name : "unknown") << '\n';
        if (mode == "gs-ad")
        {
            for (const auto& alias : d::all_gs_ad())
            {
                if (alias.id == word && &alias != reg)
                {
                    std::cout << "alias=" << alias.name << '\n';
                }
            }
        }
        fields(mode == "gs-ad" ? d::gs_ad_layout(word) : d::gs_privileged_layout(word), {value, 0});
        return 0;
    }
    if (argc != 3)
    {
        return usage();
    }
    if (mode == "ipu")
    {
        if (json)
        {
            d::write_ipu_command_json(std::cout, word);
            return std::cout ? 0 : 1;
        }
        const auto* command = d::decode_ipu(word);
        std::cout << "command=" << (command ? command->name : "unknown") << '\n';
        if (command)
        {
            std::cout << "pinned_runtime_handler=" << command->pinned_runtime_handler << '\n';
        }
        fields(d::ipu_command_layout(word), {word, 0});
        return 0;
    }
    if (mode == "timer")
    {
        if (json)
        {
            d::write_timer_mode_json(std::cout, word);
            return std::cout ? 0 : 1;
        }
        fields(ee::find_register_layout("hardware/ee-timers.json", "mode"), {word, 0});
        return 0;
    }
    if (mode == "mmio")
    {
        if (json)
        {
            d::write_mmio_json(std::cout, word);
            return std::cout ? 0 : 1;
        }
        return inspect_mmio(word);
    }
    return usage();
}

int main(int argc, char** argv)
{
    return ee_reference::cli::complete_stdout(run_cli(argc, argv));
}
