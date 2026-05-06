#include "llvm/Transforms/Obfuscation/Substitution.h"

#include "llvm/ADT/Statistic.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/Instructions.h"
#include "llvm/Pass.h"
#include "llvm/Support/CommandLine.h"
#include "llvm/Support/raw_ostream.h"
#include "llvm/Transforms/Obfuscation/ObfuscationOptions.h"
#include "llvm/Transforms/Obfuscation/Utils.h"
#include "llvm/CryptoUtils.h"

#ifdef R
#undef R
#endif

#define DEBUG_TYPE "substitution"

using namespace llvm;

namespace {
static cl::opt<int> ObfTimes(
    "sub_loop",
    cl::desc("Choose how many time the -sub pass loops on a function"),
    cl::value_desc("number of times"), cl::init(1), cl::Optional);

STATISTIC(Add, "Add substitued");
STATISTIC(Sub, "Sub substitued");
STATISTIC(And, "And substitued");
STATISTIC(Or, "Or substitued");
STATISTIC(Xor, "Xor substitued");

#define NUMBER_ADD_SUBST 7
#define NUMBER_SUB_SUBST 6
#define NUMBER_AND_SUBST 4
#define NUMBER_OR_SUBST 4
#define NUMBER_XOR_SUBST 4

struct Substitution : public FunctionPass {
  static char ID;
  bool Flag;
  unsigned PointerSize;
  ObfuscationOptions *Options;

  void (Substitution::*FuncAdd[NUMBER_ADD_SUBST])(BinaryOperator *BO);
  void (Substitution::*FuncSub[NUMBER_SUB_SUBST])(BinaryOperator *BO);
  void (Substitution::*FuncAnd[NUMBER_AND_SUBST])(BinaryOperator *BO);
  void (Substitution::*FuncOr[NUMBER_OR_SUBST])(BinaryOperator *BO);
  void (Substitution::*FuncXor[NUMBER_XOR_SUBST])(BinaryOperator *BO);

  Substitution(unsigned PointerSize) : FunctionPass(ID) {
    this->Flag = false;
    this->PointerSize = PointerSize;
    this->Options = nullptr;
    initSubstitutions();
  }

  Substitution(unsigned PointerSize, bool Flag, ObfuscationOptions *Options)
      : FunctionPass(ID) {
    this->Flag = Flag;
    this->PointerSize = PointerSize;
    this->Options = Options;
    initSubstitutions();
  }

  StringRef getPassName() const override { return {"Substitution"}; }

  void initSubstitutions() {
    FuncAdd[0] = &Substitution::addNeg;
    FuncAdd[1] = &Substitution::addDoubleNeg;
    FuncAdd[2] = &Substitution::addRand;
    FuncAdd[3] = &Substitution::addRand2;
    FuncAdd[4] = &Substitution::addMBA1;
    FuncAdd[5] = &Substitution::addMBA2;
    FuncAdd[6] = &Substitution::addMBA3;

    FuncSub[0] = &Substitution::subNeg;
    FuncSub[1] = &Substitution::subRand;
    FuncSub[2] = &Substitution::subRand2;
    FuncSub[3] = &Substitution::subMBA1;
    FuncSub[4] = &Substitution::subMBA2;
    FuncSub[5] = &Substitution::subMBA3;

    FuncAnd[0] = &Substitution::andSubstitution;
    FuncAnd[1] = &Substitution::andSubstitutionRand;
    FuncAnd[2] = &Substitution::andMBA1;
    FuncAnd[3] = &Substitution::andMBA2;

    FuncOr[0] = &Substitution::orSubstitution;
    FuncOr[1] = &Substitution::orSubstitutionRand;
    FuncOr[2] = &Substitution::orMBA1;
    FuncOr[3] = &Substitution::orMBA2;

    FuncXor[0] = &Substitution::xorSubstitution;
    FuncXor[1] = &Substitution::xorSubstitutionRand;
    FuncXor[2] = &Substitution::xorMBA1;
    FuncXor[3] = &Substitution::xorMBA2;
  }

