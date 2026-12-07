#include <ee_reference/primary_device_constraints.hpp>

namespace d = ee_reference::devices;

int main()
{
    for (unsigned source = 0u; source < 32u; ++source)
    {
        const auto event = d::specified_intc_edge({0u,0u},source);
        if (event.has_value() != (source < 15u))
        {
            return 1;
        }
        if (!event)
        {
            continue;
        }
        const auto bit = std::uint32_t{1} << source;
        const auto repeated = d::specified_intc_edge(event->fields,source);
        if (!event->newly_latched || event->fields.status != bit ||
            d::specified_intc_pending(event->fields) != 0u ||
            !repeated || repeated->newly_latched)
        {
            return 2;
        }
        const auto enabled = d::specified_intc_write(event->fields,true,bit);
        const auto cleared = d::specified_intc_write(enabled.fields,false,bit);
        if (d::specified_intc_pending(enabled.fields) != bit ||
            cleared.fields.status != 0u || cleared.fields.mask != bit ||
            d::specified_intc_pending(cleared.fields) != 0u)
        {
            return 3;
        }
    }
    for (std::uint32_t word = 0u; word < 32768u; ++word)
    {
        const d::s_intc_latches prior{0x5555u,0x2aaau};
        const auto status = d::specified_intc_write(prior,false,word | 0xffff8000u);
        const auto mask = d::specified_intc_write(prior,true,word | 0xffff8000u);
        if (status.fields.status != (prior.status & ~word) ||
            status.fields.mask != prior.mask || mask.fields.status != prior.status ||
            mask.fields.mask != (prior.mask ^ word) ||
            status.outside_fields != 0xffff8000u || mask.outside_fields != 0xffff8000u ||
            d::specified_intc_pending({0xffff8000u,0xffff8000u}) != 0u)
        {
            return 4;
        }
    }
    using reg = d::e_specified_timer_register;
    for (unsigned timer = 0u; timer < 5u; ++timer)
    {
        for (unsigned index = 0u; index < 4u; ++index)
        {
            const auto entry = d::specified_timer_register(timer,static_cast<reg>(index));
            const bool expected = timer < 4u && (index != 3u || timer < 2u);
            if (entry.has_value() != expected)
            {
                return 5;
            }
            if (entry)
            {
                const auto* peer = d::find_timer(timer);
                if (!peer || entry->address != peer->base + index * 16u ||
                    entry->intc_cause != peer->intc_cause ||
                    entry->documented_mask != (index == 1u ? 0xfffu : 0xffffu))
                {
                    return 6;
                }
            }
        }
        const auto captured = d::specified_timer_hold_capture(timer,0x1234u,true);
        if (captured.has_value() != (timer < 2u) ||
            (captured && *captured != 0x1234u) ||
            d::specified_timer_hold_capture(timer,0u,false))
        {
            return 7;
        }
    }
    for (std::uint32_t word = 0u; word < 4096u; ++word)
    {
        const auto mode = d::specified_timer_mode(word | 0xfffff000u);
        const auto clock = word % 4u;
        constexpr unsigned divisors[] = {1u,16u,256u};
        if (mode.outside_fields != 0xfffff000u ||
            mode.gate_selection_documented != (clock != 3u || (word & 4u) == 0u || (word & 8u) != 0u) ||
            mode.bus_clock_divisor.has_value() != (clock != 3u) ||
            (mode.bus_clock_divisor && *mode.bus_clock_divisor != divisors[clock]))
        {
            return 8;
        }
        for (unsigned flags = 0u; flags < 4u; ++flags)
        {
            const auto prior = flags << 10u;
            const auto strict = d::specified_timer_mode_write(prior,word);
            const auto candidate = d::specified_timer_mode_write(prior,word,
                d::e_timer_overflow_ack::same_flag_candidate);
            if (strict.controls != (word & 0x3ffu) ||
                strict.flags.has_value() != ((word & 0x800u) == 0u) ||
                !candidate.flags || *candidate.flags != (prior & ~(word & 0xc00u)) ||
                (strict.flags && *strict.flags != *candidate.flags))
            {
                return 9;
            }
        }
    }
    // All D_STAT documented status/mask bit pairs, plus unconditional BEIS.
    constexpr unsigned causes[] = {0u,1u,2u,3u,4u,5u,6u,7u,8u,9u,13u,14u,15u};
    for (const auto cause : causes)
    {
        const auto bit = 1u << cause;
        const auto mask = cause == 15u ? 0u : bit << 16u;
        if (d::specified_dmac_pending(bit) != (cause == 15u ? bit : 0u) ||
            d::specified_dmac_pending(bit | mask) != bit ||
            d::specified_dmac_status_write(bit | mask,bit).fields != mask ||
            d::specified_dmac_status_write(bit,mask).fields != (bit | mask))
        {
            return 10;
        }
    }
    for (unsigned selected = 0u; selected < 1024u; ++selected)
    {
        for (unsigned completed = 0u; completed < 1024u; ++completed)
        {
            bool expected = true;
            for (unsigned channel = 0u; channel < 10u; ++channel)
            {
                const auto bit = 1u << channel;
                expected &= (selected & bit) == 0u || (completed & bit) != 0u;
            }
            if (d::specified_dmac_cpcond0(selected,completed) != expected)
            {
                return 11;
            }
        }
    }
    for (unsigned channel = 0u; channel < 11u; ++channel)
    {
        for (unsigned bits = 0u; bits < 16u; ++bits)
        {
            const auto pcr = ((bits & 2u) != 0u ? 0x80000000u : 0u) |
                ((bits & 4u) != 0u ? 1u << (16u + channel) : 0u);
            const auto enabled = d::specified_dmac_channel_enabled(channel,bits & 1u,pcr,
                (bits & 8u) != 0u ? 0x100u : 0u);
            if (enabled.has_value() != (channel < 10u) ||
                (enabled && *enabled != ((bits & 9u) == 9u && ((bits & 2u) == 0u || (bits & 4u) != 0u))))
            {
                return 12;
            }
        }
    }
    constexpr unsigned sources[] = {0u,5u,8u,3u};
    constexpr unsigned drains[] = {0u,1u,2u,6u};
    for (unsigned word = 0u; word < 2048u; ++word)
    {
        const auto ctrl = d::specified_dmac_control(word | 0xfffff800u);
        const auto mfifo = (word / 4u) % 4u;
        const auto source = (word / 16u) % 4u;
        const auto drain = (word / 64u) % 4u;
        const auto release = word / 256u;
        if (ctrl.outside_fields != 0xfffff800u || ctrl.mfifo_selector_documented != (mfifo != 1u) ||
            ctrl.mfifo_channel.has_value() != (mfifo >= 2u) ||
            (ctrl.mfifo_channel && *ctrl.mfifo_channel != mfifo - 1u) ||
            ctrl.stall_source_channel.has_value() != (source != 0u) ||
            (ctrl.stall_source_channel && *ctrl.stall_source_channel != sources[source]) ||
            ctrl.stall_drain_channel.has_value() != (drain != 0u) ||
            (ctrl.stall_drain_channel && *ctrl.stall_drain_channel != drains[drain]) ||
            ctrl.release_bus_cycles.has_value() != (release < 6u) ||
            (ctrl.release_bus_cycles && *ctrl.release_bus_cycles != (8u << release)))
        {
            return 13;
        }
    }
    for (unsigned n = 0u; n <= 27u; ++n)
    {
        const auto bytes = 16u << n;
        const auto mask = bytes - 16u;
        const auto ring = d::specified_dmac_ring(0u,mask);
        if (!ring || ring->bytes != bytes || ring->mask != mask ||
            d::specified_dmac_ring(1u,mask) ||
            (n != 0u && d::specified_dmac_ring(16u,mask)))
        {
            return 14;
        }
    }
    if (d::specified_dmac_ring(0u,0x50u) || d::specified_dmac_ring(0x80000000u,0u))
    {
        return 15;
    }
    using channel_reg = d::e_specified_dmac_channel_register;
    unsigned present = 0u;
    for (unsigned channel = 0u; channel < 11u; ++channel)
    {
        for (unsigned index = 0u; index < 7u; ++index)
        {
            const auto reg = d::specified_dmac_channel_register(channel,static_cast<channel_reg>(index));
            const bool expected = channel < 10u && (index < 3u ||
                (index == 3u && ((0x257u >> channel) & 1u) != 0u) ||
                ((index == 4u || index == 5u) && channel < 3u) ||
                (index == 6u && channel >= 8u));
            if (reg.has_value() != expected)
            {
                return 16;
            }
            present += reg.has_value() ? 1u : 0u;
        }
    }
    if (present != 44u)
    {
        return 17;
    }
    for (unsigned channel = 0u; channel < 10u; ++channel)
    {
        for (unsigned mode = 0u; mode < 4u; ++mode)
        {
            for (unsigned depth = 0u; depth < 4u; ++depth)
            {
                for (const auto qwc : {0u,1u,0x10000u,0xffffu})
                {
                    const auto fields = d::specified_dmac_start_fields(channel,(mode << 2u) | (depth << 4u),qwc);
                    const bool required = mode == 0u || mode == 2u;
                    if (!fields || fields->mode_documented != (mode < 3u) ||
                        fields->stack_depth_documented != (depth < 3u) ||
                        fields->nonzero_count_required != required ||
                        fields->count_restriction_satisfied != (!required || (qwc & 0xffffu) != 0u) ||
                        fields->direction_field_effective != (channel == 1u || channel == 7u))
                    {
                        return 18;
                    }
                }
            }
        }
    }
    using chain = d::e_specified_dma_chain;
    using stop = d::e_specified_dma_tag_stop;
    for (unsigned channel = 0u; channel < 10u; ++channel)
    {
        for (const auto direction : {chain::source,chain::destination})
        {
            for (unsigned id = 0u; id < 8u; ++id)
            {
                for (unsigned depth = 0u; depth < 3u; ++depth)
                {
                    for (unsigned bits = 0u; bits < 64u; ++bits)
                    {
                        const bool source = direction == chain::source;
                        const bool tie = (bits & 1u) != 0u;
                        const bool irq = (bits & 2u) != 0u;
                        const bool mfifo = (bits & 4u) != 0u;
                        const bool packet_end = (bits & 8u) != 0u;
                        const unsigned pce = bits >> 4u;
                        const std::uint64_t low = (std::uint64_t{id} << 28u) |
                            (std::uint64_t{pce} << 26u) | (irq ? 0x80000000ull : 0u) | 0xffffu;
                        const auto result = d::specified_dma_tag_constraints(channel,direction,low,
                            depth,tie,mfifo,packet_end);
                        const bool channel_ok = source ? ((0x257u >> channel) & 1u) != 0u :
                            channel == 5u || channel == 8u;
                        const bool mfifo_ok = !mfifo || (source && (channel == 1u || channel == 2u));
                        const unsigned ids = source ? (channel < 3u ? (channel == 0u ? 0xefu : 0xffu) :
                            channel == 6u ? 0x9fu : 0x8fu) : 0x83u;
                        const bool id_ok = ((ids >> id) & 1u) != 0u &&
                            (!mfifo || (source && ((0x9bu >> id) & 1u) != 0u));
                        const bool before = !id_ok || (source && id == 5u && depth == 2u);
                        const bool after = id == 7u || (source && (id == 0u || (id == 6u && depth == 0u))) ||
                            (tie && irq);
                        const auto expected = !channel_ok || !mfifo_ok ? stop::none :
                            before ? stop::before_payload : after ? stop::after_payload : stop::none;
                        if (!result || result->channel_documented != channel_ok ||
                            result->id_documented != id_ok || result->mfifo_configuration_documented != mfifo_ok ||
                            result->priority_documented != (pce != 1u) ||
                            result->tag_interrupt != (tie && irq) || result->stop != expected ||
                            result->payload_bytes != 1048560u ||
                            result->mfifo_packet_end_restricted != (mfifo && packet_end &&
                                (id == 0u || id == 3u || id == 4u)))
                        {
                            return 19;
                        }
                    }
                }
            }
        }
    }
    for (unsigned transfer = 1u; transfer < 256u; ++transfer)
    {
        for (unsigned skip = 0u; skip < 256u; ++skip)
        {
            const auto qwc = transfer * 3u;
            const auto result = d::specified_dma_interleave(8u,qwc,(transfer << 16u) | skip);
            if (!result || result->rows != 3u || result->payload_bytes != qwc * 16u ||
                result->memory_span_bytes != (qwc + 2u * skip) * 16u ||
                d::specified_dma_interleave(9u,transfer - 1u,(transfer << 16u) | skip))
            {
                return 20;
            }
        }
    }
    if (d::specified_dma_interleave(0u,1u,0x10000u) ||
        d::specified_dma_interleave(8u,1u,0u))
    {
        return 21;
    }
    for (unsigned source = 0u; source < 10u; ++source)
    {
        for (unsigned drain = 0u; drain < 10u; ++drain)
        {
            for (unsigned qwords = 0u; qwords < 16u; ++qwords)
            {
                const auto result = d::specified_dma_stall_slice(source,drain,0x1000u,0x1000u + qwords * 16u);
                const bool expected = (source == 3u || source == 5u || source == 8u) &&
                    (drain == 1u || drain == 2u || drain == 6u) && (source != 5u || drain != 6u);
                if (result.has_value() != expected || (result && *result != (qwords < 8u)))
                {
                    return 22;
                }
            }
        }
    }
    using event = d::e_specified_dma_event;
    for (unsigned channel = 0u; channel < 10u; ++channel)
    {
        for (unsigned index = 0u; index < 8u; ++index)
        {
            const auto result = d::specified_dma_event(channel,{0xabcd0105u,0x10000u},
                static_cast<event>(index));
            const bool valid = index < 5u || index == 7u ||
                (index == 5u && (channel == 1u || channel == 2u || channel == 6u)) ||
                (index == 6u && (channel == 1u || channel == 2u));
            const auto added = index < 5u ? (1u << channel) | (index == 4u ? 0x8000u : 0u) :
                index == 5u ? 0x2000u : index == 6u ? 0x4000u : 0u;
            if (result.has_value() != valid || (result &&
                (result->chcr != (index < 5u ? 0xabcd0005u : 0xabcd0105u) ||
                result->dstat != (0x10000u | added))))
            {
                return 23;
            }
        }
    }
    if (!d::specified_dma_stop_sequence(true,0u,0x10000u,2u,0u) ||
        !d::specified_dma_stop_sequence(true,0x10000u,0x10000u,3u,0x10000u) ||
        d::specified_dma_stop_sequence(false,0u,0x10000u,2u,0u) ||
        d::specified_dma_stop_sequence(true,0u,0x10000u,1u,0u) ||
        d::specified_dma_stop_sequence(true,0u,0x10000u,2u,0x10000u))
    {
        return 24;
    }
    using vif_availability = d::e_specified_vif_availability;
    constexpr unsigned commands[] = {0u,1u,2u,3u,4u,5u,6u,7u,0x10u,0x11u,0x13u,
        0x14u,0x15u,0x17u,0x20u,0x30u,0x31u,0x4au,0x50u,0x51u};
    for (unsigned unit = 0u; unit < 2u; ++unit)
    {
        for (unsigned cmd = 0u; cmd < 256u; ++cmd)
        {
            const unsigned selector = cmd & 127u;
            bool known = false;
            for (const auto entry : commands)
            {
                known |= entry == selector;
            }
            const bool unpack = selector >= 96u && ((0xf777u >> (selector & 15u)) & 1u) != 0u;
            const bool other = unit == 0u && (selector == 2u || selector == 3u || selector == 6u ||
                selector == 0x11u || selector == 0x13u || selector == 0x50u || selector == 0x51u);
            const auto expected = other ? vif_availability::other_unit :
                unit == 0u && selector == 0x15u ? vif_availability::conflicting :
                known || unpack ? vif_availability::documented : vif_availability::unspecified;
            for (unsigned offset = 0u; offset < 16u; ++offset)
            {
                const auto result = d::specified_vif_command(unit,(cmd << 24u) | 0xffffu,offset,d::s_vif_cycle{1u,1u});
                const unsigned alignment = selector == 0x4au ? 8u :
                    selector == 0x50u || selector == 0x51u ? 16u : 4u;
                if (!result || result->availability != expected ||
                    result->irq_requested != (cmd >= 128u) ||
                    result->payload_words.has_value() != (known || unpack) ||
                    result->payload_aligned.has_value() != (known || unpack) ||
                    (result->payload_aligned && *result->payload_aligned != ((offset + 4u) % alignment == 0u)) ||
                    (result->irq_stalls.has_value() != ((known || unpack) && !(selector == 7u && cmd >= 128u))))
                {
                    return 25;
                }
            }
        }
        for (unsigned fifo = 0u; fifo < 32u; ++fifo)
        {
            const auto status = d::specified_vif_status(unit,(fifo << 24u) | 0x803fcfu);
            const auto expected_count = unit == 0u ? fifo % 16u : fifo;
            if (!status || status->fifo_qwords != expected_count ||
                status->fifo_count_documented != (expected_count <= (unit == 0u ? 8u : 16u)) ||
                status->writable_mask != (unit == 0u ? 0u : 0x800000u) ||
                status->outside_fields != (unit == 0u ? ((fifo & 16u) << 24u) | 0x800088u : 0u))
            {
                return 26;
            }
        }
    }
    constexpr unsigned sizes[] = {4u,2u,1u,0u,8u,4u,2u,0u,12u,6u,3u,0u,16u,8u,4u,2u};
    for (unsigned format = 0u; format < 16u; ++format)
    {
        const auto bytes = d::specified_vif_unpack_source_bytes(format);
        if (bytes.has_value() != (sizes[format] != 0u) || (bytes && *bytes != sizes[format]))
        {
            return 27;
        }
        for (unsigned num = 0u; num < 256u; ++num)
        {
            const unsigned total = num == 0u ? 256u : num;
            for (const auto cycle : {d::s_vif_cycle{1u,1u},d::s_vif_cycle{2u,3u},d::s_vif_cycle{3u,2u}})
            {
                const auto payload = d::specified_vif_unpack_payload(format,num,cycle);
                unsigned consumed = 0u;
                for (unsigned vector = 0u; vector < total; ++vector)
                {
                    consumed += vector % cycle.wl < cycle.cl ? 1u : 0u;
                }
                if (payload.has_value() != (sizes[format] != 0u) ||
                    (payload && (payload->consumed_vectors != consumed ||
                        payload->words != (consumed * sizes[format] + 3u) / 4u)))
                {
                    return 28;
                }
            }
        }
    }
    for (unsigned word = 0u; word < 16u; ++word)
    {
        const auto reset = d::specified_vif_fbrst(0xffffffffu,word | 0xfffffff0u);
        if (reset.outside_fields != 0xfffffff0u || reset.reset != ((word & 1u) != 0u) ||
            reset.force_break != ((word & 2u) != 0u) || reset.stop != ((word & 4u) != 0u) ||
            reset.cancel != ((word & 8u) != 0u) || reset.status_after_cancel.has_value() != (word == 8u) ||
            (reset.status_after_cancel && *reset.status_after_cancel != 0xffffc0ffu))
        {
            return 29;
        }
    }
    const auto mpg = d::specified_vif_command(0u,0x4a000123u,4u);
    const auto direct = d::specified_vif_command(1u,0x50000000u,12u);
    const auto resume = d::specified_vif_command(1u,0x1700ffffu);
    const auto flush = d::specified_vif_command(1u,0x13000000u);
    if (!mpg || mpg->micro_address_bytes != 0x918u || mpg->payload_words != 512u ||
        !direct || direct->payload_words != 262144u || direct->payload_aligned != true ||
        !resume || !resume->continuation || resume->micro_address_bytes ||
        !flush || !flush->waits_for_micro_end || !flush->waits_for_path1_path2 ||
        !flush->waits_for_path3_request_end ||
        d::specified_vif_command(0u,0x05000003u)->mode_documented ||
        d::specified_vif_unpack_payload(0u,1u,{0u,1u}) ||
        d::specified_vif_unpack_payload(0u,1u,{1u,0u}) ||
        d::specified_vif_command(2u,0u) || d::specified_vif_status(2u,0u))
    {
        return 30;
    }
    using vif_reg = d::e_specified_vif_register;
    unsigned vif_registers = 0u;
    for (unsigned unit = 0u; unit < 3u; ++unit)
    {
        for (unsigned index = 0u; index < 24u; ++index)
        {
            const auto reg = d::specified_vif_register(unit,static_cast<vif_reg>(index));
            const bool expected = unit < 2u && index < 23u &&
                (unit == 1u || (index != 10u && index != 11u && index != 12u && index != 14u));
            if (reg.has_value() != expected)
            {
                return 31;
            }
            if (!reg)
            {
                continue;
            }
            ++vif_registers;
            const unsigned offset = index < 15u ? index * 16u : (index + 1u) * 16u;
            if (reg->address != 0x10003800u + unit * 0x400u + offset ||
                reg->requires_stopped != (index >= 3u) ||
                reg->width_conflict != (unit == 1u && index == 6u))
            {
                return 32;
            }
            for (bool write : {false,true})
            {
                for (const auto stopped : {std::optional<bool>{},std::optional<bool>{false},std::optional<bool>{true}})
                {
                    const bool denied = write ? (index > 3u || (index == 0u && unit == 0u)) : index == 1u;
                    const auto access = d::specified_vif_register_access(*reg,write,stopped);
                    if (access != (denied ? std::optional<bool>{false} :
                        index >= 3u ? stopped : std::optional<bool>{true}))
                    {
                        return 33;
                    }
                }
            }
        }
    }
    if (vif_registers != 42u)
    {
        return 34;
    }
    using mask_source = d::e_specified_vif_mask_source;
    for (unsigned cycle = 1u; cycle <= 256u; ++cycle)
    {
        for (unsigned lane = 0u; lane < 4u; ++lane)
        {
            for (unsigned selector = 0u; selector < 4u; ++selector)
            {
                const unsigned row = cycle < 4u ? cycle - 1u : 3u;
                const auto mask = selector << (row * 8u + lane * 2u);
                const auto active = d::specified_vif_mask_lane(mask,true,cycle,lane);
                const auto disabled = d::specified_vif_mask_lane(mask,false,cycle,lane);
                if (!active || !disabled || active->source != static_cast<mask_source>(selector) ||
                    active->register_index != (selector == 2u ? row : lane) ||
                    disabled->source != mask_source::data)
                {
                    return 35;
                }
            }
        }
    }
    for (unsigned word = 0u; word < 8u; ++word)
    {
        for (bool v3 : {false,true})
        {
            const auto err = d::specified_vif_error_mask(word | 0xfffffff8u,v3);
            if (err.command_irq_masked != ((word & 1u) != 0u) ||
                err.tag_mismatch_masked != ((word & 2u) != 0u) ||
                err.undefined_code_as_nop != ((word & 4u) != 0u) ||
                err.tag_mismatch_warning != ((word & 2u) == 0u) ||
                err.v3_16_warning != (v3 && (word & 4u) == 0u) || err.outside_fields != 0xfffffff8u)
            {
                return 36;
            }
        }
    }
    for (unsigned word = 0u; word < 65536u; ++word)
    {
        const auto write = d::specified_vif_mark(0xffffffffu,word | 0xffff0000u,true,true);
        const auto detect = d::specified_vif_mark(0u,word,false);
        if (!write || !detect || write->mark != word || detect->mark != word ||
            write->status != 0xffffffbfu || detect->status != 0x40u)
        {
            return 37;
        }
    }
    for (unsigned base = 0u; base < 1024u; ++base)
    {
        for (unsigned offset = 0u; offset < 1024u; ++offset)
        {
            const auto launch = d::specified_vif_launch(1u,1023u,base,offset,base,false);
            const auto alternate_launch = d::specified_vif_launch(1u,0u,base,offset,1023u,true);
            if (!launch || !alternate_launch || launch->itop != 1023u || launch->xitop != 1023u ||
                launch->top != base || !launch->dbf || launch->tops.has_value() != (base + offset < 1024u) ||
                (launch->tops && *launch->tops != base + offset) ||
                alternate_launch->dbf || alternate_launch->top != 1023u || alternate_launch->tops != base)
            {
                return 38;
            }
        }
    }
    const auto vu0 = d::specified_vif_launch(0u,1023u,0u,0u,0u,false);
    if (!vu0 || vu0->itop != 1023u || vu0->xitop != 255u || vu0->tops ||
        d::specified_vif_launch(1u,1024u,0u,0u,0u,false) ||
        d::specified_vif_mask_lane(0u,true,0u,0u) ||
        d::specified_vif_mask_lane(0u,true,1u,4u) ||
        d::specified_vif_mark(0u,0u,true) || d::specified_vif_mark(0u,0u,true,false))
    {
        return 39;
    }
    return 0;
}
