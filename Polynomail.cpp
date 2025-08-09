#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <stdexcept>
#include <fstream>
#include "json.hpp"

using json = nlohmann::json;

class BigInt {
public:
    std::string value;
    bool is_negative;

    BigInt() : value("0"), is_negative(false) {}
    BigInt(std::string v) {
        if (v.empty() || (v.length() == 1 && v[0] == '0')) {
            value = "0";
            is_negative = false;
            return;
        }
        if (v[0] == '-') {
            is_negative = true;
            value = v.substr(1);
        } else {
            is_negative = false;
            value = v;
        }
        normalize();
    }
    BigInt(long long v) {
        if (v < 0) {
            is_negative = true;
            value = std::to_string(-v);
        } else {
            is_negative = false;
            value = std::to_string(v);
        }
    }
    void normalize() {
        if (value.length() > 1) {
            size_t first_digit = value.find_first_not_of('0');
            if (std::string::npos != first_digit) {
                value = value.substr(first_digit);
            } else {
                value = "0"; 
            }
        }
        if (value == "0") {
            is_negative = false;
        }
    }
    friend std::ostream& operator<<(std::ostream& os, const BigInt& b) {
        if (b.is_negative && b.value != "0") {
            os << "-";
        }
        os << b.value;
        return os;
    }
};

bool operator<(const BigInt& a, const BigInt& b) {
    if (a.is_negative != b.is_negative) {
        return a.is_negative;
    }
    if (a.is_negative) { 
        if (a.value.length() != b.value.length()) {
            return a.value.length() > b.value.length();
        }
        return a.value > b.value;
    }
    if (a.value.length() != b.value.length()) {
        return a.value.length() < b.value.length();
    }
    return a.value < b.value;
}

bool operator==(const BigInt& a, const BigInt& b) {
    return a.value == b.value && a.is_negative == b.is_negative;
}

std::string add_strings(std::string num1, std::string num2) {
    std::string sum = "";
    int i = num1.length() - 1, j = num2.length() - 1, carry = 0;
    while (i >= 0 || j >= 0 || carry) {
        int current_sum = carry + (i >= 0 ? num1[i--] - '0' : 0) + (j >= 0 ? num2[j--] - '0' : 0);
        sum += std::to_string(current_sum % 10);
        carry = current_sum / 10;
    }
    std::reverse(sum.begin(), sum.end());
    return sum;
}

std::string subtract_strings(std::string num1, std::string num2) {
    std::string diff = "";
    int i = num1.length() - 1, j = num2.length() - 1, borrow = 0;
    while (i >= 0) {
        int current_diff = (num1[i] - '0') - borrow - (j >= 0 ? num2[j--] - '0' : 0);
        if (current_diff < 0) {
            current_diff += 10;
            borrow = 1;
        } else {
            borrow = 0;
        }
        diff += std::to_string(current_diff);
        i--;
    }
    std::reverse(diff.begin(), diff.end());
    size_t first_digit = diff.find_first_not_of('0');
    if (std::string::npos != first_digit) {
        return diff.substr(first_digit);
    }
    return "0";
}

BigInt operator+(BigInt a, BigInt b) {
    BigInt result;
    if (a.is_negative == b.is_negative) {
        result.value = add_strings(a.value, b.value);
        result.is_negative = a.is_negative;
    } else {
        std::string* bigger_val_str = &a.value;
        std::string* smaller_val_str = &b.value;
        bool a_is_bigger_abs = (a.value.length() > b.value.length() || (a.value.length() == b.value.length() && a.value > b.value));
        if (!a_is_bigger_abs) {
            std::swap(bigger_val_str, smaller_val_str);
        }
        result.value = subtract_strings(*bigger_val_str, *smaller_val_str);
        if (a_is_bigger_abs) {
            result.is_negative = a.is_negative;
        } else {
            result.is_negative = b.is_negative;
        }
    }
    result.normalize();
    return result;
}

BigInt operator-(BigInt a, BigInt b) {
    b.is_negative = !b.is_negative;
    return a + b;
}

