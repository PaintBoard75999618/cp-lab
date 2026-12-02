#include "BasicBlock.hpp"
#include "Constant.hpp"
#include "Function.hpp"
#include "IRBuilder.hpp"
#include "Module.hpp"
#include "Type.hpp"
#include "Value.hpp"

#include <iostream>
#include <memory>

int main() {
    auto module = new Module();
    auto builder = new IRBuilder(nullptr, module);

    auto funcallee = Function::create(FunctionType::get(module->get_int32_type(), std::vector<Type *>{module->get_int32_type()}), "callee", module);
    {
        auto fun = funcallee;
        auto bbentry = BasicBlock::create(module, "entry", fun);
        auto bb = bbentry;

        auto parg = fun->get_args().begin();
        auto arga = &*parg;

        builder->set_insert_point(bb);
        auto vara = builder->create_alloca(module->get_int32_type());
        builder->create_store(arga, vara);
        auto ir0 = builder->create_load(vara);
        auto ir1 = builder->create_imul(ConstantInt::get(2, module), ir0);
        builder->create_ret(ir1);
    }

    auto funmain = Function::create(FunctionType::get(module->get_int32_type(), std::vector<Type *>{}), "main", module);
    {
        auto fun = funmain;
        auto bbentry = BasicBlock::create(module, "entry", fun);
        auto bb = bbentry;

        builder->set_insert_point(bb);
        auto ir0 = builder->create_call(funcallee, std::vector<Value *>{ConstantInt::get(110, module)});
        builder->create_ret(ir0);
    }

    std::cout << module->print();
    delete module;
    return 0;
}
