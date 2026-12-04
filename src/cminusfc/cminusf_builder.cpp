#include "cminusf_builder.hpp"
#include "BasicBlock.hpp"
#include "Constant.hpp"
#include "Function.hpp"
#include "IRBuilder.hpp"
#include "Module.hpp"
#include "Value.hpp"
#include "ast.hpp"
#include <cstddef>
#include <string>

#define CONST_FP(num) ConstantFP::get((float)num, module.get())
#define CONST_INT(num) ConstantInt::get(num, module.get())

static void abortWithMessage(const std::string &m) {
    std::cerr << "Abort due to error: " << m << ". Contact with TAs to solve your problem." << std::endl;
    std::abort();
}

// types
Type *VOID_T;
Type *INT1_T;
Type *INT32_T;
Type *INT32PTR_T;
Type *FLOAT_T;
Type *FLOATPTR_T;

static Type* getTypeFromCminusType(CminusType ty) {
    switch (ty) {
    case TYPE_INT:
        return INT32_T;
    case TYPE_FLOAT:
        return FLOAT_T;
    default:
        return VOID_T;
    }
}

/*
 * use CMinusfBuilder::Scope to construct scopes
 * scope.enter: enter a new scope
 * scope.exit: exit current scope
 * scope.push: add a new binding to current scope
 * scope.find: find and return the value bound to the name
 */

Value* CminusfBuilder::visit(ASTProgram &node) {
    VOID_T = module->get_void_type();
    INT1_T = module->get_int1_type();
    INT32_T = module->get_int32_type();
    INT32PTR_T = module->get_int32_ptr_type();
    FLOAT_T = module->get_float_type();
    FLOATPTR_T = module->get_float_ptr_type();

    Value *ret_val = nullptr;
    for (auto &decl : node.declarations) {
        ret_val = decl->accept(*this);
    }
    return ret_val;
}

Value* CminusfBuilder::visit(ASTNum &node) {
    // DONE: This function is empty now.
    // Add some code here.
    switch (node.type) {
    case TYPE_INT:
        return CONST_INT(node.i_val);
    case TYPE_FLOAT:
        return CONST_FP(node.f_val);
    default:
        abortWithMessage("UKE in CminusfBuilder::visit(ASTNum &)");
    }
    return nullptr;
}

Value* CminusfBuilder::visit(ASTVarDeclaration &node) {
    // DONE: This function is empty now.
    // Add some code here.
    auto ty = getTypeFromCminusType(node.type);
    if (node.num) {
        if (node.num->i_val > 0) {
            ty = module->get_array_type(ty, node.num->i_val);
        } else {
            abortWithMessage("\'" + node.id + "\' declared as an array with a non-positive size in CminusfBuilder::visit(ASTVarDeclaration &)");
        }
    }
    Value *var = nullptr;
    if (scope.in_global()) {
        var = GlobalVariable::create(node.id, module.get(), ty, false, ConstantZero::get(ty, module.get()));
    } else {
        auto bb = builder->get_insert_block();
        builder->set_insert_point(context.func->get_entry_block());
        var = builder->create_alloca_begin(ty);
        builder->set_insert_point(bb);
    }
    if (scope.push(node.id, var)) {
        return var;
    }
    abortWithMessage("Redefinition of \'" + node.id + "\' in CminusfBuilder::visit(ASTVarDeclaration &)");
    return nullptr;
}

