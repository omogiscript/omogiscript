// src/Driver/BoardLayout.cpp
#include "omogiscript/Driver/BoardLayout.h"
#include "omogiscript/Target/BareMetalArch.h"

#include <cctype>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <map>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace Omogiscript::Boards {
namespace {

struct Region { unsigned long long origin = 0, size = 0; };
struct Board {
    Region ram, flash;
    unsigned long long stack = 4096, uart = 0, exit = 0;
    bool hasUart = false;
    std::vector<std::string> header;   // 32-bit words placed right after the startup code
    unsigned long long uf2 = 0;
    bool hasUf2 = false;
    std::string triple;                // from `arch`; empty if not given
    std::string cpu, features;         // empty means the architecture's default
    std::string file;
};

std::map<std::string, Board>& declared() {
    static std::map<std::string, Board> boards;
    return boards;
}

// Comments and string literals become spaces, so braces and words inside them are ignored.
std::string codeOnly(const std::string& s) {
    std::string out = s;
    for (size_t i = 0; i < s.size();) {
        size_t end = i + 1;
        if (s.compare(i, 2, "//") == 0) {
            end = s.find('\n', i);
        } else if (s.compare(i, 2, "/*") == 0) {
            end = s.find("*/", i + 2);
            if (end != std::string::npos) end += 2;
        } else if (s[i] == '"' || s[i] == '\'' || s[i] == '`') {
            while (end < s.size() && s[end] != s[i]) end += s[end] == '\\' ? 2 : 1;
            ++end;
        } else {
            ++i;
            continue;
        }
        if (end > s.size()) end = s.size();
        for (; i < end; ++i)
            if (out[i] != '\n') out[i] = ' ';
    }
    return out;
}

unsigned long long number(std::string text, const std::string& where) {
    unsigned long long scale = 1;
    if (!text.empty() && (text.back() == 'K' || text.back() == 'M')) {
        scale = text.back() == 'K' ? 1024 : 1024 * 1024;
        text.pop_back();
    }
    size_t used = 0;
    unsigned long long value = 0;
    try { value = std::stoull(text, &used, 0); } catch (const std::exception&) { used = 0; }
    if (text.empty() || used != text.size() || text[0] == '-' || value > 0xFFFFFFFFull / scale)
        throw std::runtime_error(where + ": '" + text + "' is not a 32-bit number");
    return value * scale;
}

// The triple for an `arch` value: a short name, or a full triple without an OS.
std::string tripleFor(const std::string& arch, const std::string& where) {
    if (arch == "riscv32") return "riscv32-unknown-none-elf";
    if (arch == "riscv64") return "riscv64-unknown-none-elf";
    if (arch == "arm64") return "aarch64-unknown-none-elf";
    static const std::regex full(R"(^(riscv32|riscv64|aarch64)[\w.]*-[\w.]+-none(-[\w.]+)?$)");
    if (std::regex_match(arch, full)) return arch;
    if (arch == "arm") return "thumbv7m-unknown-none-eabi";
    static const std::regex thumb(R"(^thumbv[\w.]*m[\w.]*-[\w.]+-(none-)?eabi$)");
    if (std::regex_match(arch, thumb)) return arch;
    throw std::runtime_error(where + ": arch \"" + arch + "\" is not supported yet (\"riscv32\", \"riscv64\", \"arm\", \"arm64\", or a full riscv*-none, aarch64-*-none or thumbv*m-*-eabi triple)");
}

// `features` is either an ISA string ("rv32imac_zicsr_zba"), which names everything the chip has, or a list
// ("+zba,-c") that adds to or removes from the defaults. Returns LLVM's feature list.
std::string featureList(const std::string& text, const std::string& where) {
    static const std::regex list(R"(^[+-][a-z0-9]+(,[+-][a-z0-9]+)*$)");
    // A list is added to the architecture's defaults when the target machine is set up.
    if (std::regex_match(text, list)) return text;
    static const std::regex isa(R"(^rv(?:32|64)(i|g)([macfd]*)((_[a-z][a-z0-9]*)*)$)");
    std::smatch m;
    if (!std::regex_match(text, m, isa))
        throw std::runtime_error(where + ": features \"" + text + "\" is neither an ISA string such as \"rv32imac_zicsr\" nor a list such as \"+zba,+zbb\"");
    std::string out = m[1] == "g" ? "+m,+a,+f,+d,+zicsr,+zifencei" : "";
    const auto add = [&out](const std::string& name) {
        if (!out.empty()) out += ',';
        out += "+" + name;
    };
    for (const char letter : m[2].str()) add(std::string(1, letter));
    std::stringstream names(m[3].str());
    for (std::string name; std::getline(names, name, '_');)
        if (!name.empty()) add(name);
    return "=" + out;
}

// `body` has comments and strings blanked; `raw` is the same text as written, for the quoted values.
Board parse(const std::string& body, const std::string& raw, const std::string& where) {
    static const std::regex field(R"(^\s*(\w+)\s*:\s*(\w+)\s*(?:,\s*(\w+)\s*)?$)");
    Board board;
    std::stringstream parts(body);
    size_t next = 0;
    for (std::string part; std::getline(parts, part, ';');) {
        const size_t start = next;
        next += part.size() + 1;
        if (part.find_first_not_of(" \t\r\n") == std::string::npos) continue;
        std::smatch m;
        std::smatch text;
        if (std::regex_match(part, text, std::regex(R"(^\s*(arch|cpu|features)\s*:[\s\w]*$)"))) {
            const std::string key = text[1];
            const std::string written = raw.substr(start, part.size());
            std::smatch a;
            if (!std::regex_search(written, a, std::regex(R"rx(:\s*"([^"\n]+)"\s*$)rx")))
                throw std::runtime_error(where + ": '" + key + "' takes a quoted name");
            if (key == "arch") board.triple = tripleFor(a[1], where);
            else if (key == "cpu") board.cpu = a[1];
            else board.features = featureList(a[1], where);
            continue;
        }
        std::smatch list;
        if (std::regex_match(part, list, std::regex(R"(^\s*header\s*:([\s\S]*)$)"))) {
            std::stringstream words(list[1].str());
            for (std::string word; std::getline(words, word, ',');) {
                std::smatch w;
                if (!std::regex_match(word, w, std::regex(R"(^\s*(\w+)\s*$)")))
                    throw std::runtime_error(where + ": 'header' takes numbers and symbol names separated by ','");
                const std::string text = w[1];
                board.header.push_back(std::isdigit(static_cast<unsigned char>(text[0]))
                                           ? std::to_string(number(text, where)) : text);
            }
            continue;
        }
        if (!std::regex_match(part, m, field))
            throw std::runtime_error(where + ": expected 'name: value;' or 'name: origin, size;'");
        const std::string key = m[1];
        const bool region = key == "ram" || key == "flash";
        if (!region && key != "stack" && key != "uart" && key != "exit" && key != "uf2")
            throw std::runtime_error(where + ": unknown field '" + key + "' (arch, cpu, features, ram, flash, stack, uart, exit, header, uf2)");
        if (region != m[3].matched)
            throw std::runtime_error(where + ": '" + key + "' takes " + (region ? "origin, size" : "one value"));
        const unsigned long long first = number(m[2], where);
        if (region) {
            Region r{first, number(m[3], where)};
            if (r.size == 0 || r.origin + r.size > 0x100000000ull)
                throw std::runtime_error(where + ": '" + key + "' does not fit in 32-bit memory");
            (key == "ram" ? board.ram : board.flash) = r;
        } else if (key == "stack") {
            board.stack = first;
        } else if (key == "uart") {
            board.uart = first;
            board.hasUart = true;
        } else if (key == "uf2") {
            board.uf2 = first;
            board.hasUf2 = true;
        } else {
            board.exit = first;
        }
    }
    if (!board.ram.size || !board.hasUart) throw std::runtime_error(where + ": a board needs 'ram' and 'uart'");
    if (board.stack >= board.ram.size) throw std::runtime_error(where + ": 'stack' is as large as 'ram'");
    return board;
}

Board select(const std::string& name) {
    Board board;
    board.ram = {0x80000000ull, 16ull * 1024 * 1024};
    board.uart = 0x10000000;
    board.exit = 0x100000;

    std::string names;
    for (const auto& entry : declared()) names += " " + entry.first;
    if (!name.empty()) {
        const auto found = declared().find(name);
        if (found != declared().end()) board = found->second;
        else if (name != "virt")
            throw std::runtime_error("No board \"" + name + "\". Built in: virt. Declared:" + (names.empty() ? " none" : names) +
                (name.ends_with("-none") ? ". \"" + name + "\" is a target name; --board takes the name in board \"name\" { }" : ""));
    } else if (declared().size() == 1) {
        board = declared().begin()->second;
    } else if (declared().size() > 1) {
        throw std::runtime_error("Several boards are declared; pick one with --board:" + names);
    }
    return board;
}

struct Build {
    std::string arch, board;
    bool usedDefault = false;   // a `board.x` was answered from the built-in board
};
Build& build() {
    static Build state;
    return state;
}

// The board that is linked: select(), with the built-in one adjusted for the ARM QEMU machines.
Board resolve(const std::string& name, const std::string& arch) {
    Board board = select(name);
    if (arch == "arm64" && declared().empty() && (name.empty() || name == "virt")) {   // QEMU "virt"; its device tree sits at 0x40000000
        board.ram = {0x40100000ull, 16ull * 1024 * 1024};
        board.uart = 0x09000000;
        board.exit = 1;
    }
    if (arch == "arm" && declared().empty() && name.empty()) {   // QEMU "mps2-an385"
        board.flash = {0, 4ull * 1024 * 1024};
        board.ram = {0x20000000ull, 4ull * 1024 * 1024};
        board.uart = 0x40004000;
        board.exit = 1;
    }
    return board;
}

std::uint32_t read32(const std::string& d, size_t at) {
    if (at + 4 > d.size()) throw std::runtime_error("uf2: the ELF file is truncated");
    std::uint32_t v = 0;
    for (int i = 3; i >= 0; --i) v = v << 8 | static_cast<unsigned char>(d[at + i]);
    return v;
}

} // namespace

void take(std::string& source, const std::string& file) {
    if (source.find("board") == std::string::npos) return;
    const std::string code = codeOnly(source);
    // At the start of a statement only; the name is blank in `code`, so it is read from `source`.
    static const std::regex head(R"((^|[\n;{}])[ \t\r]*board(\s+)\{)");
    static const std::regex quoted(R"rx(^board\s*"([\w.-]+)"\s*\{)rx");
    for (size_t at = code.find("board"); at != std::string::npos; at = code.find("board", at + 5)) {
        size_t before = at;
        while (before > 0 && (code[before - 1] == ' ' || code[before - 1] == '\t' || code[before - 1] == '\r')) --before;
        if (before > 0 && std::string("\n;{}").find(code[before - 1]) == std::string::npos) continue;
        const size_t open = code.find('{', at);
        if (open == std::string::npos) return;
        std::smatch m;
        const std::string header = source.substr(at, open - at + 1);
        if (!std::regex_search(header, m, quoted)) continue;
        size_t line = 1;
        for (size_t i = 0; i < at; ++i) line += source[i] == '\n';
        const std::string where = file + ":" + std::to_string(line) + ": board \"" + m[1].str() + "\"";
        const size_t close = code.find('}', open);
        if (close == std::string::npos) throw std::runtime_error(where + ": missing '}'");
        Board board = parse(code.substr(open + 1, close - open - 1), source.substr(open + 1, close - open - 1), where);
        board.file = file;
        const auto old = declared().find(m[1]);
        if (old != declared().end() && old->second.file != file)
            throw std::runtime_error(where + ": already declared in " + old->second.file);
        if (old == declared().end() && build().usedDefault)
            throw std::runtime_error(where + ": 'board.x' was read before this board was seen; declare it at the top level of a file given to oms");
        declared()[m[1]] = board;
        for (size_t i = at; i <= close; ++i)
            if (source[i] != '\n' && source[i] != '\r') source[i] = ' ';
    }
}

Declared declaredTarget(const std::string& source, const std::string& name, const std::string& file) {
    const std::string code = codeOnly(source);
    static const std::regex quoted(R"rx(^board\s*"([\w.-]+)"\s*\{)rx");
    Declared result;
    int depth = 0;
    for (size_t at = 0; at < code.size(); ++at) {
        if (code[at] == '{') ++depth;
        else if (code[at] == '}') --depth;
        if (depth != 0 || code.compare(at, 5, "board") != 0) continue;
        size_t before = at;
        while (before > 0 && (code[before - 1] == ' ' || code[before - 1] == '\t' || code[before - 1] == '\r')) --before;
        if (before > 0 && std::string("\n;{}").find(code[before - 1]) == std::string::npos) continue;
        const size_t open = code.find('{', at);
        if (open == std::string::npos) break;
        std::smatch m;
        const std::string header = source.substr(at, open - at + 1);
        if (!std::regex_search(header, m, quoted)) continue;
        const size_t close = code.find('}', open);
        if (close == std::string::npos) break;   // take() reports it
        if (!name.empty() && m[1] != name) continue;
        const std::string where = file + ": board \"" + m[1].str() + "\"";
        const Board board = parse(code.substr(open + 1, close - open - 1),
                                  source.substr(open + 1, close - open - 1), where);
        const auto merge = [&where](std::string& into, const std::string& value, const char* what) {
            if (value.empty()) return;
            if (!into.empty() && into != value)
                throw std::runtime_error(where + ": boards name different " + what + "; pick one with --board");
            into = value;
        };
        merge(result.triple, board.triple, "architectures");
        merge(result.cpu, board.cpu, "CPUs");
        merge(result.features, board.features, "features");
    }
    return result;
}

Declared selectedTarget(const std::string& name) {
    const Board board = select(name);
    return {board.triple, board.cpu, board.features};
}

void setBuild(const std::string& arch, const std::string& name) {
    build() = {arch, name, false};
}

bool constantAt(const std::string& source, std::size_t start, Constant& out) {
    if (build().arch.empty() || source.compare(start, 6, "board.") != 0) return false;
    if (start > 0 && source[start - 1] == '.') return false;   // `x.board.y`
    const auto identifier = [&source](std::size_t& at) {
        const std::size_t from = at;
        while (at < source.size() && (std::isalnum(static_cast<unsigned char>(source[at])) || source[at] == '_')) ++at;
        return source.substr(from, at - from);
    };
    std::size_t at = start + 6;
    std::string field = identifier(at);
    if (field.empty()) return false;
    // A variable, parameter or import named `board` wins over the built-in name.
    static const std::regex own(R"(\b(let|var|const|as)\s+board\b|[(,]\s*board\s*:)");
    if (std::regex_search(codeOnly(source), own)) return false;

    const Board board = resolve(build().board, build().arch);
    const auto fail = [](const std::string& why) -> bool { throw std::runtime_error(why); };
    const auto missing = [&fail](const std::string& name) { return fail("this board does not give '" + name + "'"); };
    out = Constant{};
    const auto number = [&out](unsigned long long value) { out.number = static_cast<std::int64_t>(value); };
    const auto text = [&out](const std::string& value) { out.isString = true; out.text = value; };

    if (field == "arch") text(build().arch);
    else if (field == "uart") number(board.uart);
    else if (field == "stack") number(board.stack);
    else if (field == "exit") { if (!board.exit) missing(field); number(board.exit); }
    else if (field == "uf2") { if (!board.hasUf2) missing(field); number(board.uf2); }
    else if (field == "cpu") { if (board.cpu.empty()) missing(field); text(board.cpu); }
    else if (field == "ram" || field == "flash") {
        const Region& region = field == "ram" ? board.ram : board.flash;
        if (!region.size) missing(field);
        std::string part;
        if (at < source.size() && source[at] == '.') { ++at; part = identifier(at); }
        if (part == "origin") number(region.origin);
        else if (part == "size") number(region.size);
        else fail("use board." + field + ".origin or board." + field + ".size");
    } else {
        fail("'board." + field + "' is not a board value (arch, cpu, uart, exit, stack, uf2, ram.origin, ram.size, flash.origin, flash.size)");
    }
    if (declared().empty()) build().usedDefault = true;
    out.end = at;
    return true;
}

std::string linkerScript(const std::string& name, unsigned long long& loadAddress, const std::string& arch) {
    const bool arm = arch == "arm";
    const bool wide = arch == "riscv64" || arch == "arm64";
    const Board board = resolve(name, arch);

    const bool rom = board.flash.size != 0;
    const std::string code = rom ? "FLASH" : "RAM";
    loadAddress = rom ? board.flash.origin : board.ram.origin;
    std::ostringstream s;
    s << std::hex << std::showbase << "ENTRY(_start)\nMEMORY {\n";
    if (rom) s << "  FLASH : ORIGIN = " << board.flash.origin << ", LENGTH = " << board.flash.size << "\n";
    s << "  RAM : ORIGIN = " << board.ram.origin << ", LENGTH = " << board.ram.size << "\n}\n"
      << "__uart = " << board.uart << ";\n__exit_reg = " << board.exit << ";\n"
      << "SECTIONS {\n"
      << "  .text : { " << (arm ? "KEEP(*(.vectors)) " : "") << "KEEP(*(.text.start))";
    // A boot ROM only looks near the start of flash, so the header sits right after the startup code.
    if (!board.header.empty()) {
        s << " . = ALIGN(4);";
        for (const auto& word : board.header) s << " LONG(" << word << ")";
    }
    s << " *(.text*) } > " << code << "\n"
      << "  .rodata : { *(.rodata*) *(.srodata*) } > " << code << "\n"
      << "  .init_array : { . = ALIGN(" << (wide ? 8 : 4) << "); __init_array_start = .; KEEP(*(SORT_BY_INIT_PRIORITY(.init_array*))) __init_array_end = .; } > " << code << "\n"
      << "  .data : ALIGN(4) { __data_start = .; *(.data*) *(.sdata*) . = ALIGN(4); __data_end = .; } > RAM"
      << (rom ? " AT> FLASH" : "") << "\n"
      << "  __data_load = LOADADDR(.data);\n"
      << "  .bss (NOLOAD) : ALIGN(4) { __bss_start = .; *(.bss*) *(.sbss*) *(COMMON) . = ALIGN(4); __bss_end = .; } > RAM\n"
      << "  __stack_top = ORIGIN(RAM) + LENGTH(RAM);\n"
      << (arm ? "  PROVIDE(NMI_Handler = Default_Handler); PROVIDE(HardFault_Handler = Default_Handler);\n"
                "  PROVIDE(MemManage_Handler = Default_Handler); PROVIDE(BusFault_Handler = Default_Handler);\n"
                "  PROVIDE(UsageFault_Handler = Default_Handler); PROVIDE(SVC_Handler = Default_Handler);\n"
                "  PROVIDE(DebugMon_Handler = Default_Handler); PROVIDE(PendSV_Handler = Default_Handler);\n"
                "  PROVIDE(SysTick_Handler = Default_Handler);\n" : "")
      << (arch == "arm64" ? "  PROVIDE(IRQ_Handler = oms_default_irq);\n" : "")
      << "  ASSERT(__bss_end + " << board.stack << " <= __stack_top, \"not enough RAM for data and stack\")\n}\n";
    return s.str();
}

void writeUf2(const std::string& name, const std::string& elfFile, const std::string& uf2File) {
    const Board board = select(name);
    if (!board.hasUf2) throw std::runtime_error("uf2: the board needs 'uf2: FAMILY_ID;'");
    std::ifstream in(elfFile, std::ios::binary);
    const std::string elf((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (elf.compare(0, 5, "\x7f" "ELF\x01") != 0) throw std::runtime_error("uf2: " + elfFile + " is not a 32-bit ELF");

    // 256-byte pages at their load addresses; .data is loaded from flash, not from where it runs.
    std::map<std::uint32_t, std::string> pages;
    const std::uint32_t table = read32(elf, 28);
    const std::uint32_t entrySize = read32(elf, 42) & 0xFFFF, count = read32(elf, 44) & 0xFFFF;
    for (std::uint32_t i = 0; i < count; ++i) {
        const size_t h = table + static_cast<size_t>(i) * entrySize;
        if (read32(elf, h) != 1) continue;   // PT_LOAD
        const std::uint32_t offset = read32(elf, h + 4), address = read32(elf, h + 12), size = read32(elf, h + 16);
        if (static_cast<size_t>(offset) + size > elf.size()) throw std::runtime_error("uf2: the ELF file is truncated");
        for (std::uint32_t k = 0; k < size; ++k) {
            std::string& page = pages[(address + k) & ~255u];
            if (page.empty()) page.assign(256, '\0');
            page[(address + k) & 255u] = elf[offset + k];
        }
    }
    if (pages.empty()) throw std::runtime_error("uf2: nothing to load in " + elfFile);

    std::ofstream out(uf2File, std::ios::binary);
    const auto word = [&out](std::uint32_t v) {
        for (int i = 0; i < 4; ++i) out.put(static_cast<char>(v >> (8 * i)));
    };
    std::uint32_t index = 0;
    for (const auto& [address, data] : pages) {
        word(0x0A324655); word(0x9E5D5157);
        word(0x00002000);   // a family ID is present
        word(address); word(256); word(index++);
        word(static_cast<std::uint32_t>(pages.size()));
        word(static_cast<std::uint32_t>(board.uf2));
        out << data << std::string(476 - 256, '\0');
        word(0x0AB16F30);
    }
    out.close();
    if (!out) throw std::runtime_error("uf2: could not write " + uf2File);
}

}
