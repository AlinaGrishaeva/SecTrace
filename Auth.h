#ifndef AUTH_H
#define AUTH_H

#include <string>

class Auth {
public:
    bool hasAccount() const;

    bool authenticate(
        const std::string& username,
        const std::string& password
    ) const;

    bool registerFirstAccount(
        const std::string& username,
        const std::string& password,
        std::string& error
    ) const;

    bool deleteAllAccounts() const;

    bool deleteAccount(
        const std::string& username,
        const std::string& currentPassword,
        std::string& error
    ) const;

    bool changePassword(
        const std::string& username,
        const std::string& currentPassword,
        const std::string& newPassword,
        std::string& error
    ) const;

private:
    bool verifyPassword(
        const std::string& password,
        const std::string& saltHex,
        const std::string& hashHex
    ) const;

    std::string createPasswordHash(
        const std::string& password,
        const unsigned char* salt
    ) const;

    std::string bytesToHex(
        const unsigned char* data,
        int length
    ) const;

    bool hexToBytes(
        const std::string& hex,
        unsigned char* data,
        int length
    ) const;
};

#endif

