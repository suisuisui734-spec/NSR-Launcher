#include "nsr/recompiler.h"
#include <limits>
#include <sstream>

namespace nsr::native {
namespace {
enum class Op { Nop, MovImm, MovReg, AddReg, SubReg, XorReg, CmpReg, TestReg, Jcc };
struct Decoded { size_t size; Op op; uint8_t dst; uint8_t src; uint32_t imm; bool flags; uint8_t cond=0; int32_t rel=0; };
constexpr uint32_t kCtx=8, kGprBase=9;
uint8_t x86ConditionToA64(uint8_t cc) {
 static constexpr uint8_t map[16]={6,7,2,3,0,1,9,8,4,5,0,0,11,10,13,12};
 return map[cc&15u];
}
bool u8(const uint8_t* p,size_t n,size_t at,uint8_t& v){if(at>=n)return false;v=p[at];return true;}
bool u32(const uint8_t* p,size_t n,size_t at,uint32_t& v){
 if(at>n||n-at<4)return false;
 v=uint32_t(p[at])|(uint32_t(p[at+1])<<8)|(uint32_t(p[at+2])<<16)|(uint32_t(p[at+3])<<24);return true;
}
bool decode(const uint8_t* p,size_t n,size_t at,Decoded& d,std::string& err){
 uint8_t op=0;if(!u8(p,n,at,op)){err="truncated opcode";return false;}
 if(op==0x90){d={1,Op::Nop,0,0,0,false};return true;}
 if(op>=0xB8&&op<=0xBF){uint32_t imm=0;if(!u32(p,n,at+1,imm)){err="truncated MOV imm32";return false;}d={5,Op::MovImm,uint8_t(op-0xB8),0,imm,false};return true;}
 if(op>=0x70&&op<=0x7F){
  uint8_t rel=0;if(!u8(p,n,at+1,rel)){err="truncated short Jcc";return false;}
  const uint8_t cc=op&15;if(cc==10||cc==11){err="parity Jcc requires x86 PF, not represented by NZCV";return false;}
  d={2,Op::Jcc,0,0,0,false,x86ConditionToA64(cc),static_cast<int8_t>(rel)};return true;
 }
 if(op==0x0F){
  uint8_t second=0;if(!u8(p,n,at+1,second)){err="truncated 0F opcode";return false;}
  if(second<0x80||second>0x8F){err="unsupported 0F opcode";return false;}
  uint32_t raw=0;if(!u32(p,n,at+2,raw)){err="truncated near Jcc";return false;}
  const uint8_t cc=second&15;if(cc==10||cc==11){err="parity Jcc requires x86 PF, not represented by NZCV";return false;}
  d={6,Op::Jcc,0,0,0,false,x86ConditionToA64(cc),static_cast<int32_t>(raw)};return true;
 }
 Op kind;
 switch(op){case 0x89:case 0x8B:kind=Op::MovReg;break;case 0x01:case 0x03:kind=Op::AddReg;break;
 case 0x29:case 0x2B:kind=Op::SubReg;break;case 0x31:case 0x33:kind=Op::XorReg;break;
 case 0x39:case 0x3B:kind=Op::CmpReg;break;case 0x85:kind=Op::TestReg;break;
 default:{std::ostringstream s;s<<"unsupported opcode 0x"<<std::hex<<unsigned(op);err=s.str();return false;}}
 uint8_t m=0;if(!u8(p,n,at+1,m)){err="truncated ModRM";return false;}
 if((m>>6)!=3){err="memory operand not supported";return false;}
 const uint8_t reg=(m>>3)&7,rm=m&7;
 const bool rev=op==0x8B||op==0x03||op==0x2B||op==0x33;
 d={2,kind,uint8_t(rev?reg:rm),uint8_t(rev?rm:reg),0,
 kind==Op::AddReg||kind==Op::SubReg||kind==Op::XorReg||kind==Op::CmpReg||kind==Op::TestReg};return true;
}
uint32_t movReg(uint32_t d,uint32_t s){return 0x2A0003E0u|(s<<16)|d;}
uint32_t movz(uint32_t d,uint32_t v){return 0x52800000u|((v&0xffffu)<<5)|d;}
uint32_t movk(uint32_t d,uint32_t v){return 0x72A00000u|(((v>>16)&0xffffu)<<5)|d;}
void movImm(std::vector<uint32_t>& o,uint32_t reg,uint32_t v){o.push_back(movz(reg,v));if(v>>16)o.push_back(movk(reg,v));}
uint32_t tri(uint32_t base,uint32_t d,uint32_t a,uint32_t b){return base|(b<<16)|(a<<5)|d;}
uint32_t ldr(uint32_t t,uint32_t off){return 0xB9400000u|((off/4u)<<10)|(kCtx<<5)|t;}
uint32_t str(uint32_t s,uint32_t off){return 0xB9000000u|((off/4u)<<10)|(kCtx<<5)|s;}
uint32_t branchCond(uint8_t cc,int32_t words){return 0x54000000u|((uint32_t(words)&0x7ffffu)<<5)|cc;}
uint32_t branch(int32_t words){return 0x14000000u|(uint32_t(words)&0x03ffffffu);}
} // namespace
std::vector<uint8_t> CompileResult::machine_code() const{
 std::vector<uint8_t> out;out.reserve(aarch64_words.size()*4);
 for(uint32_t w:aarch64_words){out.push_back(uint8_t(w));out.push_back(uint8_t(w>>8));out.push_back(uint8_t(w>>16));out.push_back(uint8_t(w>>24));}return out;
}
CompileResult compile_block(const uint8_t* bytes,size_t length,uint32_t start,size_t limit){
 CompileResult r;r.guest_start=start;
 if(!bytes&&length){r.error="null input pointer";return r;}if(!length){r.error="empty input block";return r;}
 if(!limit||limit>4096){r.error="instruction limit must be 1..4096";return r;}
 auto& out=r.aarch64_words;out.push_back(0xAA0003E8u);for(uint32_t i=0;i<8;++i)out.push_back(ldr(kGprBase+i,i*4));
 size_t at=0;bool local_flags=false;bool has_branch=false;uint32_t branch_target=0,fallthrough=0;uint8_t branch_cc=0;
 while(at<length){
  if(r.instruction_count>=limit){r.error="instruction limit reached";out.clear();return r;}
  Decoded d{};std::string error;if(!decode(bytes,length,at,d,error)){std::ostringstream s;s<<"x86+0x"<<std::hex<<at<<": "<<error;r.error=s.str();out.clear();return r;}
  const uint32_t dst=kGprBase+d.dst,src=kGprBase+d.src;
  switch(d.op){
   case Op::Nop:out.push_back(0xD503201Fu);break;
   case Op::MovImm:movImm(out,dst,d.imm);break;
   case Op::MovReg:out.push_back(movReg(dst,src));break;
   case Op::AddReg:out.push_back(tri(0x2B000000u,dst,dst,src));r.invalidates_flags=true;local_flags=true;break;
   case Op::SubReg:out.push_back(tri(0x6B000000u,dst,dst,src));r.invalidates_flags=true;local_flags=true;break;
   case Op::XorReg:out.push_back(tri(0x4A000000u,dst,dst,src));out.push_back(tri(0x6A000000u,31,dst,dst));r.invalidates_flags=true;local_flags=true;break;
   case Op::CmpReg:out.push_back(tri(0x6B000000u,31,dst,src));r.invalidates_flags=true;local_flags=true;break;
   case Op::TestReg:out.push_back(tri(0x6A000000u,31,dst,src));r.invalidates_flags=true;local_flags=true;break;
   case Op::Jcc:{
    if(!local_flags){r.error="Jcc requires flags produced earlier in this block";out.clear();return r;}
    if(at+d.size!=length){r.error="conditional branch must terminate the compiled block";out.clear();return r;}
    const int64_t next=int64_t(start)+int64_t(at)+int64_t(d.size);
    branch_target=uint32_t(next+d.rel);fallthrough=uint32_t(next);branch_cc=d.cond;has_branch=true;break;
   }
  }
  at+=d.size;++r.instruction_count;if(has_branch)break;
 }
 if(has_branch){
  const size_t cond_at=out.size();out.push_back(0);
  movImm(out,17,fallthrough);const size_t skip_at=out.size();out.push_back(0);
  const size_t target_at=out.size();movImm(out,17,branch_target);
  const size_t join_at=out.size();
  const int64_t cond_words=int64_t(target_at)-int64_t(cond_at);
  const int64_t skip_words=int64_t(join_at)-int64_t(skip_at);
  if(cond_words<-(1<<18)||cond_words>=(1<<18)||skip_words<-(1<<25)||skip_words>=(1<<25)){
   r.error="internal branch displacement out of range";out.clear();return r;
  }
  out[cond_at]=branchCond(branch_cc,int32_t(cond_words));out[skip_at]=branch(int32_t(skip_words));
  out.push_back(str(17,32));
 }else{
  const uint32_t next=start+uint32_t(at);movImm(out,17,next);out.push_back(str(17,32));
 }
 for(uint32_t i=0;i<8;++i)out.push_back(str(kGprBase+i,i*4));
 if(r.invalidates_flags){out.push_back(0xD53B4211u);out.push_back(str(17,44));movImm(out,17,1);out.push_back(str(17,40));}
 out.push_back(0xD65F03C0u);r.guest_end=has_branch?fallthrough:start+uint32_t(at);r.ok=true;return r;
}
} // namespace nsr::native
