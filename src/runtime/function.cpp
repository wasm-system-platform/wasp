#include "runtime/function.hpp"
#include "runtime/instance.hpp"
#include "runtime/operations/builder.hpp"

namespace runtime {

Function
Function::create(const grammar::FunctionType& type,
                 const std::vector<grammar::FunctionType>& types,
                 const std::vector<grammar::FunctionType>& function_types,
                 const grammar::Function& func,
                 std::pmr::polymorphic_allocator<std::byte>& arena) {
    size_t num_params = type.getNumParams();
    size_t num_locals = func.getNumLocals();
    size_t total_locals = num_params + num_locals;

    operations::Builder builder(func.getBody().getInstructions(), types,
                                type.getNumResults(), total_locals, arena,
                                &function_types);
    operations::Operation body = builder.build();

    return Function(body, num_locals, total_locals, signatureFromType(type));
}

uint64_t Function::signatureFromType(const grammar::FunctionType& type) {
    const grammar::ExpectedType& result_types = type.getResultTypes();
    assert(result_types.getValueTypes().size() <= 1);

    uint64_t sig = result_types.getValueTypes().size() == 1
                       ? typeId(result_types.getValueTypes()[0])
                       : typeId<void>();

    const grammar::ExpectedType& param_types = type.getParamTypes();
    for (const grammar::ValueType& value_type : param_types.getValueTypes()) {
        constexpr uint64_t bits = 3;
        sig = (sig << bits) | typeId(value_type);
    }

    return sig;
}

uint64_t Function::typeId(const grammar::ValueType& value_type) {
    switch (value_type.getType()) {
    case grammar::ValueType::Type::i32:
        return typeId<int32_t>();
    case grammar::ValueType::Type::i64:
        return typeId<int64_t>();
    case grammar::ValueType::Type::f32:
        return typeId<float>();
    case grammar::ValueType::Type::f64:
        return typeId<double>();
    case grammar::ValueType::Type::v128:
    case grammar::ValueType::Type::funcref:
    case grammar::ValueType::Type::externref:
        assert(false && "TODO: implement me!");
    }
}

/********************/
/* Function Wrapper */
/********************/

operations::Continuation Function::Wrapper_::action(Instance& instance) {
    assert(false && "Use of deprecated Function!");
    return nullptr;
}

operations::Continuation2
Function::Wrapper_::action2(Instance& instance, Value* stack_pointer) const {
    return {nullptr, func_(instance, stack_pointer)};
}

} // namespace runtime
