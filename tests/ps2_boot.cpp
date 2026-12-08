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
    return 0;
}