Value* CminusfBuilder::visit(ASTFunDeclaration &node) {
    FunctionType *fun_type;
    Type *ret_type;
    std::vector<Type *> param_types;
    if (node.type == TYPE_INT)
        ret_type = INT32_T;
    else if (node.type == TYPE_FLOAT)
        ret_type = FLOAT_T;
    else
        ret_type = VOID_T;

    for (auto &param : node.params) {
        // DONE: Please accomplish param_types.
        context.param_type = getTypeFromCminusType(param->type);
        if (param->isarray) {
            context.param_type = module->get_pointer_type(context.param_type);
        }
        param_types.push_back(context.param_type);
    }

    fun_type = FunctionType::get(ret_type, param_types);
    auto func = Function::create(fun_type, node.id, module.get());
    scope.push(node.id, func);
    context.func = func;
    auto funBB = BasicBlock::create(module.get(), "entry", func);
    builder->set_insert_point(funBB);
    scope.enter();
    std::vector<Value *> args;
    for (auto &arg : func->get_args()) {
        args.push_back(&arg);
    }
    for (unsigned int i = 0; i < node.params.size(); ++i) {
        // DONE: You need to deal with params and store them in the scope.
        context.param_type = param_types[i];
        auto var = node.params[i]->accept(*this);
        builder->create_store(args[i], var);
        if (not scope.push(node.params[i]->id, var)) {
            abortWithMessage("Redefinition of parameter \'" + node.params[i]->id + "\' in CminusfBuilder::visit(ASTFunDeclaration &)");
        }
    }
    node.compound_stmt->accept(*this);
    if (not builder->get_insert_block()->is_terminated()) 
    {
        if (context.func->get_return_type()->is_void_type())
            builder->create_void_ret();
        else if (context.func->get_return_type()->is_float_type())
            builder->create_ret(CONST_FP(0.));
        else
            builder->create_ret(CONST_INT(0));
    }
    scope.exit();
    return nullptr;
}

Value* CminusfBuilder::visit(ASTParam &node) {
    // DONE: This function is empty now.
    // Add some code here.
    context.is_funny = true;
    return builder->create_alloca_begin(context.param_type);
}

Value* CminusfBuilder::visit(ASTCompoundStmt &node) {
    // DONE: This function is not complete.
    // You may need to add some code here
    // to deal with complex statements. 

    bool is_funny = context.is_funny;
    context.is_funny = false;
    if (not is_funny) scope.enter();

    for (auto &decl : node.local_declarations) {
        decl->accept(*this);
    }

    for (auto &stmt : node.statement_list) {
        stmt->accept(*this);
        if (builder->get_insert_block()->is_terminated())
            break;
    }

    if (not is_funny) scope.exit();
    return nullptr;
}

Value* CminusfBuilder::visit(ASTExpressionStmt &node) {
    // DONE: This function is empty now.
    // Add some code here.
    if (node.expression) {
        return node.expression->accept(*this);
    }
    return nullptr;
}

static Value* instEqZero(IRBuilder *builder, Value* value, Value* zero) {
    if (value->get_type()->is_int32_type()) {
        return builder->create_icmp_eq(value, zero);
    }
    if (value->get_type()->is_float_type()) {
        return builder->create_fcmp_eq(value, zero);
    }
    abortWithMessage("UKE in condition");
    return nullptr;
}

Value* CminusfBuilder::visit(ASTSelectionStmt &node) {
    // DONE: This function is empty now.
    // Add some code here.
    auto bbFirst = BasicBlock::create(module.get(), "", context.func);
    auto bbSecond = BasicBlock::create(module.get(), "", context.func);

    auto expr = node.expression->accept(*this);
    auto zero = ConstantZero::get(expr->get_type(), module.get());
    auto cond = instEqZero(builder.get(), expr, zero);
    builder->create_cond_br(cond, bbSecond, bbFirst);

    if (node.else_statement) {
        builder->set_insert_point(bbSecond);
        bbSecond = BasicBlock::create(module.get(), "", context.func);
        node.else_statement->accept(*this);
        if (not builder->get_insert_block()->is_terminated()) {
            builder->create_br(bbSecond);
        }
    }

    builder->set_insert_point(bbFirst);
    node.if_statement->accept(*this);
    if (not builder->get_insert_block()->is_terminated()) {
        builder->create_br(bbSecond);
    }

    builder->set_insert_point(bbSecond);
    return nullptr;
}

