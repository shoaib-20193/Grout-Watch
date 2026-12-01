#ifndef GROUTWATCH_UTIL_JSON_H
#define GROUTWATCH_UTIL_JSON_H

#include "ds/DynamicArray.h"
#include <string>

namespace gw {
namespace util {

/**
 * @brief Lightweight JSON value representation backed by DynamicArray (no STL containers).
 */
class JsonValue {
public:
    enum Type {
        TYPE_NULL = 0,
        TYPE_BOOL = 1,
        TYPE_INT = 2,
        TYPE_DOUBLE = 3,
        TYPE_STRING = 4,
        TYPE_ARRAY = 5,
        TYPE_OBJECT = 6
    };

    struct Member {
        std::string key;
        JsonValue* value;
        Member() : value(nullptr) {}
        Member(const std::string& k, JsonValue* v) : key(k), value(v) {}
    };

    JsonValue();
    ~JsonValue();
    JsonValue(const JsonValue& other);
    JsonValue& operator=(const JsonValue& other);

    static JsonValue makeNull();
    static JsonValue makeBool(bool b);
    static JsonValue makeInt(long long n);
    static JsonValue makeDouble(double d);
    static JsonValue makeString(const std::string& s);
    static JsonValue makeArray();
    static JsonValue makeObject();

    Type type() const;
    bool isNull() const;
    bool isBool() const;
    bool isNumber() const;
    bool isString() const;
    bool isArray() const;
    bool isObject() const;

    bool asBool(bool fallback = false) const;
    long long asInt(long long fallback = 0) const;
    double asDouble(double fallback = 0.0) const;
    const std::string& asString() const;

    // Array helpers
    void push(const JsonValue& val);
    size_t arraySize() const;
    const JsonValue& arrayAt(size_t idx) const;

    // Object helpers
    void set(const std::string& key, const JsonValue& val);
    bool has(const std::string& key) const;
    const JsonValue* get(const std::string& key) const;
    std::string getString(const std::string& key, const std::string& fallback = "") const;
    long long getInt(const std::string& key, long long fallback = 0) const;
    double getDouble(const std::string& key, double fallback = 0.0) const;
    bool getBool(const std::string& key, bool fallback = false) const;

    std::string dump() const;
    static bool parse(const std::string& text, JsonValue& out, std::string& outError);

private:
    Type type_;
    bool boolVal_;
    long long intVal_;
    double doubleVal_;
    std::string strVal_;
    ds::DynamicArray<JsonValue> arrayVal_;
    ds::DynamicArray<Member> objectVal_;

    void clear();
    void copyFrom(const JsonValue& other);
    void dumpTo(std::string& out) const;
    static void appendEscapedString(const std::string& s, std::string& out);
};

} // namespace util
} // namespace gw

#endif // GROUTWATCH_UTIL_JSON_H
