#include "llvm/ADT/Statistic.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/PassManager.h"
#include "llvm/Passes/PassBuilder.h"
#include "llvm/Passes/PassPlugin.h"

using namespace llvm;

#define DEBUG_TYPE "ppprofiler2args"

ALWAYS_ENABLED_STATISTIC(
    NumOfTwoArgFunc,
    "Number of instrumented functions with two arguments.");

namespace {
class PPProfiler2ArgsIRPass
    : public PassInfoMixin<PPProfiler2ArgsIRPass> {
public:
  PreservedAnalyses run(Module &M,
                        ModuleAnalysisManager &AM);

private:
  void instrument(Function &F, Function *EnterFn,
                  Function *ExitFn);
};
} // namespace

void PPProfiler2ArgsIRPass::instrument(Function &F,
                                       Function *EnterFn,
                                       Function *ExitFn) {
  ++NumOfTwoArgFunc;

  IRBuilder<> Builder(&*F.getEntryBlock().begin());
  GlobalVariable *FnName =
      Builder.CreateGlobalString(F.getName());
  Builder.CreateCall(EnterFn->getFunctionType(), EnterFn,
                     {FnName});

  for (BasicBlock &BB : F) {
    for (Instruction &Inst : BB) {
      if (Inst.getOpcode() == Instruction::Ret) {
        Builder.SetInsertPoint(&Inst);
        Builder.CreateCall(ExitFn->getFunctionType(),
                           ExitFn, {FnName});
      }
    }
  }
}

PreservedAnalyses
PPProfiler2ArgsIRPass::run(Module &M,
                           ModuleAnalysisManager &AM) {
  if (M.getFunction("__ppp_enter") ||
      M.getFunction("__ppp_exit")) {
    return PreservedAnalyses::all();
  }

  Type *VoidTy = Type::getVoidTy(M.getContext());
  PointerType *PtrTy =
      PointerType::getUnqual(M.getContext());
  FunctionType *EnterExitFty =
      FunctionType::get(VoidTy, {PtrTy}, false);
  Function *EnterFn = Function::Create(
      EnterExitFty, GlobalValue::ExternalLinkage,
      "__ppp_enter", M);
  Function *ExitFn = Function::Create(
      EnterExitFty, GlobalValue::ExternalLinkage,
      "__ppp_exit", M);

  bool Changed = false;
  for (auto &F : M.functions()) {
    if (!F.isDeclaration() && F.hasName() &&
        F.arg_size() == 2) {
      instrument(F, EnterFn, ExitFn);
      Changed = true;
    }
  }
  return Changed ? PreservedAnalyses::none()
                 : PreservedAnalyses::all();
}

void RegisterCB(PassBuilder &PB) {
  PB.registerPipelineParsingCallback(
      [](StringRef Name, ModulePassManager &MPM,
         ArrayRef<PassBuilder::PipelineElement>) {
        if (Name == "ppprofiler-2args") {
          MPM.addPass(PPProfiler2ArgsIRPass());
          return true;
        }
        return false;
      });
}

llvm::PassPluginLibraryInfo
getPPProfiler2ArgsPluginInfo() {
  return {LLVM_PLUGIN_API_VERSION, "PPProfiler2Args",
          "v0.1", RegisterCB};
}

#ifndef LLVM_PPPROFILER2ARGS_LINK_INTO_TOOLS
extern "C" LLVM_ATTRIBUTE_WEAK ::llvm::PassPluginLibraryInfo
llvmGetPassPluginInfo() {
  return getPPProfiler2ArgsPluginInfo();
}
#endif
