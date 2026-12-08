#include <ee_reference/ps2_boot.hpp>

#include <cstdlib>
#include <iostream>

namespace
{
using namespace ee_reference::ps2_boot;
using t_image = std::vector<std::uint8_t>;
constexpr std::size_t sector = 2048;
constexpr std::size_t pvd = 16 * sector;
constexpr std::size_t root = 20 * sector;
constexpr std::size_t cnf = 22 * sector;
constexpr std::size_t subdir = 23 * sector;
constexpr std::size_t executable = 25 * sector;

void check(bool condition, const char* label)
{
    if (!condition)
    {
        std::cerr << label << '\n';
        std::exit(1);
    }
}

void both(t_image& image, std::size_t offset, std::uint32_t value, std::size_t n)
{
    for (std::size_t i = 0; i < n; ++i)
    {
        image[offset + i] = static_cast<std::uint8_t>(value >> (i * 8));
        image[offset + n + i] = static_cast<std::uint8_t>(value >> ((n - 1 - i) * 8));
    }
}

std::size_t record(t_image& image, std::size_t offset, std::string_view name,
    std::uint32_t lba, std::uint32_t size, std::uint8_t flags = 0, std::uint8_t attributes = 0)
{
    const auto length = 33 + name.size() + (name.size() % 2 == 0 ? 1 : 0);
    image[offset] = static_cast<std::uint8_t>(length);
    image[offset + 1] = attributes;
    both(image, offset + 2, lba, 4);
    both(image, offset + 10, size, 4);
    image[offset + 25] = flags;
    both(image, offset + 28, 1, 2);
    image[offset + 32] = static_cast<std::uint8_t>(name.size());
    std::copy(name.begin(), name.end(), image.begin() + static_cast<std::ptrdiff_t>(offset + 33));
    return offset + length;
}

void descriptor(t_image& image, std::size_t offset, std::uint8_t kind)
{
    image[offset] = kind;
    constexpr std::string_view magic = "CD001";
    std::copy(magic.begin(), magic.end(), image.begin() + static_cast<std::ptrdiff_t>(offset + 1));
    image[offset + 6] = 1;
}

t_image make_image(std::string_view config = "VER = 1.00\r\n  BOOT2 = cdrom0:\\bin\\GAME.ELF;1\r\n")
{
    t_image image(32 * sector);
    descriptor(image, pvd, 1);
    both(image, pvd + 80, 32, 4);
    both(image, pvd + 120, 1, 2);
    both(image, pvd + 124, 1, 2);
    both(image, pvd + 128, 2048, 2);
    image[pvd + 881] = 1;
    record(image, pvd + 156, std::string_view("\0", 1), 20, 2048, 2);
    descriptor(image, pvd + sector, 255);
    auto pos = record(image, root, std::string_view("\0", 1), 20, 2048, 2);
    pos = record(image, pos, std::string_view("\1", 1), 20, 2048, 2);
    pos = record(image, pos, "SYSTEM.CNF;1", 22, static_cast<std::uint32_t>(config.size()));
    record(image, pos, "BIN", 23, 2048, 2);
    pos = record(image, subdir, std::string_view("\0", 1), 23, 2048, 2);
    pos = record(image, pos, std::string_view("\1", 1), 20, 2048, 2);
    record(image, pos, "GAME.ELF;1", 24, 37, 0, 1);
    std::copy(config.begin(), config.end(), image.begin() + static_cast<std::ptrdiff_t>(cnf));
    image[executable] = 0x7f;
    return image;
}

void expect(const t_image& image, e_status status, const char* label)
{
    const auto result = inspect(image);
    check(result.status == status, label);
    check((result.status == e_status::resolved) == result.target.has_value(), "target refusal invariant");
}
}

