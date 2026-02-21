#include "number.h"

void normalize(int2025_t& num) {
    if (num.bytes[253] & 1) {
        num.bytes[253] |= 0xFE;
    } else {
        num.bytes[253] &= 0x01;
    }
}

bool is_neg(const int2025_t& num) {
    return (num.bytes[253] & 1) != 0;
}

int2025_t from_int(int32_t i) {
    int2025_t res;
    for(int j = 0; j < 254; ++j) res.bytes[j] = 0;
    bool neg = i < 0;
    uint32_t u = i;
    res.bytes[0] = u & 0xFF;
    res.bytes[1] = (u >> 8) & 0xFF;
    res.bytes[2] = (u >> 16) & 0xFF;
    res.bytes[3] = (u >> 24) & 0xFF;
    if (neg) {
        for(int j = 4; j < 254; ++j) res.bytes[j] = 0xFF;
    }
    normalize(res);
    return res;
}

int2025_t from_string(const char* buff) {
    int2025_t res;
    for (int i = 0; i < 254; ++i) res.bytes[i] = 0;
    int2025_t ten;
    for (int i = 0; i < 254; ++i) ten.bytes[i] = 0;
    ten.bytes[0] = 10;
    
    bool neg = false;
    int i = 0;
    if (buff[0] == '-') {
        neg = true;
        i++;
    } else if (buff[0] == '+') {
        i++;
    }
    
    while (buff[i] != '\0') {
        res = res * ten;
        int2025_t digit;
        for (int j = 0; j < 254; ++j) digit.bytes[j] = 0;
        digit.bytes[0] = buff[i] - '0';
        res = res + digit;
        i++;
    }
    if (neg) {
        int2025_t zero;
        for (int j = 0; j < 254; ++j) zero.bytes[j] = 0;
        res = zero - res;
    }
    return res;
}

int2025_t operator+(const int2025_t& lhs, const int2025_t& rhs) {
    int2025_t res;
    uint16_t carry = 0;
    for (int i = 0; i < 254; ++i) {
        uint16_t sum = lhs.bytes[i] + rhs.bytes[i] + carry;
        res.bytes[i] = sum & 0xFF;
        carry = sum >> 8;
    }
    normalize(res);
    return res;
}

int2025_t operator-(const int2025_t& lhs, const int2025_t& rhs) {
    int2025_t res;
    uint16_t borrow = 0;
    for (int i = 0; i < 254; ++i) {
        int16_t diff = lhs.bytes[i] - rhs.bytes[i] - borrow;
        if (diff < 0) {
            diff += 256;
            borrow = 1;
        } else {
            borrow = 0;
        }
        res.bytes[i] = diff & 0xFF;
    }
    normalize(res);
    return res;
}

int2025_t operator*(const int2025_t& lhs, const int2025_t& rhs) {
    int2025_t res;
    for (int i = 0; i < 254; ++i) res.bytes[i] = 0;
    for (int i = 0; i < 254; ++i) {
        uint16_t carry = 0;
        for (int j = 0; i + j < 254; ++j) {
            uint32_t prod = res.bytes[i+j] + lhs.bytes[i] * rhs.bytes[j] + carry;
            res.bytes[i+j] = prod & 0xFF;
            carry = prod >> 8;
        }
    }
    normalize(res);
    return res;
}

void shift_left_unsigned(int2025_t& num) {
    uint8_t carry = 0;
    for (int i = 0; i < 254; ++i) {
        uint8_t next_carry = (num.bytes[i] >> 7) & 1;
        num.bytes[i] = (num.bytes[i] << 1) | carry;
        carry = next_carry;
    }
}

bool ge_unsigned(const int2025_t& lhs, const int2025_t& rhs) {
    for (int i = 253; i >= 0; --i) {
        if (lhs.bytes[i] > rhs.bytes[i]) return true;
        if (lhs.bytes[i] < rhs.bytes[i]) return false;
    }
    return true;
}

int2025_t operator/(const int2025_t& lhs, const int2025_t& rhs) {
    int2025_t zero;
    for (int i = 0; i < 254; ++i) zero.bytes[i] = 0;

    bool rhs_is_zero = true;
    for (int i = 0; i < 254; ++i) {
        if (rhs.bytes[i] != 0) {
            rhs_is_zero = false;
            break;
        }
    }
    if (rhs_is_zero) return zero;

    bool neg_res = is_neg(lhs) != is_neg(rhs);

    int2025_t a = lhs;
    if (is_neg(a)) a = zero - a;
    int2025_t b = rhs;
    if (is_neg(b)) b = zero - b;

    a.bytes[253] &= 0x01;
    b.bytes[253] &= 0x01;

    int2025_t res = zero;
    int2025_t current = zero;

    for (int i = 2024; i >= 0; --i) {
        shift_left_unsigned(current);
        int byte_idx = i / 8;
        int bit_idx = i % 8;
        if ((a.bytes[byte_idx] >> bit_idx) & 1) {
            current.bytes[0] |= 1;
        }

        if (ge_unsigned(current, b)) {
            uint16_t borrow = 0;
            for (int j = 0; j < 254; ++j) {
                int16_t diff = current.bytes[j] - b.bytes[j] - borrow;
                if (diff < 0) {
                    diff += 256;
                    borrow = 1;
                } else {
                    borrow = 0;
                }
                current.bytes[j] = diff & 0xFF;
            }
            res.bytes[byte_idx] |= (1 << bit_idx);
        }
    }

    if (neg_res) {
        res = zero - res;
    }
    normalize(res);
    return res;
}

bool operator==(const int2025_t& lhs, const int2025_t& rhs) {
    for (int i = 0; i < 254; ++i) {
        if (lhs.bytes[i] != rhs.bytes[i]) return false;
    }
    return true;
}

std::ostream& operator<<(std::ostream& stream, const int2025_t& value) {
    int2025_t v = value;
    if (is_neg(v)) {
        stream << "-";
        int2025_t zero;
        for (int i = 0; i < 254; ++i) zero.bytes[i] = 0;
        v = zero - v;
    }
    v.bytes[253] &= 0x01;
    
    bool started = false;
    const char* hex_digits = "0123456789abcdef";
    for (int i = 253; i >= 0; --i) {
        uint8_t val = v.bytes[i];
        if (!started) {
            if (val == 0 && i > 0) continue;
            if (val < 16 && i > 0) {
                stream << hex_digits[val & 0x0F];
                started = true;
                continue;
            }
            started = true;
        }
        stream << hex_digits[(val >> 4) & 0x0F];
        stream << hex_digits[val & 0x0F];
    }
    return stream;
}