Value* CminusfBuilder::visit(ASTIterationStmt &node) {
    // DONE: This function is empty now.
    // Add some code here.
    auto bbEval = BasicBlock::create(module.get(), "", context.func);
    auto bbBelow = BasicBlock::create(module.get(), "", context.func);
    auto bbBeyond = BasicBlock::create(module.get(), "", context.func);

    builder->create_br(bbEval);
    builder->set_insert_point(bbEval);
    auto expr = node.expression->accept(*this);
    auto zero = ConstantZero::get(expr->get_type(), module.get());
    auto cond = instEqZero(builder.get(), expr, zero);
    builder->create_cond_br(cond, bbBeyond, bbBelow);

    builder->set_insert_point(bbBelow);
    node.statement->accept(*this);
    if (not builder->get_insert_block()->is_terminated()) {
        builder->create_br(bbEval);
    }

    builder->set_insert_point(bbBeyond);
    return nullptr;
}

static Value* instConvert(IRBuilder *builder, Value* value, Type* type) {
    if (value->get_type()->get_type_id() == type->get_type_id()) {
        return value;
    }
    {
        bool fromFp = value->get_type()->is_float_type();
        bool toSi = type->is_int32_type();
        if (fromFp && toSi) {
            return builder->create_fptosi(value, type);
        }
    }
    {
        bool fromSi = value->get_type()->is_int32_type();
        bool toFp = type->is_float_type();
        if (fromSi && toFp) {
            return builder->create_sitofp(value, type);
        }
    }
    abortWithMessage("UKE in conversion");
    return nullptr;
}

Value* CminusfBuilder::visit(ASTReturnStmt &node) {
    if (node.expression == nullptr) {
        builder->create_void_ret();
        return nullptr;
    } else {
        // DONE: The given code is incomplete.
        // You need to solve other return cases (e.g. return an integer).
        auto expr = node.expression->accept(*this);
        auto res = instConvert(builder.get(), expr, context.func->get_return_type());
        builder->create_ret(res);
    }
    return nullptr;
}

Value* CminusfBuilder::visit(ASTVar &node) {
    // DONE: This function is empty now.
    // Add some code here.
    bool is_varref = context.is_varref;
    context.is_varref = false;

    auto var = scope.find(node.id);
    if (node.expression) {
        if (var->get_type()->get_pointer_element_type()->is_array_type()) {
            var = builder->create_gep(var, std::vector<Value *>{CONST_INT(0), CONST_INT(0)});
        } else if (var->get_type()->get_pointer_element_type()->is_pointer_type()) {
            var = builder->create_load(var);
        } else {
            abortWithMessage("\'" + node.id + "\' is not an array in CminusfBuilder::visit(ASTVar &)");
        }
        auto expr = node.expression->accept(*this);
        auto idx = instConvert(builder.get(), expr, INT32_T);

        auto negidx = builder->create_icmp_lt(idx, CONST_INT(0));
        auto bbNegidx = BasicBlock::create(module.get(), "", context.func);
        auto bbXdigen = BasicBlock::create(module.get(), "", context.func);
        builder->create_cond_br(negidx, bbNegidx, bbXdigen);
        builder->set_insert_point(bbNegidx);
        builder->create_call(scope.find("neg_idx_except"), std::vector<Value *>{});
        builder->create_br(bbXdigen);
        builder->set_insert_point(bbXdigen);

        var = builder->create_gep(var, std::vector<Value *>{idx});
    }
    if (not is_varref) {
        if (var->get_type()->get_pointer_element_type()->is_array_type()) {
            var = builder->create_gep(var, std::vector<Value *>{CONST_INT(0), CONST_INT(0)});
        } else {
            var = builder->create_load(var);
        }
    }
    return var;
}

Value* CminusfBuilder::visit(ASTAssignExpression &node) {
    // DONE: This function is empty now.
    // Add some code here.
    context.is_varref = true;
    auto var = node.var->accept(*this);
    auto expr = node.expression->accept(*this);
    auto res = instConvert(builder.get(), expr, var->get_type()->get_pointer_element_type());
    builder->create_store(res, var);
    return res;
}

static Value* opper(
    IRBuilder *builder, Value *expr_l, Value *expr_r,
    Value *(*opInt)(IRBuilder *, Value *, Value *),
    Value *(*opFloat)(IRBuilder *, Value *, Value *)
) {
    bool isInt_l = expr_l->get_type()->is_int32_type();
    bool isInt_r = expr_r->get_type()->is_int32_type();
    if (isInt_l && isInt_r) {
        return opInt(builder, expr_l, expr_r);
    } else {
        expr_l = instConvert(builder, expr_l, FLOAT_T);
        expr_r = instConvert(builder, expr_r, FLOAT_T);
        return opFloat(builder, expr_l, expr_r);
    }
}

