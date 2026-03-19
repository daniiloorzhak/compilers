
#ifndef JIT_H
#define JIT_H

#include "llvm/ExecutionEngine/Orc/LLJIT.h"
#include "llvm/Support/Error.h"

class JIT {
private:
  std::unique_ptr<llvm::orc::LLJIT> Impl;

public:
  explicit JIT(std::unique_ptr<llvm::orc::LLJIT> Impl)
      : Impl(std::move(Impl)) {}

  static llvm::Expected<std::unique_ptr<JIT>> create();

  llvm::orc::JITDylib &getMainJITDylib() {
    return Impl->getMainJITDylib();
  }

  llvm::Error addIRModule(
      llvm::orc::ThreadSafeModule TSM,
      llvm::orc::ResourceTrackerSP RT = nullptr) {
    if (!RT)
      return Impl->addIRModule(std::move(TSM));
    return Impl->addIRModule(RT, std::move(TSM));
  }

  llvm::Expected<llvm::orc::ExecutorAddr>
  lookup(llvm::StringRef Name) {
    return Impl->lookup(Name);
  }
};

#endif
