#pragma once
#include <array>

namespace attach_cases {
enum class Value { zero, a, b, alias_a, source, alias_source, invalid };
struct Case {
    const char* name;
    Value old_value, new_value;
    int a_refs = 1;
    bool a_auto = true, shared = false, destroy_a = false, external_native = false;
};
// Inputs only. Expected slot/ref/lifetime values must be frozen from the gated
// original. These cases distinguish raw equality and release-before-validation.
inline constexpr std::array<Case, 31> all{{
    {"empty-null", Value::zero, Value::zero},
    {"empty-frame", Value::zero, Value::a, 0},
    {"empty-invalid", Value::zero, Value::invalid},
    {"empty-source", Value::zero, Value::source},
    {"empty-destroyed", Value::zero, Value::a, 1, true, false, true},
    {"frame-null", Value::a, Value::zero},
    {"frame-refs0-null", Value::a, Value::zero, 0},
    {"frame-refs0-noauto-null", Value::a, Value::zero, 0, false},
    {"same-frame-refs0", Value::a, Value::a, 0},
    {"same-frame-refs1", Value::a, Value::a},
    {"same-invalid", Value::invalid, Value::invalid},
    {"same-source", Value::source, Value::source},
    {"same-destroyed", Value::a, Value::a, 1, true, false, true},
    {"source-null", Value::source, Value::zero},
    {"invalid-frame", Value::invalid, Value::b},
    {"destroyed-frame", Value::a, Value::b, 1, true, false, true},
    {"frame-source", Value::a, Value::source},
    {"frame-invalid", Value::a, Value::invalid},
    {"replace-independent", Value::a, Value::b},
    {"replace-shared", Value::a, Value::b, 1, true, true},
    {"replace-refs0", Value::a, Value::b, 0},
    {"replace-refs0-noauto", Value::a, Value::b, 0, false},
    {"empty-alias", Value::zero, Value::alias_a, 0},
    {"same-alias", Value::alias_a, Value::alias_a, 0},
    {"alias-base-lastref", Value::alias_a, Value::a},
    {"base-alias-lastref", Value::a, Value::alias_a},
    {"base-alias-held", Value::a, Value::alias_a, 2},
    {"base-alias-refs0-noauto", Value::a, Value::alias_a, 0, false},
    {"source-alias-same", Value::alias_source, Value::alias_source},
    {"replace-shared-native", Value::a, Value::b, 1, true, true, false, true},
    {"replace-independent-native", Value::a, Value::b, 1, true, false, false, true},
}};
} // namespace attach_cases
