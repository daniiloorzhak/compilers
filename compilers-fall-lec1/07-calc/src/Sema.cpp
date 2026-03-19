#include "Sema.h"
#include "llvm/ADT/StringSet.h"
#include "llvm/Support/raw_ostream.h"
#include <cstdint>
#include <optional>

namespace {

class DeclCheck : public ASTVisitor {
  llvm::StringSet<> Scope;
  bool HasError;

  enum ErrorType { Twice, Not };

  void error(ErrorType ET, llvm::StringRef V) {
    llvm::errs() << "Variable " << V << " "
                 << (ET == Twice ? "already" : "not")
                 << " declared\n";
    HasError = true;
  }

  void divisionByZero() {
    llvm::errs() << "Division by zero in constant expression\n";
    HasError = true;
  }

  std::optional<int64_t> evalConstExpr(Expr *Node) {
    if (!Node)
      return std::nullopt;

    if (auto *FactorNode = dynamic_cast<Factor *>(Node)) {
      if (FactorNode->getKind() != Factor::Number)
        return std::nullopt;
      int64_t Value = 0;
      if (FactorNode->getVal().getAsInteger(10, Value))
        return std::nullopt;
      return Value;
    }

    auto *BinaryNode = dynamic_cast<BinaryOp *>(Node);
    if (!BinaryNode)
      return std::nullopt;

    auto Left = evalConstExpr(BinaryNode->getLeft());
    auto Right = evalConstExpr(BinaryNode->getRight());
    if (!Left || !Right)
      return std::nullopt;

    switch (BinaryNode->getOperator()) {
    case BinaryOp::Plus:
      return *Left + *Right;
    case BinaryOp::Minus:
      return *Left - *Right;
    case BinaryOp::Mul:
      return *Left * *Right;
    case BinaryOp::Div:
      if (*Right == 0)
        return std::nullopt;
      return *Left / *Right;
    }

    return std::nullopt;
  }

public:
  DeclCheck() : HasError(false) {}

  bool hasError() { return HasError; }

  virtual void visit(Factor &Node) override {
    if (Node.getKind() == Factor::Ident) {
      if (Scope.find(Node.getVal()) == Scope.end())
        error(Not, Node.getVal());
    }
  };

  virtual void visit(BinaryOp &Node) override {
    if (Node.getLeft())
      Node.getLeft()->accept(*this);
    else
      HasError = true;
    if (Node.getRight())
      Node.getRight()->accept(*this);
    else
      HasError = true;

    if (Node.getOperator() == BinaryOp::Div) {
      auto RightValue = evalConstExpr(Node.getRight());
      if (RightValue && *RightValue == 0)
        divisionByZero();
    }
  };

  virtual void visit(WithDecl &Node) override {
    for (auto I = Node.begin(), E = Node.end(); I != E; ++I) {
      if (!Scope.insert(*I).second)
        error(Twice, *I);
    }
    if (Node.getExpr())
      Node.getExpr()->accept(*this);
    else
      HasError = true;
  };
};
}

bool Sema::semantic(AST *Tree) {
  if (!Tree)
    return false;
  DeclCheck Check;
  Tree->accept(Check);
  return Check.hasError();
}
