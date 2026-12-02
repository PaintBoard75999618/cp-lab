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

    auto funmain = Function::create(FunctionType::get(module->get_int32_type(), std::vector<Type *>{}), "main", module);
    {
        auto fun = funmain;
        auto bbentry = BasicBlock::create(module, "entry", fun);
        auto bb = bbentry;

        builder->set_insert_point(bb);
        builder->set_insert_point(fun->get_entry_block());
        auto vara = builder->create_alloca_begin(module->get_array_type(module->get_int32_type(), 10));
        builder->set_insert_point(bb);
        auto ir0 = builder->create_gep(vara, std::vector<Value *>{ConstantInt::get(0, module), ConstantInt::get(0, module)});
        builder->create_store(ConstantInt::get(10, module), ir0);
        auto ir1 = builder->create_gep(vara, std::vector<Value *>{ConstantInt::get(0, module), ConstantInt::get(1, module)});
        auto ir2 = builder->create_gep(vara, std::vector<Value *>{ConstantInt::get(0, module), ConstantInt::get(0, module)});
        auto ir3 = builder->create_load(ir2);
        auto ir4 = builder->create_imul(ir3, ConstantInt::get(2, module));
        builder->create_store(ir4, ir1);
        auto ir5 = builder->create_gep(vara, std::vector<Value *>{ConstantInt::get(0, module), ConstantInt::get(1, module)});
        auto ir6 = builder->create_load(ir5);
        builder->create_ret(ir6);
    }

    std::cout << module->print();
    delete module;
    return 0;
}
