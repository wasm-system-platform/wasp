#include "runtime/operations/builder.hpp"
#include "runtime/operations/operations_control.hpp"
#include "runtime/operations/operations_control_impl.hpp"
#include "runtime/operations/pairs.hpp"
#include "runtime/operations/triplets.hpp"
#include <unordered_set>

namespace runtime::operations {

Operation Builder::build() {
    std::vector<std::tuple<Collector, size_t>> collectors;
    collectors.emplace_back(std::make_unique<CollectorBase>(
                                instructions_, func_types_, 0, expected_arity_),
                            0);
    while (true) {
        auto& [collector, i] = collectors.back();
        const std::vector<grammar::Instruction>& instructions =
            collector->getInstructions();

        bool entered_nested = false;

        for (; i < instructions.size(); i++) {
            // Quadlets
            if (instructions.size() - i >= 4) {
                const std::array<grammar::Instruction, 4> vec = {
                    instructions[i],
                    instructions[i + 1],
                    instructions[i + 2],
                    instructions[i + 3],
                };

                Operation next = OperationBase::createFromVec4(
                    vec, collector->getStackHeight(), *this);
                if (next) {
                    collector->add(next);
                    i += 3;
                    continue;
                }
            }

            // Triplets
            if (instructions.size() - i >= 3) {
                const std::array<grammar::Instruction, 3> vec = {
                    instructions[i],
                    instructions[i + 1],
                    instructions[i + 2],
                };

                Operation next = OperationBase::createFromVec3(
                    vec, collector->getStackHeight(), *this);
                if (next) {
                    collector->add(next);
                    i += 2;
                    continue;
                }
            }

            // Pairs
            if (instructions.size() - i >= 2) {
                const std::array<grammar::Instruction, 2> vec = {
                    instructions[i],
                    instructions[i + 1],
                };

                if (isNestedPair(vec)) {
                    i += 2;

                    auto new_collectors =
                        createCollectors(vec, collector->getStackHeight());

                    collectors.emplace_back(std::move(new_collectors[0]), 0);
                    if (new_collectors[1])
                        collectors.emplace_back(std::move(new_collectors[1]),
                                                0);

                    entered_nested = true;
                    break;
                }
            }

            const auto& inst = instructions[i];

            if (isNested(inst)) {
                i++;

                auto new_collectors =
                    createCollectors(inst, collector->getStackHeight());

                collectors.emplace_back(std::move(new_collectors[0]), 0);
                if (new_collectors[1])
                    collectors.emplace_back(std::move(new_collectors[1]), 0);

                entered_nested = true;
                break;
            }

            Operation next =
                OperationBase::create(inst, collector->getStackHeight(), *this);
            collector->add(next);
        }

        if (entered_nested)
            continue;

        Operation result = std::get<0>(collectors.back())->finish();
        collectors.pop_back();

        if (collectors.size() == 0) {
            skipPlaceholders();
            return result;
        }

        if (result)
            std::get<0>(collectors.back())->add(result);
    }
}

bool Builder::isNested(const grammar::Instruction& inst) {
    return inst->is<grammar::Block>() || inst->is<grammar::Loop>() ||
           inst->is<grammar::IfElse>();
}

bool Builder::isNestedPair(const std::array<grammar::Instruction, 2>& vec) {
    uint16_t combined_opcode = vec[0]->getOpcode() << 8 | vec[1]->getOpcode();

    return combined_opcode == LocalGetIfElse<false>::OPCODE;
}

std::array<Collector, 2>
Builder::createCollectors(const grammar::Instruction& inst,
                          size_t stack_height) {
    if (inst->is<grammar::Block>()) {
        return {Block::collect(inst->as<grammar::Block>(), stack_height,
                               func_types_, targets_, arena_)};
    } else if (inst->is<grammar::Loop>()) {
        return {Loop::collect(inst->as<grammar::Loop>(), stack_height, *this)};
    } else if (inst->is<grammar::IfElse>()) {
        const grammar::IfElse& if_else = inst->as<grammar::IfElse>();

        if (if_else.hasElseExpression()) {
            if (if_else.hasResult())
                return IfElse<true>::collect(if_else, stack_height, *this);
            else
                return IfElse<false>::collect(if_else, stack_height, *this);
        } else {
            if (if_else.hasResult())
                return {IfThen<true>::collect(if_else, stack_height, *this)};
            else
                return {IfThen<false>::collect(if_else, stack_height, *this)};
        }
    } else {
        assert(false && "Unknown instruction type");
    }
}

std::array<Collector, 2>
Builder::createCollectors(const std::array<grammar::Instruction, 2>& vec,
                          size_t stack_height) {
    uint16_t combined_opcode = vec[0]->getOpcode() << 8 | vec[1]->getOpcode();

    if (combined_opcode == LocalGetIfElse<false>::OPCODE) {
        const auto& local_get = vec[0]->as<grammar::LocalGet>();
        const auto& if_else = vec[1]->as<grammar::IfElse>();

        if (if_else.hasElseExpression()) {
            if (if_else.hasResult())
                return LocalGetIfElse<true>::collect(if_else, stack_height,
                                                     *this, local_get,
                                                     num_locals_, stack_height);
            else
                return LocalGetIfElse<false>::collect(
                    if_else, stack_height, *this, local_get, num_locals_,
                    stack_height);
        } else {
            if (if_else.hasResult())
                return {LocalGetIfThen<true>::collect(
                            if_else, stack_height, *this, local_get,
                            num_locals_, stack_height),
                        nullptr};
            else
                return {LocalGetIfThen<false>::collect(
                            if_else, stack_height, *this, local_get,
                            num_locals_, stack_height),
                        nullptr};
        }
    } else {
        assert(false && "Unknown instruction type");
    }
}

void Builder::skipPlaceholders() {
    for (auto placeholder : std::views::reverse(placeholders_)) {
        for (auto source : placeholder->as<Placeholder>().getSources()) {
            Operation next = placeholder->getNext();
            if (next && next->is<Placeholder>()) {
                assert(next != placeholder);
                next->as<Placeholder>().addSource(source);
            }

            source->setNext(next);
        }

        for (auto branch : placeholder->as<Placeholder>().getBranches()) {
            if (branch->is<BranchIf>())
                branch->as<BranchIf>().setTarget(placeholder->getNext());
            else
                branch->setNext(placeholder->getNext());
        }
    }
}

void CollectorBase::add(Operation next) {
    std::unordered_set<Operation> visited;

    for (auto it = next; it; it = it->getNext()) {
        operations_.push_back(it);

        if (it->is<Branch>() || it->is<I32LocalSetConstBranch>())
            break;
    }

    stack_height_ += next->getStackEffect(func_types_);
}

Operation CollectorBase::do_finish() {
    /* `unreachable` and `return` are stack-polymorphic terminators: a block
     * ending in one satisfies any declared result height even though the
     * linear stack tracker sees no value. Blocks append their end marker Nop,
     * so ignore trailing Nops when looking for the terminator. */
    size_t last = operations_.size();
    while (last > 0 && (dynamic_cast<Nop*>(operations_[last - 1]) != nullptr ||
                        dynamic_cast<Builder::Placeholder*>(
                            operations_[last - 1]) != nullptr))
        --last;

    const bool ends_with_terminator =
        last > 0 &&
        (dynamic_cast<Unreachable*>(operations_[last - 1]) != nullptr ||
         dynamic_cast<Return*>(operations_[last - 1]) != nullptr ||
         dynamic_cast<Loop*>(operations_[last - 1]) != nullptr);

    if (target_height_ != stack_height_ && !ends_with_terminator) {
        fmt::println("expected height={}; actual height={}", target_height_,
                     stack_height_);
    }
    assert(target_height_ == stack_height_ || ends_with_terminator);

    for (size_t i = 0; i + 1 < operations_.size(); ++i) {
        if (operations_[i]->is<Branch>() ||
            operations_[i]->is<I32LocalSetConstBranch>())
            continue;

        if (operations_[i + 1]->is<Builder::Placeholder>()) {
            operations_[i + 1]->as<Builder::Placeholder>().addSource(
                operations_[i]);
        }

        /* Skip all no ops */
        if (operations_[i + 1]->is<Loop>()) {
            operations_[i]->setNext(operations_[i + 1]->as<Loop>().getBody());
            continue;
        }

        operations_[i]->setNext(operations_[i + 1]);
    }

    if (operations_.empty())
        return nullptr;

    Operation start = operations_[0];
    operations_.clear();

    /* Dont start with no ops */
    if (start->is<Loop>())
        start = start->as<Loop>().getBody();

    if (start->is<Builder::Placeholder>())
        start = start->getNext();

    return start;
}

} // namespace runtime::operations