static Value* opSimpExprIntLE(IRBuilder *builder, Value *expr_l, Value *expr_r) {
    return builder->create_icmp_le(expr_l, expr_r);
}

static Value* opSimpExprIntLT(IRBuilder *builder, Value *expr_l, Value *expr_r) {
    return builder->create_icmp_lt(expr_l, expr_r);
}

static Value* opSimpExprIntGT(IRBuilder *builder, Value *expr_l, Value *expr_r) {
    return builder->create_icmp_gt(expr_l, expr_r);
}

static Value* opSimpExprIntGE(IRBuilder *builder, Value *expr_l, Value *expr_r) {
    return builder->create_icmp_ge(expr_l, expr_r);
}

static Value* opSimpExprIntEQ(IRBuilder *builder, Value *expr_l, Value *expr_r) {
    return builder->create_icmp_eq(expr_l, expr_r);
}

static Value* opSimpExprIntNEQ(IRBuilder *builder, Value *expr_l, Value *expr_r) {
    return builder->create_icmp_ne(expr_l, expr_r);
}

static Value* opSimpExprFloatLE(IRBuilder *builder, Value *expr_l, Value *expr_r) {
    return builder->create_fcmp_le(expr_l, expr_r);
}

static Value* opSimpExprFloatLT(IRBuilder *builder, Value *expr_l, Value *expr_r) {
    return builder->create_fcmp_lt(expr_l, expr_r);
}

static Value* opSimpExprFloatGT(IRBuilder *builder, Value *expr_l, Value *expr_r) {
    return builder->create_fcmp_gt(expr_l, expr_r);
}

static Value* opSimpExprFloatGE(IRBuilder *builder, Value *expr_l, Value *expr_r) {
    return builder->create_fcmp_ge(expr_l, expr_r);
}

static Value* opSimpExprFloatEQ(IRBuilder *builder, Value *expr_l, Value *expr_r) {
    return builder->create_fcmp_eq(expr_l, expr_r);
}

static Value* opSimpExprFloatNEQ(IRBuilder *builder, Value *expr_l, Value *expr_r) {
    return builder->create_fcmp_ne(expr_l, expr_r);
}

Value* CminusfBuilder::visit(ASTSimpleExpression &node) {
    // DONE: This function is empty now.
    // Add some code here.
    auto expr_l = node.additive_expression_l->accept(*this);
    if (node.additive_expression_r == nullptr) {
        return expr_l;
    }
    auto expr_r = node.additive_expression_r->accept(*this);
    Value *(*opInt)(IRBuilder *, Value *, Value *) = nullptr;
    Value *(*opFloat)(IRBuilder *, Value *, Value *) = nullptr;
    switch (node.op) {
        case OP_LE:
            opInt = opSimpExprIntLE;
            opFloat = opSimpExprFloatLE;
            break;
        case OP_LT:
            opInt = opSimpExprIntLT;
            opFloat = opSimpExprFloatLT;
            break;
        case OP_GT:
            opInt = opSimpExprIntGT;
            opFloat = opSimpExprFloatGT;
            break;
        case OP_GE:
            opInt = opSimpExprIntGE;
            opFloat = opSimpExprFloatGE;
            break;
        case OP_EQ:
            opInt = opSimpExprIntEQ;
            opFloat = opSimpExprFloatEQ;
            break;
        case OP_NEQ:
            opInt = opSimpExprIntNEQ;
            opFloat = opSimpExprFloatNEQ;
            break;
        default:
            abortWithMessage("UKE in CminusfBuilder::visit(ASTSimpleExpression &)");
    }
    auto res = opper(builder.get(), expr_l, expr_r, opInt, opFloat);
    return builder->create_zext(res, INT32_T);
}

static Value* opAddExprIntPLUS(IRBuilder *builder, Value *expr_l, Value *expr_r) {
    return builder->create_iadd(expr_l, expr_r);
}

