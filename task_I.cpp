#include <iostream>
#include <string>
#include <vector>


using Matrix = std::vector<std::vector<size_t>>;

constexpr size_t kDecimalBase = 10;


bool check_profiles(size_t profile_from, size_t profile_to, size_t m) {
    for (size_t i = 0; i + 1 < m; i++) {
        size_t first_from = (profile_from >> i) & 1;
        size_t second_from = (profile_from >> (i + 1)) & 1;
        size_t first_to = (profile_to >> i) & 1;
        size_t second_to = (profile_to >> (i + 1)) & 1;

        if (first_from == second_from &&
            first_from == first_to &&
            first_from == second_to) {

            return false;
        }
    }

    return true;
}


Matrix multiply(const Matrix &first, const Matrix &second, size_t mod) {
    size_t size = first.size();

    Matrix result(size, std::vector<size_t>(size, 0));

    for (size_t i = 0; i < size; i++) {
        for (size_t k = 0; k < size; k++) {
            if (first[i][k] == 0) {
                continue;
            }

            for (size_t j = 0; j < size; j++) {
                result[i][j] += first[i][k] * second[k][j];
                result[i][j] %= mod;
            }
        }
    }

    return result;
}


std::vector<size_t> multiply(const Matrix &mat, const std::vector<size_t> &dp, size_t mod) {
    size_t size = mat.size();

    std::vector<size_t> result(size, 0);

    for (size_t i = 0; i < size; i++) {
        for (size_t j = 0; j < size; j++) {
            result[i] += mat[i][j] * dp[j];
            result[i] %= mod;
        }
    }

    return result;
}


void minus_one(std::string &number) {
    size_t i = number.size();

    while (i > 0) {
        i--;

        if (number[i] != '0') {
            number[i]--;
            break;
        }

        number[i] = '9';
    }

    while (number.size() > 1 && number[0] == '0') {
        number.erase(number.begin());
    }
}


bool is_zero(const std::string &number) {
    return number == "0";
}


size_t divide_by_two(std::string &number) {
    size_t carry = 0;

    for (size_t i = 0; i < number.size(); i++) {
        size_t current = carry * kDecimalBase + static_cast<size_t>(number[i] - '0');

        number[i] = static_cast<char>(current / 2 + '0');
        carry = current % 2;
    }

    while (number.size() > 1 && number[0] == '0') {
        number.erase(number.begin());
    }

    return carry;
}


Matrix build_transitions(size_t m) {
    size_t profile_limit = size_t{1} << m;

    Matrix transitions(profile_limit, std::vector<size_t>(profile_limit, 0));

    for (size_t profile_from = 0; profile_from < profile_limit; profile_from++) {
        for (size_t profile_to = 0; profile_to < profile_limit; profile_to++) {
            if (check_profiles(profile_from, profile_to, m)) {
                transitions[profile_to][profile_from] = 1;
            }
        }
    }

    return transitions;
}


size_t count_colorings(std::string n, size_t m, size_t mod) {
    Matrix transitions = build_transitions(m);

    size_t profile_limit = transitions.size();

    std::vector<size_t> dp(profile_limit, 1);

    minus_one(n);

    while (!is_zero(n)) {
        if (divide_by_two(n)) {
            dp = multiply(transitions, dp, mod);
        }

        if (!is_zero(n)) {
            transitions = multiply(transitions, transitions, mod);
        }
    }

    size_t answer = 0;

    for (size_t profile = 0; profile < profile_limit; profile++) {
        answer += dp[profile];
        answer %= mod;
    }

    return answer;
}


int main() {
    std::string n;
    size_t m = 0;
    size_t mod = 0;

    std::cin >> n >> m >> mod;

    std::cout << count_colorings(n, m, mod);
}
