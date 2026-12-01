#include "Json.h"
#include <cctype>
#include <cstdlib>
#include <iomanip>
#include <sstream>

namespace gw {
namespace util {

JsonValue::JsonValue()
    : type_(TYPE_NULL), boolVal_(false), intVal_(0), doubleVal_(0.0) {}

JsonValue::~JsonValue() {
    clear();
}

JsonValue::JsonValue(const JsonValue& other)
    : type_(TYPE_NULL), boolVal_(false), intVal_(0), doubleVal_(0.0) {
    copyFrom(other);
}

JsonValue& JsonValue::operator=(const JsonValue& other) {
    if (this == &other) {
        return *this;
    }
    clear();
    copyFrom(other);
    return *this;
}

void JsonValue::clear() {
    for (size_t i = 0; i < objectVal_.size(); ++i) {
        delete objectVal_[i].value;
        objectVal_[i].value = nullptr;
    }
    objectVal_.clear();
    arrayVal_.clear();
    strVal_.clear();
    boolVal_ = false;
    intVal_ = 0;
    doubleVal_ = 0.0;
    type_ = TYPE_NULL;
}

void JsonValue::copyFrom(const JsonValue& other) {
    type_ = other.type_;
    boolVal_ = other.boolVal_;
    intVal_ = other.intVal_;
    doubleVal_ = other.doubleVal_;
    strVal_ = other.strVal_;
    arrayVal_ = other.arrayVal_;
    for (size_t i = 0; i < other.objectVal_.size(); ++i) {
        JsonValue* cloned = new JsonValue(*other.objectVal_[i].value);
        objectVal_.pushBack(Member(other.objectVal_[i].key, cloned));
    }
}

JsonValue JsonValue::makeNull() { return JsonValue(); }
JsonValue JsonValue::makeBool(bool b) { JsonValue v; v.type_ = TYPE_BOOL; v.boolVal_ = b; return v; }
JsonValue JsonValue::makeInt(long long n) { JsonValue v; v.type_ = TYPE_INT; v.intVal_ = n; v.doubleVal_ = static_cast<double>(n); return v; }
JsonValue JsonValue::makeDouble(double d) { JsonValue v; v.type_ = TYPE_DOUBLE; v.doubleVal_ = d; v.intVal_ = static_cast<long long>(d); return v; }
JsonValue JsonValue::makeString(const std::string& s) { JsonValue v; v.type_ = TYPE_STRING; v.strVal_ = s; return v; }
JsonValue JsonValue::makeArray() { JsonValue v; v.type_ = TYPE_ARRAY; return v; }
JsonValue JsonValue::makeObject() { JsonValue v; v.type_ = TYPE_OBJECT; return v; }

JsonValue::Type JsonValue::type() const { return type_; }
bool JsonValue::isNull() const { return type_ == TYPE_NULL; }
bool JsonValue::isBool() const { return type_ == TYPE_BOOL; }
bool JsonValue::isNumber() const { return type_ == TYPE_INT || type_ == TYPE_DOUBLE; }
bool JsonValue::isString() const { return type_ == TYPE_STRING; }
bool JsonValue::isArray() const { return type_ == TYPE_ARRAY; }
bool JsonValue::isObject() const { return type_ == TYPE_OBJECT; }

bool JsonValue::asBool(bool fallback) const { return (type_ == TYPE_BOOL) ? boolVal_ : fallback; }
long long JsonValue::asInt(long long fallback) const {
    if (type_ == TYPE_INT) return intVal_;
    if (type_ == TYPE_DOUBLE) return static_cast<long long>(doubleVal_);
    return fallback;
}
double JsonValue::asDouble(double fallback) const {
    if (type_ == TYPE_DOUBLE) return doubleVal_;
    if (type_ == TYPE_INT) return static_cast<double>(intVal_);
    return fallback;
}
const std::string& JsonValue::asString() const { return strVal_; }

void JsonValue::push(const JsonValue& val) {
    if (type_ != TYPE_ARRAY) {
        clear();
        type_ = TYPE_ARRAY;
    }
    arrayVal_.pushBack(val);
}

size_t JsonValue::arraySize() const { return arrayVal_.size(); }
const JsonValue& JsonValue::arrayAt(size_t idx) const { return arrayVal_.at(idx); }

void JsonValue::set(const std::string& key, const JsonValue& val) {
    if (type_ != TYPE_OBJECT) {
        clear();
        type_ = TYPE_OBJECT;
    }
    for (size_t i = 0; i < objectVal_.size(); ++i) {
        if (objectVal_[i].key == key) {
            *(objectVal_[i].value) = val;
            return;
        }
    }
    objectVal_.pushBack(Member(key, new JsonValue(val)));
}

bool JsonValue::has(const std::string& key) const {
    return get(key) != nullptr;
}

const JsonValue* JsonValue::get(const std::string& key) const {
    if (type_ != TYPE_OBJECT) return nullptr;
    for (size_t i = 0; i < objectVal_.size(); ++i) {
        if (objectVal_[i].key == key) {
            return objectVal_[i].value;
        }
    }
    return nullptr;
}

std::string JsonValue::getString(const std::string& key, const std::string& fallback) const {
    const JsonValue* v = get(key);
    return (v && v->isString()) ? v->asString() : fallback;
}

long long JsonValue::getInt(const std::string& key, long long fallback) const {
    const JsonValue* v = get(key);
    return (v && v->isNumber()) ? v->asInt(fallback) : fallback;
}

double JsonValue::getDouble(const std::string& key, double fallback) const {
    const JsonValue* v = get(key);
    return (v && v->isNumber()) ? v->asDouble(fallback) : fallback;
}

bool JsonValue::getBool(const std::string& key, bool fallback) const {
    const JsonValue* v = get(key);
    return (v && v->isBool()) ? v->asBool(fallback) : fallback;
}

void JsonValue::appendEscapedString(const std::string& s, std::string& out) {
    out.push_back('"');
    for (size_t i = 0; i < s.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    const char hex[] = "0123456789abcdef";
                    buf[0] = '\\'; buf[1] = 'u'; buf[2] = '0'; buf[3] = '0';
                    buf[4] = hex[(c >> 4) & 0xf];
                    buf[5] = hex[c & 0xf];
                    buf[6] = '\0';
                    out += buf;
                } else {
                    out.push_back(static_cast<char>(c));
                }
                break;
        }
    }
    out.push_back('"');
}

