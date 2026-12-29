#include "omogiscript/Driver/BoardLayout.h"

#include <cctype>
#include <map>
#include <regex>
#include <sstream>
#include <stdexcept>

namespace Omogiscript::Boards {
namespace {

struct Region { unsigned long long origin = 0, size = 0; };
struct Board {
    Region ram, flash;
    unsigned long long stack = 4096, uart = 0, exit = 0;
    bool hasUart = false;
    bool rp2350 = false;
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

Board parse(const std::string& body, const std::string& where) {
    static const std::regex field(R"(^\s*(\w+)\s*:\s*(\w+)\s*(?:,\s*(\w+)\s*)?$)");
    Board board;
    std::stringstream parts(body);
    for (std::string part; std::getline(parts, part, ';');) {
        if (part.find_first_not_of(" \t\r\n") == std::string::npos) continue;
        std::smatch m;
        if (!std::regex_match(part, m, field))
            throw std::runtime_error(where + ": expected 'name: value;' or 'name: origin, size;'");
        const std::string key = m[1];
        if (key == "boot") {
            if (m[2] != "rp2350" || m[3].matched) throw std::runtime_error(where + ": 'boot' takes rp2350");
            board.rp2350 = true;
            continue;
        }
        const bool region = key == "ram" || key == "flash";
        if (!region && key != "stack" && key != "uart" && key != "exit")
            throw std::runtime_error(where + ": unknown field '" + key + "' (ram, flash, stack, uart, exit, boot)");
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
        } else {
            board.exit = first;
        }
    }
    if (!board.ram.size || !board.hasUart) throw std::runtime_error(where + ": a board needs 'ram' and 'uart'");
    if (board.rp2350 && !board.flash.size) throw std::runtime_error(where + ": 'boot: rp2350' needs 'flash'");
    if (board.stack >= board.ram.size) throw std::runtime_error(where + ": 'stack' is as large as 'ram'");
    return board;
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
        Board board = parse(code.substr(open + 1, close - open - 1), where);
        board.file = file;
        const auto old = declared().find(m[1]);
        if (old != declared().end() && old->second.file != file)
            throw std::runtime_error(where + ": already declared in " + old->second.file);
        declared()[m[1]] = board;
        for (size_t i = at; i <= close; ++i)
            if (source[i] != '\n' && source[i] != '\r') source[i] = ' ';
    }
}

std::string linkerScript(const std::string& name, unsigned long long& loadAddress) {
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
            throw std::runtime_error("No board \"" + name + "\". Built in: virt. Declared:" + (names.empty() ? " none" : names));
    } else if (declared().size() == 1) {
        board = declared().begin()->second;
    } else if (declared().size() > 1) {
        throw std::runtime_error("Several boards are declared; pick one with --board:" + names);
    }

    const bool rom = board.flash.size != 0;
    const std::string code = rom ? "FLASH" : "RAM";
    loadAddress = rom ? board.flash.origin : board.ram.origin;
    std::ostringstream s;
    s << std::hex << std::showbase << "ENTRY(_start)\nMEMORY {\n";
    if (rom) s << "  FLASH : ORIGIN = " << board.flash.origin << ", LENGTH = " << board.flash.size << "\n";
    s << "  RAM : ORIGIN = " << board.ram.origin << ", LENGTH = " << board.ram.size << "\n}\n"
      << "__uart = " << board.uart << ";\n__exit_reg = " << board.exit << ";\n"
      << "SECTIONS {\n"
      << "  .text : { KEEP(*(.text.start))"
      // RP2350 minimum RISC-V IMAGE_DEF plus an ENTRY_POINT item (datasheet 5.9). The bootrom
      // only looks in the first 4 KB of flash, so it sits right after the startup code.
      << (board.rp2350 ? " . = ALIGN(4); LONG(0xffffded3) LONG(0x11010142) LONG(0x00000344)"
                         " LONG(_start) LONG(__stack_top) LONG(0x000004ff) LONG(0) LONG(0xab123579)" : "")
      << " *(.text*) } > " << code << "\n"
      << "  .rodata : { *(.rodata*) *(.srodata*) } > " << code << "\n"
      << "  .init_array : { . = ALIGN(4); __init_array_start = .; KEEP(*(SORT_BY_INIT_PRIORITY(.init_array*))) __init_array_end = .; } > " << code << "\n"
      << "  .data : ALIGN(4) { __data_start = .; *(.data*) *(.sdata*) . = ALIGN(4); __data_end = .; } > RAM"
      << (rom ? " AT> FLASH" : "") << "\n"
      << "  __data_load = LOADADDR(.data);\n"
      << "  .bss (NOLOAD) : ALIGN(4) { __bss_start = .; *(.bss*) *(.sbss*) *(COMMON) . = ALIGN(4); __bss_end = .; } > RAM\n"
      << "  __stack_top = ORIGIN(RAM) + LENGTH(RAM);\n"
      << "  ASSERT(__bss_end + " << board.stack << " <= __stack_top, \"not enough RAM for data and stack\")\n}\n";
    return s.str();
}

}