  bool runOnFunction(Function &F) override {
    if (ObfTimes <= 0) {
      errs() << "Substitution application number -sub_loop=x must be x > 0";
      return false;
    }

    if (!toObfuscate(Flag, &F, "sub")) {
      return false;
    }

    if (Options && Options->skipFunction(F.getName())) {
      return false;
    }

    (void)PointerSize;
    return substitute(&F);
  }

  bool substitute(Function *F) {
    int Times = ObfTimes;
    bool Changed = false;
    do {
      for (Function::iterator BB = F->begin(); BB != F->end(); ++BB) {
        for (BasicBlock::iterator Inst = BB->begin(); Inst != BB->end();
             ++Inst) {
          if (!Inst->isBinaryOp())
            continue;

          switch (Inst->getOpcode()) {
          case BinaryOperator::Add:
            (this->*FuncAdd[llvm::cryptoutils->get_range(NUMBER_ADD_SUBST)])(
                cast<BinaryOperator>(Inst));
            ++Add;
            Changed = true;
            break;
          case BinaryOperator::Sub:
            (this->*FuncSub[llvm::cryptoutils->get_range(NUMBER_SUB_SUBST)])(
                cast<BinaryOperator>(Inst));
            ++Sub;
            Changed = true;
            break;
          case Instruction::And:
            (this->*FuncAnd[llvm::cryptoutils->get_range(NUMBER_AND_SUBST)])(
                cast<BinaryOperator>(Inst));
            ++And;
            Changed = true;
            break;
          case Instruction::Or:
            (this->*FuncOr[llvm::cryptoutils->get_range(NUMBER_OR_SUBST)])(
                cast<BinaryOperator>(Inst));
            ++Or;
            Changed = true;
            break;
          case Instruction::Xor:
            (this->*FuncXor[llvm::cryptoutils->get_range(NUMBER_XOR_SUBST)])(
                cast<BinaryOperator>(Inst));
            ++Xor;
            Changed = true;
            break;
          default:
            break;
          }
        }
      }
    } while (--Times > 0);

    return Changed;
  }

  void addNeg(BinaryOperator *BO) {
    if (BO->getOpcode() != Instruction::Add)
      return;

    auto *Op = BinaryOperator::CreateNeg(BO->getOperand(1), "", BO);
    Op = BinaryOperator::Create(Instruction::Sub, BO->getOperand(0), Op, "", BO);
    BO->replaceAllUsesWith(Op);
  }

  void addDoubleNeg(BinaryOperator *BO) {
    if (BO->getOpcode() != Instruction::Add)
      return;

    auto *Op = BinaryOperator::CreateNeg(BO->getOperand(0), "", BO);
    auto *Op2 = BinaryOperator::CreateNeg(BO->getOperand(1), "", BO);
    Op = BinaryOperator::Create(Instruction::Add, Op, Op2, "", BO);
    Op = BinaryOperator::CreateNeg(Op, "", BO);
    BO->replaceAllUsesWith(Op);
  }

  void addRand(BinaryOperator *BO) {
    if (BO->getOpcode() != Instruction::Add)
      return;

    auto *Ty = cast<IntegerType>(BO->getType());
    auto *Co = ConstantInt::get(Ty, llvm::cryptoutils->get_uint64_t());
    auto *Op = BinaryOperator::Create(Instruction::Add, BO->getOperand(0), Co,
                                      "", BO);
    Op = BinaryOperator::Create(Instruction::Add, Op, BO->getOperand(1), "", BO);
    Op = BinaryOperator::Create(Instruction::Sub, Op, Co, "", BO);
    BO->replaceAllUsesWith(Op);
  }