void JsonValue::dumpTo(std::string& out) const {
    switch (type_) {
        case TYPE_NULL:
            out += "null";
            break;
        case TYPE_BOOL:
            out += (boolVal_ ? "true" : "false");
            break;
        case TYPE_INT: {
            std::ostringstream oss;
            oss << intVal_;
            out += oss.str();
            break;
        }
        case TYPE_DOUBLE: {
            std::ostringstream oss;
            oss << std::setprecision(10) << doubleVal_;
            out += oss.str();
            break;
        }
        case TYPE_STRING:
            appendEscapedString(strVal_, out);
            break;
        case TYPE_ARRAY:
            out.push_back('[');
            for (size_t i = 0; i < arrayVal_.size(); ++i) {
                if (i > 0) out.push_back(',');
                arrayVal_[i].dumpTo(out);
            }
            out.push_back(']');
            break;
        case TYPE_OBJECT:
            out.push_back('{');
            for (size_t i = 0; i < objectVal_.size(); ++i) {
                if (i > 0) out.push_back(',');
                appendEscapedString(objectVal_[i].key, out);
                out.push_back(':');
                objectVal_[i].value->dumpTo(out);
            }
            out.push_back('}');
            break;
    }
}

std::string JsonValue::dump() const {
    std::string out;
    dumpTo(out);
    return out;
}

namespace {

class JsonParser {
public:
    explicit JsonParser(const std::string& src) : src_(src), pos_(0) {}

