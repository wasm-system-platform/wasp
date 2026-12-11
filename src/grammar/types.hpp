#pragma once

#include <cstdint>
#include <fstream>
#include <vector>

#include "util/byte_cursor.hpp"
#include "util/error_handling.hpp"
#include "util/hash.hpp"

namespace grammar {

/******************/
/* Reference Type */
/******************/

struct ReferenceType {
public:
    static Expected<ReferenceType> parse(ByteCursor& in);

    std::string toString() const;

protected:
    enum class Type {
        funcref = 0x70,
        externref = 0x6F,
    } type_;

private:
    ReferenceType(Type type);
};

/**************/
/* Value Type */
/**************/

struct ValueType {
public:
    enum class Type {
        i32 = 0x7F,
        i64 = 0x7E,
        f32 = 0x7D,
        f64 = 0x7C,
        v128 = 0x7B,
        funcref = 0x70,
        externref = 0x6F,
    };

    ValueType(Type type) : type_(type) {}

    static Expected<ValueType> parse(ByteCursor& in);

    Type getType() const { return type_; }

    std::string toString() const;

private:
    Type type_;
};

struct ExpectedType {
public:
    static Expected<ExpectedType> parse(ByteCursor& in);

    ExpectedType(std::vector<ValueType>&& value_types)
        : value_types_(std::move(value_types)) {}

    const std::vector<ValueType>& getValueTypes() const { return value_types_; }

    std::string toString() const;

private:
    std::vector<ValueType> value_types_;
};

struct FunctionType {
public:
    static Expected<FunctionType> parse(ByteCursor& in);

    const ExpectedType& getParamTypes() const { return param_types_; }

    const ExpectedType& getResultTypes() const { return result_types_; }

    std::string toString() const;

    size_t getNumParams() const { return param_types_.getValueTypes().size(); }

    size_t getNumResults() const {
        return result_types_.getValueTypes().size();
    }

    std::ptrdiff_t getStackEffect() const {
        return static_cast<std::ptrdiff_t>(
                   result_types_.getValueTypes().size()) -
               static_cast<std::ptrdiff_t>(param_types_.getValueTypes().size());
    }

private:
    ExpectedType param_types_;
    ExpectedType result_types_;

    FunctionType(const ExpectedType& param_types,
                 const ExpectedType& result_types);
};

/**********/
/* Limits */
/**********/

struct Limits {
public:
    static Expected<Limits> parse(ByteCursor& in);

    std::string toString() const;

protected:
    uint8_t flags_;
    uint32_t min_;
    uint32_t max_;

    Limits(uint8_t flag, uint32_t min, uint32_t max);
};

/****************/
/* Memory Types */
/****************/

struct MemoryType : Limits {
public:
    static Expected<MemoryType> parse(ByteCursor& in);

    uint32_t getInitial() const { return min_; }

    uint32_t getMax() const { return max_; }

    bool isShared() const { return flags_ == 0x02 || flags_ == 0x03; }

    std::string toString() const;

private:
    MemoryType(const Limits& limits);
};

/***************/
/* Table Types */
/***************/

struct TableType : public ReferenceType, public Limits {
public:
    static Expected<TableType> parse(ByteCursor& in);

    std::string toString() const;

private:
    TableType(const ReferenceType& ref_type, const Limits& limits);
};

/****************/
/* Global Types */
/****************/

struct GlobalType : ValueType {
public:
    static Expected<GlobalType> parse(ByteCursor& in);

    std::string toString() const;

private:
    bool is_mutable_;

    GlobalType(ValueType&& val_type, bool is_mutable)
        : ValueType(std::move(val_type)), is_mutable_(is_mutable) {}
};

} // namespace grammar
