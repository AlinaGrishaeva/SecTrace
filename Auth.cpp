#include "Auth.h"

#include <fstream>
#include <filesystem>
#include <vector>
#include <stdexcept>

#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/crypto.h>

using namespace std;

namespace {
    const string AUTH_FILE = "data/auth.dat";
    const int SALT_SIZE = 16;
    const int HASH_SIZE = 32;
    const int ITERATIONS = 120000;
    const string ACCOUNT_FORMAT = "SEMA2";

    struct AccountRecord {
        string username;
        string salt;
        string hash;
    };

    vector<AccountRecord> readAccounts() {
        vector<AccountRecord> accounts;
        ifstream file(AUTH_FILE);
        if (!file) return accounts;

        string firstLine;
        if (!getline(file, firstLine)) return accounts;

        if (firstLine == ACCOUNT_FORMAT) {
            AccountRecord account;
            while (getline(file, account.username)) {
                if (!getline(file, account.salt) ||
                    !getline(file, account.hash)) break;
                accounts.push_back(account);
            }
        } else {
            AccountRecord account;
            account.username = firstLine;
            if (getline(file, account.salt) && getline(file, account.hash))
                accounts.push_back(account);
        }
        return accounts;
    }

    bool writeAccounts(const vector<AccountRecord>& accounts) {
        ofstream file(AUTH_FILE, ios::trunc);
        if (!file) return false;
        file << ACCOUNT_FORMAT << '\n';
        for (const auto& account : accounts) {
            file << account.username << '\n'
                 << account.salt << '\n'
                 << account.hash << '\n';
        }
        return static_cast<bool>(file);
    }


}

bool Auth::hasAccount() const {
    return !readAccounts().empty();
}

string Auth::bytesToHex(const unsigned char* data, int length) const {
    const char digits[] = "0123456789abcdef";
    string result;

    for (int i = 0; i < length; ++i) {
        result += digits[data[i] >> 4];
        result += digits[data[i] & 0x0F];
    }

    return result;
}

bool Auth::hexToBytes(const string& hex,
                      unsigned char* data,
                      int length) const {
    if (hex.size() != static_cast<size_t>(length * 2)) {
        return false;
    }

    for (int i = 0; i < length; ++i) {
        try {
            data[i] = static_cast<unsigned char>(
                stoi(hex.substr(i * 2, 2), nullptr, 16)
            );
        } catch (...) {
            return false;
        }
    }

    return true;
}

string Auth::createPasswordHash(
    const string& password,
    const unsigned char* salt
) const {
    unsigned char hash[HASH_SIZE];

    int result = PKCS5_PBKDF2_HMAC(
        password.c_str(),
        static_cast<int>(password.size()),
        salt,
        SALT_SIZE,
        ITERATIONS,
        EVP_sha256(),
        HASH_SIZE,
        hash
    );

    if (result != 1) {
        throw runtime_error("Не удалось создать хеш пароля.");
    }

    return bytesToHex(hash, HASH_SIZE);
}

bool Auth::verifyPassword(
    const string& password,
    const string& saltHex,
    const string& hashHex
) const {
    unsigned char salt[SALT_SIZE];
    unsigned char savedHash[HASH_SIZE];
    unsigned char calculatedHash[HASH_SIZE];

    if (!hexToBytes(saltHex, salt, SALT_SIZE) ||
        !hexToBytes(hashHex, savedHash, HASH_SIZE)) {
        return false;
    }

    string calculated = createPasswordHash(password, salt);

    if (!hexToBytes(calculated, calculatedHash, HASH_SIZE)) {
        return false;
    }

    return CRYPTO_memcmp(savedHash, calculatedHash, HASH_SIZE) == 0;
}

bool Auth::registerFirstAccount(
    const string& username,
    const string& password,
    string& error
) const {
    if (username.empty() || username.size() > 32 ||
        username.find_first_of("\r\n") != string::npos) {
        error = "Имя пользователя должно содержать от 1 до 32 символов.";
        return false;
    }

    if (password.size() < 8 || password.size() > 128) {
        error = "Пароль должен содержать от 8 до 128 символов.";
        return false;
    }

    vector<AccountRecord> accounts = readAccounts();
    for (const auto& account : accounts) {
        if (account.username == username) {
            error = "Пользователь с таким именем уже существует.";
            return false;
        }
    }

    unsigned char salt[SALT_SIZE];
    if (RAND_bytes(salt, SALT_SIZE) != 1) {
        error = "Не удалось создать случайную соль.";
        return false;
    }

    try {
        AccountRecord account;
        account.username = username;
        account.salt = bytesToHex(salt, SALT_SIZE);
        account.hash = createPasswordHash(password, salt);
        accounts.push_back(account);

        filesystem::create_directories("data");
        if (!writeAccounts(accounts)) {
            error = "Не удалось сохранить учётную запись.";
            return false;
        }
        return true;
    } catch (const exception& exception) {
        error = exception.what();
        return false;
    }
}

bool Auth::authenticate(
    const string& username,
    const string& password
) const {
    vector<AccountRecord> accounts = readAccounts();
    for (const auto& account : accounts) {
        if (username == account.username)
            return verifyPassword(password, account.salt, account.hash);
    }
    return false;
}

bool Auth::changePassword(
    const string& username,
    const string& currentPassword,
    const string& newPassword,
    string& error
) const {
    if (newPassword.size() < 8 || newPassword.size() > 128) {
        error = "Новый пароль должен содержать от 8 до 128 символов.";
        return false;
    }

    vector<AccountRecord> accounts = readAccounts();
    for (auto& account : accounts) {
        if (account.username != username) continue;
        if (!verifyPassword(currentPassword, account.salt, account.hash)) {
            error = "Неверный текущий пароль.";
            return false;
        }

        unsigned char salt[SALT_SIZE];
        if (RAND_bytes(salt, SALT_SIZE) != 1) {
            error = "Не удалось создать случайную соль.";
            return false;
        }

        try {
            account.salt = bytesToHex(salt, SALT_SIZE);
            account.hash = createPasswordHash(newPassword, salt);
            if (!writeAccounts(accounts)) {
                error = "Не удалось сохранить новый пароль.";
                return false;
            }
            return true;
        } catch (const exception& exception) {
            error = exception.what();
            return false;
        }
    }

    error = "Учётная запись не найдена.";
    return false;
}

bool Auth::deleteAllAccounts() const {
    return writeAccounts(vector<AccountRecord>());
}

bool Auth::deleteAccount(
    const string& username,
    const string& currentPassword,
    string& error
) const {
    vector<AccountRecord> accounts = readAccounts();
    for (size_t i = 0; i < accounts.size(); ++i) {
        if (accounts[i].username != username) continue;
        if (!verifyPassword(currentPassword, accounts[i].salt, accounts[i].hash)) {
            error = "Неверный текущий пароль.";
            return false;
        }

        accounts.erase(accounts.begin() + static_cast<vector<AccountRecord>::difference_type>(i));
        if (!writeAccounts(accounts)) {
            error = "Не удалось удалить учётную запись.";
            return false;
        }
        return true;
    }

    error = "Учётная запись не найдена.";
    return false;
}