    bool parseRoot(JsonValue& out, std::string& err) {
        skipWs();
        if (!parseValue(out, err, 0)) {
            return false;
        }
        skipWs();
        if (pos_ != src_.size()) {
            err = "Trailing characters after JSON value";
            return false;
        }
        return true;
    }

private:
    const std::string& src_;
    size_t pos_;

    void skipWs() {
        while (pos_ < src_.size() && std::isspace(static_cast<unsigned char>(src_[pos_]))) {
            ++pos_;
        }
    }

    bool parseValue(JsonValue& out, std::string& err, int depth) {
        if (depth > 64) {
            err = "JSON nesting too deep";
            return false;
        }
        skipWs();
        if (pos_ >= src_.size()) {
            err = "Unexpected end of JSON";
            return false;
        }
        char c = src_[pos_];
        if (c == '{') return parseObject(out, err, depth + 1);
        if (c == '[') return parseArray(out, err, depth + 1);
        if (c == '"') {
            std::string s;
            if (!parseString(s, err)) return false;
            out = JsonValue::makeString(s);
            return true;
        }
        if (c == 't' && src_.compare(pos_, 4, "true") == 0) {
            pos_ += 4;
            out = JsonValue::makeBool(true);
            return true;
        }
        if (c == 'f' && src_.compare(pos_, 5, "false") == 0) {
            pos_ += 5;
            out = JsonValue::makeBool(false);
            return true;
        }
        if (c == 'n' && src_.compare(pos_, 4, "null") == 0) {
            pos_ += 4;
            out = JsonValue::makeNull();
            return true;
        }
        if (c == '-' || std::isdigit(static_cast<unsigned char>(c))) {
            return parseNumber(out, err);
        }
        err = std::string("Unexpected token in JSON at position ");
        return false;
    }

    bool parseString(std::string& outStr, std::string& err) {
        if (src_[pos_] != '"') {
            err = "Expected '\"'";
            return false;
        }
        ++pos_;
        outStr.clear();
        while (pos_ < src_.size()) {
            char c = src_[pos_++];
            if (c == '"') {
                return true;
            }
            if (c == '\\') {
                if (pos_ >= src_.size()) {
                    err = "Unterminated escape sequence";
                    return false;
                }
                char esc = src_[pos_++];
                switch (esc) {
                    case '"': outStr.push_back('"'); break;
                    case '\\': outStr.push_back('\\'); break;
                    case '/': outStr.push_back('/'); break;
                    case 'b': outStr.push_back('\b'); break;
                    case 'f': outStr.push_back('\f'); break;
                    case 'n': outStr.push_back('\n'); break;
                    case 'r': outStr.push_back('\r'); break;
                    case 't': outStr.push_back('\t'); break;
                    case 'u': {
                        if (pos_ + 4 > src_.size()) {
                            err = "Invalid unicode escape";
                            return false;
                        }
                        unsigned int code = 0;
                        for (int i = 0; i < 4; ++i) {
                            char hc = src_[pos_++];
                            code <<= 4;
                            if (hc >= '0' && hc <= '9') code |= static_cast<unsigned int>(hc - '0');
                            else if (hc >= 'a' && hc <= 'f') code |= static_cast<unsigned int>(hc - 'a' + 10);
                            else if (hc >= 'A' && hc <= 'F') code |= static_cast<unsigned int>(hc - 'A' + 10);
                            else {
                                err = "Invalid hex digit in \\u escape";
                                return false;
                            }
                        }
                        if (code < 0x80) {
                            outStr.push_back(static_cast<char>(code));
                        } else if (code < 0x800) {
                            outStr.push_back(static_cast<char>(0xC0 | (code >> 6)));
                            outStr.push_back(static_cast<char>(0x80 | (code & 0x3F)));
                        } else {
                            outStr.push_back(static_cast<char>(0xE0 | (code >> 12)));
                            outStr.push_back(static_cast<char>(0x80 | ((code >> 6) & 0x3F)));
                            outStr.push_back(static_cast<char>(0x80 | (code & 0x3F)));
                        }
                        break;
                    }
                    default:
                        err = "Unknown escape sequence";
                        return false;
                }
            } else {
                outStr.push_back(c);
            }
        }
        err = "Unterminated JSON string";
        return false;
    }

