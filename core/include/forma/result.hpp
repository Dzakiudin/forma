// Errors are returned as values, never as NaN.
#pragma once

namespace forma {

enum class Error { None, InvalidInput, AgeBelowLimit, OutsideModelRange };

constexpr const char* error_name(Error g) {
    switch (g) {
        case Error::None: return "no error";
        case Error::InvalidInput: return "invalid input";
        case Error::AgeBelowLimit: return "age below the limit";
        case Error::OutsideModelRange: return "state outside the model's range";
    }
    return "unknown error";
}

template <class T>
struct Result {
    T value{};
    Error error = Error::None;
    const char* field = "";  // name of the input or state that is at fault
    [[nodiscard]] bool ok() const { return error == Error::None; }
};

template <class T>
Result<T> failed(Error g, const char* field) { return {T{}, g, field}; }

}  // namespace forma
