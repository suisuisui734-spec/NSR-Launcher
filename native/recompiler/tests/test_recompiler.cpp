#include "nsr/recompiler.h"
#include <array>
#include <iostream>
#include <stdexcept>
#include <string>
using nsr::native::compile_block;
static void check(bool ok,const char* message) { if(!ok) throw std::runtime_error(message); }
int main() {
    try {
        constexpr std::array<uint8_t,6> mov{0x90,0xB8,0x78,0x56,0x34,0x12};
        auto a=compile_block(mov.data(),mov.size(),0x401000);
        check(a.ok && a.instruction_count==2 && a.guest_end==0x401006,"MOV/NOP compile");
        check(a.aarch64_words[0]==0xAA0003E8u,"context pointer move encoding");
        check(a.aarch64_words[9]==0xD503201Fu,"NOP encoding");
        check(a.aarch64_words[10]==0x528ACF09u && a.aarch64_words[11]==0x72A24689u,"MOV immediate encoding");
        check(a.machine_code().size()==a.aarch64_words.size()*4,"machine code size");

        constexpr std::array<uint8_t,6> arithmetic{0x01,0xD8,0x29,0xC8,0x31,0xD0};
        auto b=compile_block(arithmetic.data(),arithmetic.size(),0x1000);
        check(b.ok && b.invalidates_flags,"arithmetic flag generation");
        check(b.aarch64_words[9]==0x2B0C0129u,"ADDS encoding");
        check(b.aarch64_words[10]==0x6B0A0129u,"SUBS encoding");
        check(b.aarch64_words[11]==0x4A0B0129u,"EOR encoding");
        check(b.aarch64_words[12]==0x6A09015Fu,"ANDS result flags encoding");
        check(b.aarch64_words[b.aarch64_words.size()-5]==0xD53B4211u,"NZCV capture");
        check(b.aarch64_words[b.aarch64_words.size()-4]==0xB9002D11u,"NZCV store");

        constexpr std::array<uint8_t,4> compare{0x39,0xD8,0x85,0xD0};
        auto c=compile_block(compare.data(),compare.size(),0x2000);
        check(c.ok && c.instruction_count==2 && c.invalidates_flags,"CMP/TEST compile");
        check(c.aarch64_words[9]==0x6B0C013Fu,"CMP encoding");
        check(c.aarch64_words[10]==0x6A0B015Fu,"TEST encoding");

        constexpr std::array<uint8_t,2> memory{0x8B,0x00};
        check(!compile_block(memory.data(),memory.size(),0).ok,"reject memory operand");
        constexpr std::array<uint8_t,1> unknown{0xF4};
        constexpr std::array<uint8_t,2> shortImm{0xB8,0x01};
        check(!compile_block(unknown.data(),unknown.size(),0).ok,"reject unknown opcode");
        check(!compile_block(shortImm.data(),shortImm.size(),0).ok,"reject truncated immediate");
        check(!compile_block(nullptr,1,0).ok,"reject null input");
        check(!compile_block(mov.data(),mov.size(),0,0).ok,"reject zero instruction limit");
        std::cout<<"6/6 test groups passed\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"TEST FAILURE: "<<e.what()<<'\n'; return 1;
    }
}