    bool parseNumber(JsonValue& out, std::string& err) {
        size_t start = pos_;
        if (src_[pos_] == '-') ++pos_;
        if (pos_ >= src_.size() || !std::isdigit(static_cast<unsigned char>(src_[pos_]))) {
            err = "Invalid number";
            return false;
        }
        while (pos_ < src_.size() && std::isdigit(static_cast<unsigned char>(src_[pos_]))) ++pos_;
        bool isFloat = false;
        if (pos_ < src_.size() && src_[pos_] == '.') {
            isFloat = true;
            ++pos_;
            if (pos_ >= src_.size() || !std::isdigit(static_cast<unsigned char>(src_[pos_]))) {
                err = "Invalid decimal number";
                return false;
            }
            while (pos_ < src_.size() && std::isdigit(static_cast<unsigned char>(src_[pos_]))) ++pos_;
        }
        if (pos_ < src_.size() && (src_[pos_] == 'e' || src_[pos_] == 'E')) {
            isFloat = true;
            ++pos_;
            if (pos_ < src_.size() && (src_[pos_] == '+' || src_[pos_] == '-')) ++pos_;
            if (pos_ >= src_.size() || !std::isdigit(static_cast<unsigned char>(src_[pos_]))) {
                err = "Invalid exponent";
                return false;
            }
            while (pos_ < src_.size() && std::isdigit(static_cast<unsigned char>(src_[pos_]))) ++pos_;
        }
        std::string numStr = src_.substr(start, pos_ - start);
        if (isFloat) {
            out = JsonValue::makeDouble(std::strtod(numStr.c_str(), nullptr));
        } else {
            out = JsonValue::makeInt(std::strtoll(numStr.c_str(), nullptr, 10));
        }
        return true;
    }

    bool parseArray(JsonValue& out, std::string& err, int depth) {
        ++pos_; // skip '['
        out = JsonValue::makeArray();
        skipWs();
        if (pos_ < src_.size() && src_[pos_] == ']') {
            ++pos_;
            return true;
        }
        while (true) {
            JsonValue elem;
            if (!parseValue(elem, err, depth)) return false;
            out.push(elem);
            skipWs();
            if (pos_ >= src_.size()) {
                err = "Unterminated array";
                return false;
            }
            if (src_[pos_] == ']') {
                ++pos_;
                return true;
            }
            if (src_[pos_] != ',') {
                err = "Expected ',' or ']' in array";
                return false;
            }
            ++pos_;
        }
    }

    bool parseObject(JsonValue& out, std::string& err, int depth) {
        ++pos_; // skip '{'
        out = JsonValue::makeObject();
        skipWs();
        if (pos_ < src_.size() && src_[pos_] == '}') {
            ++pos_;
            return true;
        }
        while (true) {
            skipWs();
            if (pos_ >= src_.size() || src_[pos_] != '"') {
                err = "Expected string key in object";
                return false;
            }
            std::string key;
            if (!parseString(key, err)) return false;
            skipWs();
            if (pos_ >= src_.size() || src_[pos_] != ':') {
                err = "Expected ':' after object key";
                return false;
            }
            ++pos_;
            JsonValue val;
            if (!parseValue(val, err, depth)) return false;
            out.set(key, val);
            skipWs();
            if (pos_ >= src_.size()) {
                err = "Unterminated object";
                return false;
            }
            if (src_[pos_] == '}') {
                ++pos_;
                return true;
            }
            if (src_[pos_] != ',') {
                err = "Expected ',' or '}' in object";
                return false;
            }
            ++pos_;
        }
    }
};

} // namespace

bool JsonValue::parse(const std::string& text, JsonValue& out, std::string& outError) {
    JsonParser parser(text);
    return parser.parseRoot(out, outError);
}

} // namespace util
} // namespace gw
