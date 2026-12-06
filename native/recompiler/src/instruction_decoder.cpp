#include "nsr/instruction_decoder.h"
#include "nsr/effective_address.h"
#include <algorithm>
namespace nsr::native {
namespace { void fail(InstructionDecodeError32* out, InstructionDecodeError32 value) noexcept { if(out) *out=value; } }
bool decode_instruction32(const uint8_t* bytes,size_t available,DecodedInstruction32& decoded,InstructionDecodeError32* error) noexcept {
 decoded={}; fail(error,InstructionDecodeError32::None);
 if(!bytes||available==0){fail(error,InstructionDecodeError32::InvalidArgument);return false;}
 const size_t bounded=std::min<size_t>(available,15); const uint8_t op=bytes[0]; size_t length=0; InstructionKind32 kind{};
 if(op==0x8B||op==0x89){
  EffectiveAddress32 ea{}; AddressDecodeError ae{};
  if(!decode_effective_address32(bytes,bounded,1,ea,&ae)){fail(error,ae==AddressDecodeError::Truncated?InstructionDecodeError32::Truncated:InstructionDecodeError32::InvalidEncoding);return false;}
  length=1+ea.encoded_size; kind=InstructionKind32::MovMemory;
 } else if((op>=0x50&&op<=0x5F)||op==0xC3){length=1;kind=op==0xC3?InstructionKind32::ControlFlow:InstructionKind32::Stack;}
 else if(op==0x68||op==0x6A||op==0xE8||op==0xC2){
  const size_t imm=op==0x6A?1:op==0xC2?2:4;
  if(bounded<1+imm){fail(error,InstructionDecodeError32::Truncated);return false;}
  length=1+imm;kind=(op==0x68||op==0x6A)?InstructionKind32::Stack:InstructionKind32::ControlFlow;
 } else {fail(error,InstructionDecodeError32::UnsupportedOpcode);return false;}
 if(length>15){fail(error,InstructionDecodeError32::InstructionTooLong);return false;}
 decoded.kind=kind;decoded.length=length;return true;
}
} // namespace nsr::native