  void addRand2(BinaryOperator *BO) {
    if (BO->getOpcode() != Instruction::Add)
      return;

    auto *Ty = cast<IntegerType>(BO->getType());
    auto *Co = ConstantInt::get(Ty, llvm::cryptoutils->get_uint64_t());
    auto *Op = BinaryOperator::Create(Instruction::Sub, BO->getOperand(0), Co,
                                      "", BO);
    Op = BinaryOperator::Create(Instruction::Add, Op, BO->getOperand(1), "", BO);
    Op = BinaryOperator::Create(Instruction::Add, Op, Co, "", BO);
    BO->replaceAllUsesWith(Op);
  }

  void subNeg(BinaryOperator *BO) {
    if (BO->getOpcode() != Instruction::Sub)
      return;

    auto *Op = BinaryOperator::CreateNeg(BO->getOperand(1), "", BO);
    Op = BinaryOperator::Create(Instruction::Add, BO->getOperand(0), Op, "", BO);
    BO->replaceAllUsesWith(Op);
  }

  void subRand(BinaryOperator *BO) {
    if (BO->getOpcode() != Instruction::Sub)
      return;

    auto *Ty = cast<IntegerType>(BO->getType());
    auto *Co = ConstantInt::get(Ty, llvm::cryptoutils->get_uint64_t());
    auto *Op = BinaryOperator::Create(Instruction::Add, BO->getOperand(0), Co,
                                      "", BO);
    Op = BinaryOperator::Create(Instruction::Sub, Op, BO->getOperand(1), "", BO);
    Op = BinaryOperator::Create(Instruction::Sub, Op, Co, "", BO);
    BO->replaceAllUsesWith(Op);
  }

  void subRand2(BinaryOperator *BO) {
    if (BO->getOpcode() != Instruction::Sub)
      return;

    auto *Ty = cast<IntegerType>(BO->getType());
    auto *Co = ConstantInt::get(Ty, llvm::cryptoutils->get_uint64_t());
    auto *Op = BinaryOperator::Create(Instruction::Sub, BO->getOperand(0), Co,
                                      "", BO);
    Op = BinaryOperator::Create(Instruction::Sub, Op, BO->getOperand(1), "", BO);
    Op = BinaryOperator::Create(Instruction::Add, Op, Co, "", BO);
    BO->replaceAllUsesWith(Op);
  }

  void andSubstitution(BinaryOperator *BO) {
    auto *Op = BinaryOperator::CreateNot(BO->getOperand(1), "", BO);
    auto *Op1 =
        BinaryOperator::Create(Instruction::Xor, BO->getOperand(0), Op, "", BO);
    Op = BinaryOperator::Create(Instruction::And, Op1, BO->getOperand(0), "", BO);
    BO->replaceAllUsesWith(Op);
  }

  void andSubstitutionRand(BinaryOperator *BO) {
    auto *Ty = cast<IntegerType>(BO->getType());
    auto *Co = ConstantInt::get(Ty, llvm::cryptoutils->get_uint64_t());
    auto *Op = BinaryOperator::CreateNot(BO->getOperand(0), "", BO);
    auto *Op1 = BinaryOperator::CreateNot(BO->getOperand(1), "", BO);
    auto *Opr = BinaryOperator::CreateNot(Co, "", BO);
    auto *Opa = BinaryOperator::Create(Instruction::Or, Op, Op1, "", BO);
    Opr = BinaryOperator::Create(Instruction::Or, Co, Opr, "", BO);
    Op = BinaryOperator::CreateNot(Opa, "", BO);
    Op = BinaryOperator::Create(Instruction::And, Op, Opr, "", BO);
    BO->replaceAllUsesWith(Op);
  }

