//#include "ConsoleUI.h"
//#include <iostream>
//
//
//int main() {
//
//
//    setlocale(LC_CTYPE, "rus");    
//
//    std::cout << "=== Enigma Cracker - Итоговая версия ===\n\n";
//    std::cout << "Для демонстрации работы:\n";
//    std::cout << "1. Выберите режим симулятора (пункт 1)\n";
//    std::cout << "2. Введите настройки: роторы 1 2 3, кольца A A A, позиции B E K\n";
//    std::cout << "3. Введите текст: HELLOCRIBTEST\n";
//    std::cout << "4. Получите шифротекст: RQVESZNWAENHP\n";
//    std::cout << "5. В режиме взлома (пункт 2) используйте этот шифротекст с crib CRIB\n";
//    std::cout << "6. Программа найдет правильный ключ за 1-2 секунды\n\n";
//
//    ConsoleUI ui;
// 
// 
// 
// 
// 
// 
// 
// 
// 
// 
// 
//    ui.Run();
//
//    std::cout << "\nПрограмма завершена. До свидания!\n";
//    return 0;
//}




#include "ConsoleUI.h"
#include <iostream>
#include <cstdlib>

int main() {
    setlocale(LC_ALL, "Russian");





    ConsoleUI ui;
    ui.Run();

    std::cout << "\nПрограмма завершена. До свидания!\n";
    return 0;
}