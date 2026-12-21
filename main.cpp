#include "Auth.h"
#include "GUI.h"

#include <clocale>
#include <exception>
#include <iostream>

using namespace std;

int main() {
    setlocale(LC_ALL, "Russian");

    try {
        Auth authorization;
        GUI interface;

        interface.run(authorization);
    }
    catch (const exception& error) {
        cerr << "Ошибка программы: " << error.what() << '\n';
        return 1;
    }
    catch (...) {
        cerr << "Произошла неизвестная ошибка.\n";
        return 1;
    }

    return 0;
}
