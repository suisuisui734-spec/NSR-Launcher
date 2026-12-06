#include "nsr/recompiler.h"
#include <sstream>

namespace nsr::native {
namespace {
enum class Op { Nop, MovImm, MovReg, AddReg, SubReg, XorReg, CmpReg, TestReg };
struct Decoded { size_t size; Op op; uint8_t dst; uint8_t src; uint32_t imm; bool flags; };
constexpr uint32_t kCtx = 8;       // x8 keeps X86Context32*
constexpr uint32_t kGprBase = 9;   // w9..w16 map guest GPRs

bool u8(const uint8_t* p, size_t n, size_t at, uint8_t& v) {
    if (at >= n) return false;
    v = p[at];
    return true;
}
bool u32(const uint8_t* p, size_t n, size_t at, uint32_t& v) {
    if (at > n || n - at < 4) return false;
    v = uint32_t(p[at]) | (uint32_t(p[at+1]) << 8) |
        (uint32_t(p[at+2]) << 16) | (uint32_t(p[at+3]) << 24);
    return true;
}
bool decode(const uint8_t* p, size_t n, size_t at, Decoded& d, std::string& err) {
    uint8_t op = 0;
    if (!u8(p,n,at,op)) { err = "truncated opcode"; return false; }
    if (op == 0x90) { d = {1,Op::Nop,0,0,0,false}; return true; }
    if (op >= 0xB8 && op <= 0xBF) {
        uint32_t imm = 0;
        if (!u32(p,n,at+1,imm)) { err = "truncated MOV imm32"; return false; }
        d = {5,Op::MovImm,uint8_t(op-0xB8),0,imm,false}; return true;
    }
    Op kind;
    switch (op) {
        case 0x89: case 0x8B: kind=Op::MovReg; break;
        case 0x01: case 0x03: kind=Op::AddReg; break;
        case 0x29: case 0x2B: kind=Op::SubReg; break;
        case 0x31: case 0x33: kind=Op::XorReg; break;
        case 0x39: case 0x3B: kind=Op::CmpReg; break;
        case 0x85: kind=Op::TestReg; break;
        default: { std::ostringstream s; s<<"unsupported opcode 0x"<<std::hex<<unsigned(op); err=s.str(); return false; }
    }
    uint8_t m=0;
    if (!u8(p,n,at+1,m)) { err="truncated ModRM"; return false; }
    if ((m >> 6) != 3) { err="memory operand not supported"; return false; }
    const uint8_t reg=(m>>3)&7, rm=m&7;
    const bool reverse = op==0x8B || op==0x03 || op==0x2B || op==0x33;
    d = {2,kind,uint8_t(reverse?reg:rm),uint8_t(reverse?rm:reg),0,
         kind==Op::AddReg || kind==Op::SubReg || kind==Op::XorReg ||
         kind==Op::CmpReg || kind==Op::TestReg};
    return true;
}
uint32_t movReg(uint32_t d,uint32_t s) { return 0x2A0003E0u | (s<<16) | d; }
uint32_t movz(uint32_t d,uint32_t v) { return 0x52800000u | ((v&0xffffu)<<5) | d; }
uint32_t movk(uint32_t d,uint32_t v) { return 0x72A00000u | (((v>>16)&0xffffu)<<5) | d; }
uint32_t tri(uint32_t base,uint32_t d,uint32_t a,uint32_t b) {
    return base | (b<<16) | (a<<5) | d;
}
uint32_t ldr(uint32_t t,uint32_t off) {
    return 0xB9400000u | ((off/4u)<<10) | (kCtx<<5) | t;
}
uint32_t str(uint32_t s,uint32_t off) {
    return 0xB9000000u | ((off/4u)<<10) | (kCtx<<5) | s;
}
} // namespace

std::vector<uint8_t> CompileResult::machine_code() const {
    std::vector<uint8_t> out; out.reserve(aarch64_words.size()*4);
    for (uint32_t w : aarch64_words) {
        out.push_back(uint8_t(w)); out.push_back(uint8_t(w>>8));
        out.push_back(uint8_t(w>>16)); out.push_back(uint8_t(w>>24));
    }
    return out;
}

CompileResult compile_block(const uint8_t* bytes,size_t length,uint32_t start,size_t limit) {
    CompileResult r; r.guest_start=start;
    if (!bytes && length) { r.error="null input pointer"; return r; }
    if (!length) { r.error="empty input block"; return r; }
    if (!limit || limit>4096) { r.error="instruction limit must be 1..4096"; return r; }

    auto& out=r.aarch64_words;
    out.push_back(0xAA0003E8u); // MOV X8,X0
    for (uint32_t i=0;i<8;++i) out.push_back(ldr(kGprBase+i,i*4));

    size_t at=0;
    while (at<length) {
        if (r.instruction_count>=limit) {
            r.error="instruction limit reached"; out.clear(); return r;
        }
        Decoded d{}; std::string error;
        if (!decode(bytes,length,at,d,error)) {
            std::ostringstream s; s<<"x86+0x"<<std::hex<<at<<": "<<error;
            r.error=s.str(); out.clear(); return r;
        }
        const uint32_t dst=kGprBase+d.dst, src=kGprBase+d.src;
        switch (d.op) {
            case Op::Nop: out.push_back(0xD503201Fu); break;
            case Op::MovImm: out.push_back(movz(dst,d.imm)); out.push_back(movk(dst,d.imm)); break;
            case Op::MovReg: out.push_back(movReg(dst,src)); break;
            case Op::AddReg: out.push_back(tri(0x2B000000u,dst,dst,src)); r.invalidates_flags=true; break;
            case Op::SubReg: out.push_back(tri(0x6B000000u,dst,dst,src)); r.invalidates_flags=true; break;
            case Op::XorReg:
                out.push_back(tri(0x4A000000u,dst,dst,src));
                out.push_back(tri(0x6A000000u,31,dst,dst));
                r.invalidates_flags=true;
                break;
            case Op::CmpReg: out.push_back(tri(0x6B000000u,31,dst,src)); r.invalidates_flags=true; break;
            case Op::TestReg: out.push_back(tri(0x6A000000u,31,dst,src)); r.invalidates_flags=true; break;
        }
        at+=d.size; ++r.instruction_count;
    }
    for (uint32_t i=0;i<8;++i) out.push_back(str(kGprBase+i,i*4));
    const uint32_t next=start+uint32_t(at);
    out.push_back(movz(17,next));
    if (next>>16) out.push_back(movk(17,next));
    out.push_back(str(17,32));
    if (r.invalidates_flags) {
        out.push_back(0xD53B4211u); // MRS X17, NZCV
        out.push_back(str(17,44));
        out.push_back(movz(17,1));
        out.push_back(str(17,40)); // flags_valid = 1 (NZCV snapshot)
    }
    out.push_back(0xD65F03C0u); // RET
    r.guest_end=next; r.ok=true; return r;
}
} // namespace nsr::native
