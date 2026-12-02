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
        auto bb3 = BasicBlock::create(module, "b3", fun);
        auto bb = bbentry;

        builder->set_insert_point(bb);
        builder->set_insert_point(fun->get_entry_block());
        auto vara = builder->create_alloca_begin(module->get_int32_type());
        builder->set_insert_point(bb);
        builder->set_insert_point(fun->get_entry_block());
        auto vari = builder->create_alloca_begin(module->get_int32_type());
        builder->set_insert_point(bb);
        builder->create_store(ConstantInt::get(10, module), vara);
        builder->create_store(ConstantInt::get(0, module), vari);
        builder->create_br(bb1);

        bb = bb1;
        builder->set_insert_point(bb);
        auto ir0 = builder->create_load(vari);
        auto ir1 = builder->create_icmp_lt(ir0, ConstantInt::get(10, module));
        builder->create_cond_br(ir1, bb2, bb3);

        bb = bb2;
        builder->set_insert_point(bb);
        auto ir2 = builder->create_load(vari);
        auto ir3 = builder->create_iadd(ir2, ConstantInt::get(1, module));
        builder->create_store(ir3, vari);
        auto ir4 = builder->create_load(vara);
        auto ir5 = builder->create_load(vari);
        auto ir6 = builder->create_iadd(ir4, ir5);
        builder->create_store(ir6, vara);
        builder->create_br(bb1);

        bb = bb3;
        builder->set_insert_point(bb);
        auto ir7 = builder->create_load(vara);
        builder->create_ret(ir7);
    }

    std::cout << module->print();
    delete module;
    return 0;
}