int main()
{
    auto image = make_image();
    const auto result = inspect(image);
    check(result.status == e_status::resolved && result.target && result.config && result.declaration, "nested boot");
    check(result.primary_descriptor_offset == pvd && result.config->byte_offset() == cnf, "config coordinates");
    check(result.declaration->image_offset == cnf + 12 && result.declaration->config_offset == 12, "declaration coordinates");
    check(result.declaration->bytes == "  BOOT2 = cdrom0:\\bin\\GAME.ELF;1\r\n", "exact line");
    check(result.declaration->path == "/bin/GAME.ELF;1" && result.target_path == "/BIN/GAME.ELF;1", "path spelling");
    check(result.target->record_offset == subdir + 68 && result.target->extent_lba == 24 &&
        result.target->data_lba == 25 && result.target->byte_offset() == executable && result.target->byte_length == 37, "target coordinates");
    expect(make_image("BOOT2=cdrom0:/BIN/GAME.ELF"), e_status::resolved, "unversioned unique");
    expect(make_image("BOOT2=cdrom0:/BIN/GAME.ELF;2"), e_status::missing_target, "version exact");
    expect(make_image("BOOT2=cdrom0:/BIN/GAME.ELF;0"), e_status::malformed, "zero version");
    expect(make_image("BOOT2=cdrom0:/BIN/GAME.ELF;32768"), e_status::malformed, "large version");
    expect(make_image("BOOT2=cdrom0:/../GAME.ELF;1"), e_status::malformed, "dot segment");
    expect(make_image("BOOT2=cdrom0:/BIN//GAME.ELF;1"), e_status::malformed, "empty segment");
    expect(make_image("BOOT2=host:/GAME.ELF;1"), e_status::unsupported, "device");
    expect(make_image("BOOT2 cdrom0:/GAME.ELF;1"), e_status::malformed, "missing assignment");
    expect(make_image("BOOT2=cdrom0:/BIN/GAME.ELF;1\nBOOT2=cdrom0:/BIN/GAME.ELF;1"), e_status::ambiguous, "duplicate declaration");
    expect(make_image("BOOT=cdrom0:/BIN/GAME.ELF;1"), e_status::missing_declaration, "missing declaration");
    image = make_image("BOOT2=cdrom0:/BIN/GAME.ELF");
    record(image, subdir + 68 + 44, "GAME.ELF;2", 27, 37);
    expect(image, e_status::ambiguous, "unversioned ambiguity");
    image = make_image();
    std::copy_n(image.begin() + static_cast<std::ptrdiff_t>(pvd), sector, image.begin() + static_cast<std::ptrdiff_t>(pvd + sector));
    descriptor(image, pvd + 2 * sector, 255);
    expect(image, e_status::resolved, "identical repeated descriptor");
    image[pvd + sector + 40] = 'X';
    expect(image, e_status::ambiguous, "conflicting descriptor");
    image = make_image();
    image[pvd + 84] ^= 1;
    expect(image, e_status::malformed, "endian conflict");
    image = make_image();
    image[subdir + 68 + 25] = 0x80;
    expect(image, e_status::unsupported, "multi extent");
    image = make_image();
    both(image, subdir + 68 + 2, 32, 4);
    expect(image, e_status::malformed, "out of volume");
    image = make_image();
    both(image, subdir + 68 + 2, 22, 4);
    expect(image, e_status::malformed, "overlapping selected extent");
    image = make_image();
    image[subdir + 68] = 32;
    expect(image, e_status::malformed, "truncated record");
    image = make_image();
    image.resize(31 * sector);
    expect(image, e_status::malformed, "truncated volume");
    expect(t_image(32 * 2352), e_status::unsupported, "unsupported layout");
    // Independent coordinates for the fixed original directory layout.
    constexpr std::size_t config_record = root + 68;
    constexpr std::size_t bin_record = config_record + 46;
    constexpr std::size_t target_record = subdir + 68;
    image = make_image();
    image[config_record + 33] = 'X';
    expect(image, e_status::missing_config, "missing root config");
    image = make_image();
    record(image, bin_record + 36, "system.cnf;2", 29, 16);
    expect(image, e_status::ambiguous, "duplicate root config");
    image = make_image("BOOT2=cdrom0:/GAME.ELF;1");
    record(image, bin_record + 36, "GAME.ELF;1", 24, 37, 0, 1);
    const auto root_boot = inspect(image);
    check(root_boot.status == e_status::resolved && root_boot.target &&
        root_boot.target->byte_offset() == executable && root_boot.target_path == "/GAME.ELF;1", "root target");
    image = make_image();
    both(image, bin_record + 2, 20, 4);
    expect(image, e_status::malformed, "directory cycle");
    image = make_image();
    both(image, subdir + 34 + 2, 21, 4);
    expect(image, e_status::malformed, "wrong parent directory");
    image = make_image();
    image[subdir + 200] = 1;
    expect(image, e_status::malformed, "nonzero after padding");
    image = make_image();
    image[target_record + 43] = 1;
    expect(image, e_status::malformed, "identifier pad");
    image = make_image();
    image[target_record + 26] = 1;
    expect(image, e_status::unsupported, "interleaved target");
    image = make_image();
    image[target_record + 25] = 4;
    expect(image, e_status::unsupported, "associated target");
    image = make_image();
    both(image, target_record + 28, 2, 2);
    expect(image, e_status::unsupported, "nonlocal extent");
    image = make_image();
    both(image, target_record + 2, 0xffffffffu, 4);
    expect(image, e_status::malformed, "extended attribute arithmetic");
    image = make_image();
    both(image, target_record + 2, 30, 4);
    both(image, target_record + 10, 2048, 4);
    expect(image, e_status::resolved, "last block exact end");
    both(image, target_record + 10, 2049, 4);
    expect(image, e_status::malformed, "last block plus one");
    image = make_image();
    both(image, config_record + 10, 2049, 4);
    expect(image, e_status::resource_limit, "oversized config stops before path inspection");
    image = make_image(std::string(2049, 'X'));
    both(image, config_record + 2, 28, 4);
    expect(image, e_status::resource_limit, "config byte limit");
    std::string deep = "BOOT2=cdrom0:/";
    for (std::size_t i = 0; i < max_components; ++i)
    {
        deep += "D/";
    }
    deep += "X;1";
    expect(make_image(deep), e_status::resource_limit, "path depth limit");
    image = make_image();
    image[pvd + sector] = 0;
    expect(image, e_status::malformed, "missing terminator");
    image = make_image();
    image.resize((16 + max_descriptors) * sector);
    for (std::size_t i = 17; i < 16 + max_descriptors; ++i)
    {
        descriptor(image, i * sector, 0);
    }
    expect(image, e_status::resource_limit, "descriptor limit");
    image = make_image();
    both(image, pvd + 128, 1024, 2);
    expect(image, e_status::unsupported, "logical block geometry");
    image = make_image();
    both(image, pvd + 120, 2, 2);
    expect(image, e_status::unsupported, "multi volume");
    const auto cooked = make_image();
    t_image raw(32 * 2352);
    for (std::size_t i = 0; i < 32; ++i)
    {
        const auto start = i * 2352;
        std::fill_n(raw.begin() + static_cast<std::ptrdiff_t>(start + 1), 10, 0xff);
        raw[start + 15] = 1;
        std::copy_n(cooked.begin() + static_cast<std::ptrdiff_t>(i * sector), sector,
            raw.begin() + static_cast<std::ptrdiff_t>(start + 16));
    }
    expect(raw, e_status::unsupported, "raw mode1 geometry");
    const auto original = inspect(cooked);
    for (unsigned i = 0; i < 16; ++i)
    {
        const auto again = inspect(cooked);
        check(again.status == original.status && again.primary_descriptor_offset == original.primary_descriptor_offset &&
            again.target && original.target && again.config && original.config && again.declaration && original.declaration &&
            again.target->record_offset == original.target->record_offset &&
            again.target->extent_lba == original.target->extent_lba && again.target->data_lba == original.target->data_lba &&
            again.target->byte_length == original.target->byte_length && again.target_path == original.target_path &&
            again.config->record_offset == original.config->record_offset && again.config->byte_offset() == original.config->byte_offset() &&
            again.config->byte_length == original.config->byte_length && again.declaration->image_offset == original.declaration->image_offset &&
            again.declaration->config_offset == original.declaration->config_offset && again.declaration->bytes == original.declaration->bytes &&
            again.declaration->path == original.declaration->path, "deterministic repeat");
    }
    // Directory size and record work limits are independent.
    image = make_image();
    constexpr std::uint32_t large_dir = static_cast<std::uint32_t>(max_directory_bytes) + 2048;
    constexpr std::uint32_t large_lba = 32;
    constexpr std::uint32_t large_blocks = large_lba + large_dir / 2048;
    image.resize(static_cast<std::size_t>(large_blocks) * sector);
    both(image, pvd + 80, large_blocks, 4);
    both(image, pvd + 156 + 2, large_lba, 4);
    both(image, pvd + 156 + 10, large_dir, 4);
    expect(image, e_status::resource_limit, "directory bytes limit");
    image = make_image();
    constexpr std::uint32_t crowded_blocks = 1200;
    constexpr std::uint32_t crowded_lba = 32;
    constexpr std::uint32_t crowded_size = crowded_blocks * 2048;
    image.resize(static_cast<std::size_t>(crowded_lba + crowded_blocks) * sector);
    both(image, pvd + 80, crowded_lba + crowded_blocks, 4);
    both(image, pvd + 156 + 2, crowded_lba, 4);
    both(image, pvd + 156 + 10, crowded_size, 4);
    const std::size_t crowded = crowded_lba * sector;
    auto cursor = record(image, crowded, std::string_view("\0", 1), crowded_lba, crowded_size, 2);
    cursor = record(image, cursor, std::string_view("\1", 1), crowded_lba, crowded_size, 2);
    for (std::uint32_t i = 0; i <= max_records; ++i)
    {
        if (cursor % sector + 34 > sector)
        {
            cursor += sector - cursor % sector;
        }
        cursor = record(image, cursor, "X", 26, 1);
    }
    expect(image, e_status::resource_limit, "record work limit");
    return 0;
}
