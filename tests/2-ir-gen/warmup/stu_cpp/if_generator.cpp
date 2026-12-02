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
        auto bb1 = BasicBlock::create(module, "b1", fun);
        auto bb2 = BasicBlock::create(module, "b2", fun);
        auto bb = bbentry;

        builder->set_insert_point(bb);
        builder->set_insert_point(fun->get_entry_block());
        auto vara = builder->create_alloca_begin(module->get_float_type());
        builder->set_insert_point(bb);
        builder->create_store(ConstantFP::get(5.555, module), vara);
        auto ir0 = builder->create_load(vara);
        auto ir1 = builder->create_sitofp(ConstantInt::get(1, module), module->get_float_type());
        auto ir2 = builder->create_fcmp_gt(ir0, ir1);
        builder->create_cond_br(ir2, bb1, bb2);

        bb = bb1;
        builder->set_insert_point(bb);
        builder->create_ret(ConstantInt::get(233, module));

        bb = bb2;
        builder->set_insert_point(bb);
        builder->create_ret(ConstantInt::get(0, module));
    }

    std::cout << module->print();
    delete module;
    return 0;
}