  void orSubstitutionRand(BinaryOperator *BO) {
    auto *Ty = cast<IntegerType>(BO->getType());
    auto *Co = ConstantInt::get(Ty, llvm::cryptoutils->get_uint64_t());

    auto *Op = BinaryOperator::CreateNot(BO->getOperand(0), "", BO);
    auto *Op1 = BinaryOperator::CreateNot(BO->getOperand(1), "", BO);
    auto *Op2 = BinaryOperator::CreateNot(Co, "", BO);
    auto *Op3 = BinaryOperator::Create(Instruction::And, Op, Co, "", BO);
    auto *Op4 =
        BinaryOperator::Create(Instruction::And, BO->getOperand(0), Op2, "", BO);
    auto *Op5 = BinaryOperator::Create(Instruction::And, Op1, Co, "", BO);
    auto *Op6 =
        BinaryOperator::Create(Instruction::And, BO->getOperand(1), Op2, "", BO);

    Op3 = BinaryOperator::Create(Instruction::Or, Op3, Op4, "", BO);
    Op4 = BinaryOperator::Create(Instruction::Or, Op5, Op6, "", BO);
    Op5 = BinaryOperator::Create(Instruction::Xor, Op3, Op4, "", BO);
    Op3 = BinaryOperator::Create(Instruction::Or, Op, Op1, "", BO);
    Op3 = BinaryOperator::CreateNot(Op3, "", BO);
    Op4 = BinaryOperator::Create(Instruction::Or, Co, Op2, "", BO);
    Op4 = BinaryOperator::Create(Instruction::And, Op3, Op4, "", BO);
    Op = BinaryOperator::Create(Instruction::Or, Op5, Op4, "", BO);
    BO->replaceAllUsesWith(Op);
  }

  void orSubstitution(BinaryOperator *BO) {
    auto *Op = BinaryOperator::Create(Instruction::And, BO->getOperand(0),
                                      BO->getOperand(1), "", BO);
    auto *Op1 = BinaryOperator::Create(Instruction::Xor, BO->getOperand(0),
                                       BO->getOperand(1), "", BO);
    Op = BinaryOperator::Create(Instruction::Or, Op, Op1, "", BO);
    BO->replaceAllUsesWith(Op);
  }

  void xorSubstitution(BinaryOperator *BO) {
    auto *Op = BinaryOperator::CreateNot(BO->getOperand(0), "", BO);
    Op = BinaryOperator::Create(Instruction::And, BO->getOperand(1), Op, "", BO);
    auto *Op1 = BinaryOperator::CreateNot(BO->getOperand(1), "", BO);
    Op1 = BinaryOperator::Create(Instruction::And, BO->getOperand(0), Op1, "", BO);
    Op = BinaryOperator::Create(Instruction::Or, Op, Op1, "", BO);
    BO->replaceAllUsesWith(Op);
  }

  void xorSubstitutionRand(BinaryOperator *BO) {
    auto *Ty = cast<IntegerType>(BO->getType());
    auto *Co = ConstantInt::get(Ty, llvm::cryptoutils->get_uint64_t());

    auto *Op = BinaryOperator::CreateNot(BO->getOperand(0), "", BO);
    Op = BinaryOperator::Create(Instruction::And, Co, Op, "", BO);
    auto *Opr = BinaryOperator::CreateNot(Co, "", BO);
    auto *Op1 =
        BinaryOperator::Create(Instruction::And, BO->getOperand(0), Opr, "", BO);
    auto *Op2 = BinaryOperator::CreateNot(BO->getOperand(1), "", BO);
    Op2 = BinaryOperator::Create(Instruction::And, Op2, Co, "", BO);
    auto *Op3 =
        BinaryOperator::Create(Instruction::And, BO->getOperand(1), Opr, "", BO);
    Op = BinaryOperator::Create(Instruction::Or, Op, Op1, "", BO);
    Op1 = BinaryOperator::Create(Instruction::Or, Op2, Op3, "", BO);
    Op = BinaryOperator::Create(Instruction::Xor, Op, Op1, "", BO);
    BO->replaceAllUsesWith(Op);
  }