BigInt operator*(const BigInt& a, const BigInt& b) {
    if (a.value == "0" || b.value == "0") return BigInt(0);
    std::string n1 = a.value;
    std::string n2 = b.value;
    std::vector<int> res(n1.length() + n2.length(), 0);
    int i_n1 = 0;
    for (int i = n1.length() - 1; i >= 0; i--) {
        int carry = 0;
        int digit1 = n1[i] - '0';
        int i_n2 = 0;
        for (int j = n2.length() - 1; j >= 0; j--) {
            int digit2 = n2[j] - '0';
            int sum = digit1 * digit2 + res[i_n1 + i_n2] + carry;
            carry = sum / 10;
            res[i_n1 + i_n2] = sum % 10;
            i_n2++;
        }
        if (carry > 0) res[i_n1 + i_n2] += carry;
        i_n1++;
    }
    int i = res.size() - 1;
    while (i >= 0 && res[i] == 0) i--;
    if (i == -1) return BigInt(0);
    std::string s = "";
    while (i >= 0) s += std::to_string(res[i--]);
    BigInt result(s);
    result.is_negative = (a.is_negative != b.is_negative);
    return result;
}

BigInt operator/(const BigInt& a, const BigInt& b) {
    if (b.value == "0") throw std::runtime_error("Division by zero");
    if (a.value == "0") return BigInt(0);
    BigInt dividend = a;
    BigInt divisor = b;
    dividend.is_negative = false;
    divisor.is_negative = false;
    if (dividend < divisor) return BigInt(0);
    std::string quotient = "";
    std::string current_dividend_part = "";
    int pos = 0;
    while (pos < dividend.value.length()) {
        current_dividend_part += dividend.value[pos];
        BigInt temp_dividend(current_dividend_part);
        int q_digit = 0;
        while (!(temp_dividend < divisor)) {
            temp_dividend = temp_dividend - divisor;
            q_digit++;
        }
        quotient += std::to_string(q_digit);
        current_dividend_part = temp_dividend.value == "0" ? "" : temp_dividend.value;
        pos++;
    }
    BigInt result(quotient);
    result.normalize();
    result.is_negative = (a.is_negative != b.is_negative);
    return result;
}

BigInt decodeFromBase(int base, const std::string& value_str) {
    BigInt result(0);
    BigInt power(1);
    BigInt big_base(base);
    for (int i = value_str.length() - 1; i >= 0; i--) {
        int digit_val;
        if (value_str[i] >= '0' && value_str[i] <= '9') {
            digit_val = value_str[i] - '0';
        } else if (value_str[i] >= 'A' && value_str[i] <= 'Z') {
            digit_val = value_str[i] - 'A' + 10;
        } else if (value_str[i] >= 'a' && value_str[i] <= 'z') {
            digit_val = value_str[i] - 'a' + 10;
        } else {
            throw std::invalid_argument("Invalid character in number string");
        }
        if (digit_val >= base) {
             throw std::invalid_argument("Digit value exceeds base");
        }
        result = result + (power * BigInt(digit_val));
        power = power * big_base;
    }
    return result;
}

BigInt findConstantTerm(const std::vector<BigInt>& x, const std::vector<BigInt>& y) {
    if (x.size() != y.size() || x.empty()) {
        throw std::invalid_argument("Input vectors must be non-empty and of the same size.");
    }
    size_t k = x.size();
    BigInt c(0);
    for (size_t j = 0; j < k; ++j) {
        BigInt term_numerator = y[j];
        BigInt term_denominator(1);
        for (size_t m = 0; m < k; ++m) {
            if (j == m) continue;
            term_numerator = term_numerator * (BigInt(0) - x[m]);
            term_denominator = term_denominator * (x[j] - x[m]);
        }
        c = c + (term_numerator / term_denominator);
    }
    return c;
}

int main() {
    std::string filename;
    std::cin >> filename;
    std::ifstream input_file(data.json);
    json data;
    input_file >> data;
    int k = data["keys"]["k"];
    std::vector<BigInt> x_coords;
    std::vector<BigInt> y_coords;
    for (int i = 1; i <= k; ++i) {
        std::string key = std::to_string(i);
        x_coords.push_back(BigInt(i));
        int base = std::stoi(data[key]["base"].get<std::string>());
        std::string encoded_y = data[key]["value"];
        y_coords.push_back(decodeFromBase(base, encoded_y));
    }
    BigInt constant_c = findConstantTerm(x_coords, y_coords);
    std::cout << constant_c;
    return 0;
}
