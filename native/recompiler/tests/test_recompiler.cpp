#include "nsr/recompiler.h"
#include "nsr/guest_memory.h"
#include "nsr/effective_address.h"
#include "nsr/memory_ops.h"
#include "nsr/instruction_dispatcher.h"
#include "nsr/instruction_decoder.h"
#include <array>
#include <iostream>
#include <stdexcept>
using nsr::native::compile_block;
static void check(bool ok,const char* m){if(!ok)throw std::runtime_error(m);}
int main(){try{
 constexpr std::array<uint8_t,6> mov{0x90,0xB8,0x78,0x56,0x34,0x12};auto a=compile_block(mov.data(),mov.size(),0x401000);
 check(a.ok&&a.instruction_count==2&&a.guest_end==0x401006,"MOV/NOP");check(a.aarch64_words[0]==0xAA0003E8u,"context move");
 check(a.aarch64_words[9]==0xD503201Fu,"NOP");check(a.aarch64_words[10]==0x528ACF09u&&a.aarch64_words[11]==0x72A24689u,"MOV imm");
 check(a.machine_code().size()==a.aarch64_words.size()*4,"machine bytes");
 constexpr std::array<uint8_t,6> ar{0x01,0xD8,0x29,0xC8,0x31,0xD0};auto b=compile_block(ar.data(),ar.size(),0x1000);
 check(b.ok&&b.invalidates_flags,"arithmetic flags");check(b.aarch64_words[9]==0x2B0C0129u&&b.aarch64_words[10]==0x6B0A0129u,"ADD/SUB");
 check(b.aarch64_words[11]==0x4A0B0129u&&b.aarch64_words[12]==0x6A09013Fu,"XOR");
 check(b.aarch64_words[b.aarch64_words.size()-5]==0xD53B4211u,"NZCV capture");check(b.aarch64_words[b.aarch64_words.size()-4]==0xB9002D11u,"NZCV store");
 constexpr std::array<uint8_t,4> cmp{0x39,0xD8,0x85,0xD0};auto c=compile_block(cmp.data(),cmp.size(),0x2000);
 check(c.ok&&c.instruction_count==2&&c.invalidates_flags,"CMP/TEST");check(c.aarch64_words[9]==0x6B0C013Fu&&c.aarch64_words[10]==0x6A0B013Fu,"CMP/TEST words");
 constexpr std::array<uint8_t,4> je{0x39,0xD8,0x74,0x05};auto j=compile_block(je.data(),je.size(),0x3000);
 check(j.ok&&j.instruction_count==2&&j.guest_end==0x3004,"short JE");check(j.aarch64_words[10]==0x54000060u,"JE branch encoding");
 check(j.aarch64_words[11]==0x52860091u,"JE fallthrough EIP");
 constexpr std::array<uint8_t,8> jne{0x85,0xC0,0x0F,0x85,0x10,0,0,0};auto n=compile_block(jne.data(),jne.size(),0x4000);
 check(n.ok&&n.instruction_count==2&&n.guest_end==0x4008,"near JNE");check(n.aarch64_words[10]==0x54000061u,"JNE branch encoding");
 constexpr std::array<uint8_t,3> noFlags{0x90,0x74,0};check(!compile_block(noFlags.data(),noFlags.size(),0).ok,"Jcc without local flags");
 constexpr uint8_t x86cc[16]={6,7,2,3,0,1,9,8,4,5,255,255,11,10,13,12};
 for(uint8_t cc=0;cc<16;++cc){
  const std::array<uint8_t,4> code{0x39,0xC0,uint8_t(0x70u+cc),0};
  auto q=compile_block(code.data(),code.size(),0x5000);
  if(cc==10||cc==11){check(!q.ok,"reject parity condition");continue;}
  check(q.ok,"supported condition compile");
  check((q.aarch64_words[10]&15u)==x86cc[cc],"x86-to-A64 condition mapping");
 }
 constexpr std::array<uint8_t,4> parity{0x85,0xC0,0x7A,0};check(!compile_block(parity.data(),parity.size(),0).ok,"parity Jcc");
 constexpr std::array<uint8_t,2> memory{0x8B,0},shortImm{0xB8,1};constexpr std::array<uint8_t,1> bad{0xF4};
 check(!compile_block(memory.data(),2,0).ok&&!compile_block(bad.data(),1,0).ok,"unsupported");
 check(!compile_block(shortImm.data(),2,0).ok&&!compile_block(nullptr,1,0).ok,"truncated/null");
 check(!compile_block(mov.data(),mov.size(),0,0).ok,"zero limit"); constexpr uint32_t regs[8]={0x100,0x20,0x30,0x40,0x800,0x500,0x60,0x70};
 nsr::native::EffectiveAddress32 ea{};
 nsr::native::AddressDecodeError ae{};
 const std::array<uint8_t,1> eaxMem{0x00};
 check(nsr::native::decode_effective_address32(eaxMem.data(),eaxMem.size(),0,ea,&ae),"decode [EAX]");
 check(ea.encoded_size==1&&ea.has_base&&nsr::native::evaluate_effective_address32(ea,regs)==0x100,"evaluate [EAX]");
 const std::array<uint8_t,2> ebpDisp{0x45,0xF0};
 check(nsr::native::decode_effective_address32(ebpDisp.data(),ebpDisp.size(),0,ea),"decode EBP disp8");
 check(nsr::native::evaluate_effective_address32(ea,regs)==0x4F0,"signed disp8");
 const std::array<uint8_t,2> espSib{0x04,0x24};
 check(nsr::native::decode_effective_address32(espSib.data(),espSib.size(),0,ea),"decode ESP SIB");
 check(ea.has_base&&ea.base_register==4&&!ea.has_index&&nsr::native::evaluate_effective_address32(ea,regs)==0x800,"ESP SIB");
 const std::array<uint8_t,6> scaled{0x04,0x8D,0x10,0,0,0};
 check(nsr::native::decode_effective_address32(scaled.data(),scaled.size(),0,ea),"decode scaled index");
 check(ea.has_index&&ea.index_register==1&&ea.scale==4&&!ea.has_base&&nsr::native::evaluate_effective_address32(ea,regs)==0x90,"index-only SIB");
 const std::array<uint8_t,5> absolute{0x05,0x78,0x56,0x34,0x12};
 check(nsr::native::decode_effective_address32(absolute.data(),absolute.size(),0,ea),"decode absolute disp32");
 check(nsr::native::evaluate_effective_address32(ea,regs)==0x12345678,"absolute address");
 const std::array<uint8_t,5> wrapped{0x80,0xF0,0xFF,0xFF,0xFF};
 check(nsr::native::decode_effective_address32(wrapped.data(),wrapped.size(),0,ea),"decode disp32 wrap");
 check(nsr::native::evaluate_effective_address32(ea,regs)==0xF0,"32-bit address wrap");
 const std::array<uint8_t,1> truncated{0x05};
 check(!nsr::native::decode_effective_address32(truncated.data(),truncated.size(),0,ea,&ae)&&ae==nsr::native::AddressDecodeError::Truncated,"truncated address");
 const std::array<uint8_t,1> registerMode{0xC0};
 check(!nsr::native::decode_effective_address32(registerMode.data(),registerMode.size(),0,ea,&ae)&&ae==nsr::native::AddressDecodeError::RegisterOperand,"register mode rejected");

 nsr::native::GuestMemory32 opMemory(4096);
 check(opMemory.map(0x1000,256,uint8_t(nsr::native::permission(nsr::native::MemoryPermission::Read)|nsr::native::permission(nsr::native::MemoryPermission::Write))),"MOV test map");
 nsr::native::X86Context32 ctx{};ctx.eip=0x7000;ctx.gpr[0]=0x1010;ctx.gpr[1]=0xAABBCCDD;
 const std::array<uint8_t,2> store{0x89,0x08};
 nsr::native::MemoryOpError me{};
 check(nsr::native::execute_mov_memory32(store.data(),store.size(),ctx,opMemory,&me),"execute MOV [EAX],ECX");
 check(ctx.eip==0x7002,"store advances EIP");
 uint32_t loaded=0;check(opMemory.read32(0x1010,loaded)&&loaded==0xAABBCCDD,"store writes guest memory");
 ctx.eip=0x7100;ctx.gpr[2]=0;
 const std::array<uint8_t,2> load{0x8B,0x10};
 check(nsr::native::execute_mov_memory32(load.data(),load.size(),ctx,opMemory,&me),"execute MOV EDX,[EAX]");
 check(ctx.gpr[2]==0xAABBCCDD&&ctx.eip==0x7102,"load updates register and EIP");
 const std::array<uint8_t,2> badMem{0x8B,0x18};
 ctx.eip=0x7200;ctx.gpr[0]=0x2000;const uint32_t oldEbx=ctx.gpr[3];
 check(!nsr::native::execute_mov_memory32(badMem.data(),badMem.size(),ctx,opMemory,&me)&&ctx.eip==0x7200&&ctx.gpr[3]==oldEbx,"failed load is transactional");

 nsr::native::X86Context32 stackCtx{};stackCtx.eip=0x8000;stackCtx.gpr[4]=0x10F0;stackCtx.gpr[0]=0x12345678;
 const std::array<uint8_t,1> pushEax{0x50};
 check(nsr::native::execute_stack_op32(pushEax.data(),pushEax.size(),stackCtx,opMemory,&me),"PUSH EAX");
 check(stackCtx.gpr[4]==0x10EC&&stackCtx.eip==0x8001,"PUSH updates ESP/EIP");
 check(opMemory.read32(0x10EC,loaded)&&loaded==0x12345678,"PUSH stores value");
 const std::array<uint8_t,1> popEbx{0x5B};
 check(nsr::native::execute_stack_op32(popEbx.data(),popEbx.size(),stackCtx,opMemory,&me),"POP EBX");
 check(stackCtx.gpr[3]==0x12345678&&stackCtx.gpr[4]==0x10F0,"POP restores register/ESP");
 const std::array<uint8_t,2> pushNegImm{0x6A,0xF0};
 check(nsr::native::execute_stack_op32(pushNegImm.data(),pushNegImm.size(),stackCtx,opMemory,&me),"PUSH imm8");
 check(opMemory.read32(0x10EC,loaded)&&loaded==0xFFFFFFF0u,"PUSH imm8 sign extends");
 const std::array<uint8_t,1> popEsp{0x5C};
 check(nsr::native::execute_stack_op32(popEsp.data(),popEsp.size(),stackCtx,opMemory,&me),"POP ESP");
 check(stackCtx.gpr[4]==0xFFFFFFF0u,"POP ESP architectural destination");
 stackCtx.gpr[4]=0x2000;stackCtx.eip=0x9000;
 check(!nsr::native::execute_stack_op32(popEbx.data(),popEbx.size(),stackCtx,opMemory,&me)&&stackCtx.gpr[4]==0x2000&&stackCtx.eip==0x9000,"faulting POP is transactional");

 nsr::native::X86Context32 flowCtx{};flowCtx.eip=0xA000;flowCtx.gpr[4]=0x10F0;
 const std::array<uint8_t,5> callRel{0xE8,0x10,0,0,0};
 check(nsr::native::execute_control_flow32(callRel.data(),callRel.size(),flowCtx,opMemory,&me),"CALL rel32");
 check(flowCtx.eip==0xA015&&flowCtx.gpr[4]==0x10EC,"CALL target and stack");
 check(opMemory.read32(0x10EC,loaded)&&loaded==0xA005,"CALL pushes return EIP");
 const std::array<uint8_t,1> ret{0xC3};
 check(nsr::native::execute_control_flow32(ret.data(),ret.size(),flowCtx,opMemory,&me),"RET");
 check(flowCtx.eip==0xA005&&flowCtx.gpr[4]==0x10F0,"RET restores EIP/ESP");
 flowCtx.eip=0xB000;flowCtx.gpr[4]=0x10F0;
 const std::array<uint8_t,5> callBack{0xE8,0xFB,0xFF,0xFF,0xFF};
 check(nsr::native::execute_control_flow32(callBack.data(),callBack.size(),flowCtx,opMemory,&me)&&flowCtx.eip==0xB000,"CALL negative displacement");
 const std::array<uint8_t,3> ret8{0xC2,0x08,0x00};
 check(nsr::native::execute_control_flow32(ret8.data(),ret8.size(),flowCtx,opMemory,&me),"RET imm16");
 check(flowCtx.eip==0xB005&&flowCtx.gpr[4]==0x10F8,"RET imm16 stack cleanup");
 flowCtx.eip=0xC000;flowCtx.gpr[4]=0x2000;
 check(!nsr::native::execute_control_flow32(callRel.data(),callRel.size(),flowCtx,opMemory,&me)&&flowCtx.eip==0xC000&&flowCtx.gpr[4]==0x2000,"failed CALL is transactional");
 check(!nsr::native::execute_control_flow32(ret.data(),ret.size(),flowCtx,opMemory,&me)&&flowCtx.eip==0xC000&&flowCtx.gpr[4]==0x2000,"failed RET is transactional");

 nsr::native::X86Context32 dispatchCtx{};dispatchCtx.eip=0xD000;dispatchCtx.gpr[4]=0x10F0;dispatchCtx.gpr[0]=0x1010;dispatchCtx.gpr[1]=0xCAFEBABE;
 const std::array<uint8_t,1> dispatchPush{0x51};
 check(nsr::native::execute_instruction32(dispatchPush.data(),dispatchPush.size(),dispatchCtx,opMemory,&me),"dispatcher PUSH");
 check(dispatchCtx.eip==0xD001&&dispatchCtx.gpr[4]==0x10EC,"dispatcher PUSH state");
 const std::array<uint8_t,1> dispatchPop{0x5B};
 check(nsr::native::execute_instruction32(dispatchPop.data(),dispatchPop.size(),dispatchCtx,opMemory,&me),"dispatcher POP");
 check(dispatchCtx.gpr[3]==0xCAFEBABE&&dispatchCtx.gpr[4]==0x10F0,"dispatcher POP state");
 const std::array<uint8_t,2> dispatchStore{0x89,0x08};
 check(nsr::native::execute_instruction32(dispatchStore.data(),dispatchStore.size(),dispatchCtx,opMemory,&me),"dispatcher MOV memory");
 const std::array<uint8_t,5> dispatchCall{0xE8,0x04,0,0,0};
 check(nsr::native::execute_instruction32(dispatchCall.data(),dispatchCall.size(),dispatchCtx,opMemory,&me),"dispatcher CALL");
 check(dispatchCtx.eip==0xD00D&&dispatchCtx.gpr[4]==0x10EC,"dispatcher CALL state");
 const std::array<uint8_t,1> dispatchRet{0xC3};
 check(nsr::native::execute_instruction32(dispatchRet.data(),dispatchRet.size(),dispatchCtx,opMemory,&me),"dispatcher RET");
 check(dispatchCtx.eip==0xD009&&dispatchCtx.gpr[4]==0x10F0,"dispatcher RET state");
 const std::array<uint8_t,1> dispatchUnsupported{0x90};
 const uint32_t dispatchEip=dispatchCtx.eip;
 check(!nsr::native::execute_instruction32(dispatchUnsupported.data(),dispatchUnsupported.size(),dispatchCtx,opMemory,&me)&&me==nsr::native::MemoryOpError::UnsupportedOpcode&&dispatchCtx.eip==dispatchEip,"dispatcher rejects unsupported opcode transactionally");
 check(!nsr::native::execute_instruction32(nullptr,1,dispatchCtx,opMemory,&me)&&me==nsr::native::MemoryOpError::InvalidArgument,"dispatcher rejects null input");


 nsr::native::DecodedInstruction32 decoded{};
 nsr::native::InstructionDecodeError32 de{};
 const std::array<uint8_t,2> decodeMov{0x8B,0x00};
 check(nsr::native::decode_instruction32(decodeMov.data(),decodeMov.size(),decoded,&de)&&decoded.kind==nsr::native::InstructionKind32::MovMemory&&decoded.length==2,"decode MOV memory length");
 const std::array<uint8_t,3> decodeSib{0x8B,0x04,0x24};
 check(nsr::native::decode_instruction32(decodeSib.data(),decodeSib.size(),decoded,&de)&&decoded.length==3,"decode SIB length");
 const std::array<uint8_t,1> decodeTruncated{0xE8};
 check(!nsr::native::decode_instruction32(decodeTruncated.data(),decodeTruncated.size(),decoded,&de)&&de==nsr::native::InstructionDecodeError32::Truncated,"decode truncated CALL");
 const std::array<uint8_t,2> decodeDispTruncated{0x8B,0x05};
 check(!nsr::native::decode_instruction32(decodeDispTruncated.data(),decodeDispTruncated.size(),decoded,&de)&&de==nsr::native::InstructionDecodeError32::Truncated,"decode truncated displacement");
 const std::array<uint8_t,2> decodePrefix{0x66,0x90};
 check(!nsr::native::decode_instruction32(decodePrefix.data(),decodePrefix.size(),decoded,&de)&&de==nsr::native::InstructionDecodeError32::UnsupportedOpcode,"reject unsupported prefix");
 const std::array<uint8_t,6> decodeTrailing{0xE8,4,0,0,0,0x90};
 check(nsr::native::decode_instruction32(decodeTrailing.data(),decodeTrailing.size(),decoded,&de)&&decoded.length==5,"decoder bounds instruction length");
 const uint32_t beforeDecodeFailure=dispatchCtx.eip;
 check(!nsr::native::execute_instruction32(decodeTruncated.data(),decodeTruncated.size(),dispatchCtx,opMemory,&me)&&dispatchCtx.eip==beforeDecodeFailure,"dispatcher truncated decode transactional");
\n std::cout<<"16/16 test groups passed\n";return 0;
 
}catch(const std::exception& e){std::cerr<<"TEST FAILURE: "<<e.what()<<'\n';return 1;}}