  void addMBA1(BinaryOperator *BO) {
    if (BO->getOpcode() != Instruction::Add)
      return;

    auto *XorOp = BinaryOperator::Create(Instruction::Xor, BO->getOperand(0),
                                         BO->getOperand(1), "", BO);
    auto *AndOp = BinaryOperator::Create(Instruction::And, BO->getOperand(0),
                                         BO->getOperand(1), "", BO);
    auto *Shl = BinaryOperator::Create(
        Instruction::Shl, AndOp, ConstantInt::get(cast<IntegerType>(BO->getType()), 1), "",
        BO);
    auto *Result = BinaryOperator::Create(Instruction::Add, XorOp, Shl, "", BO);
    BO->replaceAllUsesWith(Result);
  }

  void addMBA2(BinaryOperator *BO) {
    if (BO->getOpcode() != Instruction::Add)
      return;

    auto *OrOp = BinaryOperator::Create(Instruction::Or, BO->getOperand(0),
                                        BO->getOperand(1), "", BO);
    auto *AndOp = BinaryOperator::Create(Instruction::And, BO->getOperand(0),
                                         BO->getOperand(1), "", BO);
    auto *Result = BinaryOperator::Create(Instruction::Add, OrOp, AndOp, "", BO);
    BO->replaceAllUsesWith(Result);
  }

  void addMBA3(BinaryOperator *BO) {
    if (BO->getOpcode() != Instruction::Add)
      return;

    auto *OrOp = BinaryOperator::Create(Instruction::Or, BO->getOperand(0),
                                        BO->getOperand(1), "", BO);
    auto *Shl = BinaryOperator::Create(
        Instruction::Shl, OrOp, ConstantInt::get(cast<IntegerType>(BO->getType()), 1), "",
        BO);
    auto *XorOp = BinaryOperator::Create(Instruction::Xor, BO->getOperand(0),
                                         BO->getOperand(1), "", BO);
    auto *Result = BinaryOperator::Create(Instruction::Sub, Shl, XorOp, "", BO);
    BO->replaceAllUsesWith(Result);
  }

  void subMBA1(BinaryOperator *BO) {
    if (BO->getOpcode() != Instruction::Sub)
      return;

    auto *XorOp = BinaryOperator::Create(Instruction::Xor, BO->getOperand(0),
                                         BO->getOperand(1), "", BO);
    auto *NotX = BinaryOperator::CreateNot(BO->getOperand(0), "", BO);
    auto *AndOp = BinaryOperator::Create(Instruction::And, NotX, BO->getOperand(1),
                                         "", BO);
    auto *Shl = BinaryOperator::Create(
        Instruction::Shl, AndOp, ConstantInt::get(cast<IntegerType>(BO->getType()), 1), "",
        BO);
    auto *Result = BinaryOperator::Create(Instruction::Sub, XorOp, Shl, "", BO);
    BO->replaceAllUsesWith(Result);
  }

  void subMBA2(BinaryOperator *BO) {
    if (BO->getOpcode() != Instruction::Sub)
      return;

    auto *NotY = BinaryOperator::CreateNot(BO->getOperand(1), "", BO);
    auto *NotX = BinaryOperator::CreateNot(BO->getOperand(0), "", BO);
    auto *And1 = BinaryOperator::Create(Instruction::And, BO->getOperand(0), NotY,
                                        "", BO);
    auto *And2 = BinaryOperator::Create(Instruction::And, NotX, BO->getOperand(1),
                                        "", BO);
    auto *Result = BinaryOperator::Create(Instruction::Sub, And1, And2, "", BO);
    BO->replaceAllUsesWith(Result);
  }

  void subMBA3(BinaryOperator *BO) {
    if (BO->getOpcode() != Instruction::Sub)
      return;

    auto *NotY = BinaryOperator::CreateNot(BO->getOperand(1), "", BO);
    auto *AndOp = BinaryOperator::Create(Instruction::And, BO->getOperand(0), NotY,
                                         "", BO);
    auto *Shl = BinaryOperator::Create(
        Instruction::Shl, AndOp, ConstantInt::get(cast<IntegerType>(BO->getType()), 1), "",
        BO);
    auto *XorOp = BinaryOperator::Create(Instruction::Xor, BO->getOperand(0),
                                         BO->getOperand(1), "", BO);
    auto *Result = BinaryOperator::Create(Instruction::Sub, Shl, XorOp, "", BO);
    BO->replaceAllUsesWith(Result);
  }