static Value* opAddExprIntMINUS(IRBuilder *builder, Value *expr_l, Value *expr_r) {
    return builder->create_isub(expr_l, expr_r);
}

static Value* opAddExprFloatPLUS(IRBuilder *builder, Value *expr_l, Value *expr_r) {
    return builder->create_fadd(expr_l, expr_r);
}

static Value* opAddExprFloatMINUS(IRBuilder *builder, Value *expr_l, Value *expr_r) {
    return builder->create_fsub(expr_l, expr_r);
}

Value* CminusfBuilder::visit(ASTAdditiveExpression &node) {
    // DONE: This function is empty now.
    // Add some code here.
    if (node.additive_expression == nullptr) return node.term->accept(*this);

    auto expr_l = node.additive_expression->accept(*this);
    auto expr_r = node.term->accept(*this);
    Value *(*opInt)(IRBuilder *, Value *, Value *) = nullptr;
    Value *(*opFloat)(IRBuilder *, Value *, Value *) = nullptr;
    switch (node.op) {
        case OP_PLUS:
            opInt = opAddExprIntPLUS;
            opFloat = opAddExprFloatPLUS;
            break;
        case OP_MINUS:
            opInt = opAddExprIntMINUS;
            opFloat = opAddExprFloatMINUS;
            break;
        default:
            abortWithMessage("UKE in CminusfBuilder::visit(ASTAdditiveExpression &)");
    }
    return opper(builder.get(), expr_l, expr_r, opInt, opFloat);
}

static Value* opTermIntMUL(IRBuilder *builder, Value *expr_l, Value *expr_r) {
    return builder->create_imul(expr_l, expr_r);
}

static Value* opTermIntDIV(IRBuilder *builder, Value *expr_l, Value *expr_r) {
    return builder->create_isdiv(expr_l, expr_r);
}

static Value* opTermFloatMUL(IRBuilder *builder, Value *expr_l, Value *expr_r) {
    return builder->create_fmul(expr_l, expr_r);
}

static Value* opTermFloatDIV(IRBuilder *builder, Value *expr_l, Value *expr_r) {
    return builder->create_fdiv(expr_l, expr_r);
}

Value* CminusfBuilder::visit(ASTTerm &node) {
    // DONE: This function is empty now.
    // Add some code here.
    if (node.term == nullptr) return node.factor->accept(*this);

    auto expr_l = node.term->accept(*this);
    auto expr_r = node.factor->accept(*this);
    Value *(*opInt)(IRBuilder *, Value *, Value *) = nullptr;
    Value *(*opFloat)(IRBuilder *, Value *, Value *) = nullptr;
    switch (node.op) {
        case OP_MUL:
            opInt = opTermIntMUL;
            opFloat = opTermFloatMUL;
            break;
        case OP_DIV:
            opInt = opTermIntDIV;
            opFloat = opTermFloatDIV;
            break;
        default:
            abortWithMessage("UKE in CminusfBuilder::visit(ASTTerm &)");
    }
    return opper(builder.get(), expr_l, expr_r, opInt, opFloat);
}

Value* CminusfBuilder::visit(ASTCall &node) {
    // DONE: This function is empty now.
    // Add some code here.
    auto valCallee = scope.find(node.id);
    if (not valCallee->get_type()->is_function_type()) {
        abortWithMessage("Called \'" + node.id + "\' is not a function in CminusfBuilder::visit(ASTCall &)");
    }
    auto funcallee = static_cast<Function *>(valCallee);
    auto funtyCallee = funcallee->get_function_type();
    unsigned argc = funtyCallee->get_num_of_args();
    if (node.args.size() != argc) {
        abortWithMessage("No matching function for call to \'" + node.id + "\' in CminusfBuilder::visit(ASTCall &)");
    }
    std::vector<Value *> args;
    for (unsigned i = 0; i < argc; i++) {
        auto val = node.args[i]->accept(*this);
        auto res = instConvert(builder.get(), val, funtyCallee->get_param_type(i));
        args.push_back(res);
    }
    return builder->create_call(funcallee, args);
}
