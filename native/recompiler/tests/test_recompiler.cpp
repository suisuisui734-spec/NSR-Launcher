#include "nsr/recompiler.h"
#include <array>
#include <iostream>
#include <stdexcept>
using nsr::native::compile_block;
static void check(bool ok,const char* m){if(!ok)throw std::runtime_error(m);}
int main(){try{
 constexpr std::array<uint8_t,6> mov{0x90,0xB8,0x78,0x56,0x34,0x12};
 auto a=compile_block(mov.data(),mov.size(),0x401000);
 check(a.ok&&a.instruction_count==2&&a.guest_end==0x401006,"MOV/NOP");
 check(a.aarch64_words[0]==0xAA0003E8u,"context move");
 check(a.aarch64_words[9]==0xD503201Fu,"NOP");
 check(a.aarch64_words[10]==0x528ACF09u&&a.aarch64_words[11]==0x72A24689u,"MOV imm");
 check(a.machine_code().size()==a.aarch64_words.size()*4,"machine bytes");
 constexpr std::array<uint8_t,6> ar{0x01,0xD8,0x29,0xC8,0x31,0xD0};
 auto b=compile_block(ar.data(),ar.size(),0x1000);
 check(b.ok&&b.invalidates_flags,"arithmetic flags");
 check(b.aarch64_words[9]==0x2B0C0129u&&b.aarch64_words[10]==0x6B0A0129u,"ADD/SUB");
 check(b.aarch64_words[11]==0x4A0B0129u&&b.aarch64_words[12]==0x6A09013Fu,"XOR");
 check(b.aarch64_words[b.aarch64_words.size()-5]==0xD53B4211u,"NZCV capture");
 check(b.aarch64_words[b.aarch64_words.size()-4]==0xB9002D11u,"NZCV store");
 constexpr std::array<uint8_t,4> cmp{0x39,0xD8,0x85,0xD0};
 auto c=compile_block(cmp.data(),cmp.size(),0x2000);
 check(c.ok&&c.instruction_count==2&&c.invalidates_flags,"CMP/TEST");
 check(c.aarch64_words[9]==0x6B0C013Fu&&c.aarch64_words[10]==0x6A0B013Fu,"CMP/TEST words");
 constexpr std::array<uint8_t,4> je{0x39,0xD8,0x74,0x05};
 auto j=compile_block(je.data(),je.size(),0x3000);
 check(j.ok&&j.instruction_count==2&&j.guest_end==0x3004,"short JE block");
 check(j.aarch64_words[11]==0x54000040u,"JE condition branch encoding");
 check(j.aarch64_words[12]==0x52808011u,"fallthrough EIP immediate");
 constexpr std::array<uint8_t,7> jne{0x85,0xC0,0x0F,0x85,0x10,0,0,0};
 auto n=compile_block(njne.data(),njne.size(),0x4000);
 check(n.ok&&n.instruction_count==2&&n.guest_end==0x4002,"near JNE block");
 check(n.aarch64_words[11]==0x54000021u,"JNE condition branch encoding");
 constexpr std::array<uint8_t,3> noFlags{0x90,0x74,0x00};
 check(!compile_block(noFlags.data(),noFlags.size(),0).ok,"reject Jcc without local flags");
 constexpr std::array<uint8_t,4> parity{0x85,0xC0,0x7A,0};
 check(!compile_block(parity.data(),parity.size(),0).ok,"reject parity branch");
 constexpr std::array<uint8_t,2> memory{0x8B,0x00};
 constexpr std::array<uint8_t,1> bad{0xF4};
 constexpr std::array<uint8_t,2> shortImm{0xB8,1};
 check(!compile_block(memory.data(),2,0).ok&&!compile_block(bad.data(),1,0).ok,"reject unsupported");
 check(!compile_block(shortImm.data(),2,0).ok&&!compile_block(nullptr,1,0).ok,"reject truncated/null");
 check(!compile_block(mov.data(),mov.size(),0,0).ok,"reject zero limit");
 std::cout<<"9/9 test groups passed\n";return 0;
 }catch(const std::exception& e){std::cerr<<"TEST FAILURE: "<<e.what()<<'\n';return 1;}}
