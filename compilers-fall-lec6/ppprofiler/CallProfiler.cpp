#include "llvm/ADT/Statistic.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/PassManager.h"
#include "llvm/Passes/PassBuilder.h"
#include "llvm/Passes/PassPlugin.h"
#include "llvm/Support/CommandLine.h"

using namespace llvm;

#define DEBUG_TYPE "callprofiler"

static cl::opt<std::string> TargetFunctionName(
    "callprofiler-target",
    cl::desc("Instrument calls to the given function"),
    cl::init("getpid"));

ALWAYS_ENABLED_STATISTIC(
    NumOfInstrumentedCalls,
    "Number of instrumented calls to the target function.");

namespace {
class CallProfilerIRPass
    : public PassInfoMixin<CallProfilerIRPass> {
public:
  PreservedAnalyses run(Module &M,
                        ModuleAnalysisManager &AM);
};
} // namespace

PreservedAnalyses
CallProfilerIRPass::run(Module &M,
                        ModuleAnalysisManager &AM) {
  if (M.getFunction("__callprofiler_log"))
    return PreservedAnalyses::all();

  Type *VoidTy = Type::getVoidTy(M.getContext());
  PointerType *PtrTy =
      PointerType::getUnqual(M.getContext());
  FunctionType *LogFty =
      FunctionType::get(VoidTy, {PtrTy, PtrTy}, false);
  Function *LogFn = Function::Create(
      LogFty, GlobalValue::ExternalLinkage,
      "__callprofiler_log", M);

  bool Changed = false;
  for (Function &F : M) {
    if (F.isDeclaration() || !F.hasName() ||
        F.getName() == LogFn->getName())
      continue;

    SmallVector<CallBase *, 8> CallsToInstrument;
    for (BasicBlock &BB : F) {
      for (Instruction &Inst : BB) {
        auto *CB = dyn_cast<CallBase>(&Inst);
        if (!CB)
          continue;
        Function *Callee = CB->getCalledFunction();
        if (!Callee || Callee->isIntrinsic())
          continue;
        if (Callee->getName() == TargetFunctionName)
          CallsToInstrument.push_back(CB);
      }
    }

    for (CallBase *CB : CallsToInstrument) {
      IRBuilder<> Builder(CB);
      Function *Callee = CB->getCalledFunction();
      GlobalVariable *CallerName =
          Builder.CreateGlobalString(F.getName());
      GlobalVariable *CalleeName =
          Builder.CreateGlobalString(Callee->getName());
      Builder.CreateCall(LogFn->getFunctionType(), LogFn,
                         {CallerName, CalleeName});
      ++NumOfInstrumentedCalls;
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
        if (Name == "callprofiler") {
          MPM.addPass(CallProfilerIRPass());
          return true;
        }
        return false;
      });
}

llvm::PassPluginLibraryInfo getCallProfilerPluginInfo() {
  return {LLVM_PLUGIN_API_VERSION, "CallProfiler", "v0.1",
          RegisterCB};
}

#ifndef LLVM_CALLPROFILER_LINK_INTO_TOOLS
extern "C" LLVM_ATTRIBUTE_WEAK ::llvm::PassPluginLibraryInfo
llvmGetPassPluginInfo() {
  return getCallProfilerPluginInfo();
}
#endif