  void andMBA1(BinaryOperator *BO) {
    auto *OrOp = BinaryOperator::Create(Instruction::Or, BO->getOperand(0),
                                        BO->getOperand(1), "", BO);
    auto *XorOp = BinaryOperator::Create(Instruction::Xor, BO->getOperand(0),
                                         BO->getOperand(1), "", BO);
    auto *Result = BinaryOperator::Create(Instruction::Sub, OrOp, XorOp, "", BO);
    BO->replaceAllUsesWith(Result);
  }

  void andMBA2(BinaryOperator *BO) {
    auto *NotX = BinaryOperator::CreateNot(BO->getOperand(0), "", BO);
    auto *NotY = BinaryOperator::CreateNot(BO->getOperand(1), "", BO);
    auto *OrOp = BinaryOperator::Create(Instruction::Or, NotX, NotY, "", BO);
    auto *Result = BinaryOperator::CreateNot(OrOp, "", BO);
    BO->replaceAllUsesWith(Result);
  }

  void orMBA1(BinaryOperator *BO) {
    auto *AndOp = BinaryOperator::Create(Instruction::And, BO->getOperand(0),
                                         BO->getOperand(1), "", BO);
    auto *XorOp = BinaryOperator::Create(Instruction::Xor, BO->getOperand(0),
                                         BO->getOperand(1), "", BO);
    auto *Result = BinaryOperator::Create(Instruction::Add, AndOp, XorOp, "", BO);
    BO->replaceAllUsesWith(Result);
  }

  void orMBA2(BinaryOperator *BO) {
    auto *NotX = BinaryOperator::CreateNot(BO->getOperand(0), "", BO);
    auto *NotY = BinaryOperator::CreateNot(BO->getOperand(1), "", BO);
    auto *AndOp = BinaryOperator::Create(Instruction::And, NotX, NotY, "", BO);
    auto *Result = BinaryOperator::CreateNot(AndOp, "", BO);
    BO->replaceAllUsesWith(Result);
  }

  void xorMBA1(BinaryOperator *BO) {
    auto *OrOp = BinaryOperator::Create(Instruction::Or, BO->getOperand(0),
                                        BO->getOperand(1), "", BO);
    auto *AndOp = BinaryOperator::Create(Instruction::And, BO->getOperand(0),
                                         BO->getOperand(1), "", BO);
    auto *Result = BinaryOperator::Create(Instruction::Sub, OrOp, AndOp, "", BO);
    BO->replaceAllUsesWith(Result);
  }

  void xorMBA2(BinaryOperator *BO) {
    auto *OrOp = BinaryOperator::Create(Instruction::Or, BO->getOperand(0),
                                        BO->getOperand(1), "", BO);
    auto *NotX = BinaryOperator::CreateNot(BO->getOperand(0), "", BO);
    auto *NotY = BinaryOperator::CreateNot(BO->getOperand(1), "", BO);
    auto *OrNot = BinaryOperator::Create(Instruction::Or, NotX, NotY, "", BO);
    auto *Result = BinaryOperator::Create(Instruction::And, OrOp, OrNot, "", BO);
    BO->replaceAllUsesWith(Result);
  }
};
} // namespace

char Substitution::ID = 0;

FunctionPass *llvm::createSubstitutionPass(unsigned PointerSize) {
  return new Substitution(PointerSize);
}

FunctionPass *llvm::createSubstitutionPass(unsigned PointerSize, bool Flag,
                                           ObfuscationOptions *Options) {
  return new Substitution(PointerSize, Flag, Options);
}

INITIALIZE_PASS(Substitution, "sub", "Enable IR Substitution Obfuscation", false,
                false)
