#ifndef OBFUSCATION_SUBSTITUTION_H
#define OBFUSCATION_SUBSTITUTION_H

namespace llvm {
class FunctionPass;
class PassRegistry;
struct ObfuscationOptions;

FunctionPass *createSubstitutionPass(unsigned pointerSize);
FunctionPass *createSubstitutionPass(unsigned pointerSize, bool Flag,
                                     ObfuscationOptions *Options);
void initializeSubstitutionPass(PassRegistry &Registry);
} // namespace llvm

#endif
