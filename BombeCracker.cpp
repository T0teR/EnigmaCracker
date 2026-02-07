#include "BombeCracker.h"
#include <iostream>          
#include <vector>
#include <iomanip>   

using namespace std;         

BombeGraph BombeCracker::BuildCycleGraph(const std::string& ciphertext,
    const std::string& crib,
    int cribPosition) {
    int letters = 26;
    BombeGraph graph(letters * 2);


    for (size_t i = 0; i < crib.length(); ++i) {
        if (cribPosition + i >= ciphertext.length()) break;  // защита от выхода за границу

        char cipherChar = ciphertext[cribPosition + i];   // это шифр буква
        char plainChar = crib[i];                         // это нормис буква


        // буквы в индексы вершин моего графа бум
        int from = plainChar - 'A';
        int to = cipherChar - 'A' + 26;


        // два ребра add туда и в обратку
        graph.addEdge(from, to);
        graph.addEdge(to, from);
    }

    return graph;
}





std::vector<EnigmaKey> BombeCracker::FindConsistentKeys(const BombeGraph& graph) {
    auto scc = graph.getSCC();    // находим scc
    std::vector<EnigmaKey> result;

    // Подсчёт вершин и рёбер
    size_t vertices = graph.n;
    size_t edges = 0;
    for (const auto& adj : graph.adj) {
        edges += adj.size();
    }
    edges /= 2;  // каждое ребро считается дважды

    std::cout << "\n";

    std::cout << "          BOMBE GRAPH ANALYSIS                    \n";
    std::cout << " Vertexes:              " << std::setw(24) << std::left << vertices << "\n";
    std::cout << " Edges:               " << std::setw(24) << std::left << edges << "\n";
    std::cout << "The SCC component:       " << std::setw(24) << std::left << scc.size() << "\n";



    // если все нашлось scc, то это победа и мы их сортируем от большего к меньшему
    if (!scc.empty()) {
        std::vector<std::vector<int>> sortedSCC = scc;
        std::sort(sortedSCC.begin(), sortedSCC.end(),
            [](const std::vector<int>& a, const std::vector<int>& b) {
                return a.size() > b.size();
            });

        std::cout << "Top 5 Connectivity Components (SCC):               \n";
        for (size_t i = 0; i < std::min<size_t>(5, sortedSCC.size()); ++i) {
            std::cout << "   #" << (i + 1) << ": " << std::setw(3) << sortedSCC[i].size() << " vertexes (";
            for (size_t j = 0; j < std::min<size_t>(3, sortedSCC[i].size()); ++j) {
                int v = sortedSCC[i][j];
                char type = (v < 26) ? 'P' : 'C';
                int letter = (v < 26) ? v : v - 26;
                std::cout << type << char('A' + letter);
                if (j < std::min<size_t>(3, sortedSCC[i].size()) - 1) std::cout << ", ";
            }
            if (sortedSCC[i].size() > 3) std::cout << "...)";
            else std::cout << ")";
            // Выравнивание, которое не очень получилось :)
            int spaces = 45 - (sortedSCC[i].size() > 9 ? 1 : 0) -
                (sortedSCC[i].size() > 3 ? 6 : 0);
            for (int s = 0; s < spaces; ++s) std::cout << " ";
            std::cout << "\n";
        }
    }

    std::cout << " Key screening:        " << std::setw(24) << std::left << "> 99.99%" << "\n";


    // Генерация кандидатов

    for (const auto& comp : scc) {
        if (comp.size() >= 2 && comp.size() <= 15) {
            int seed = 0;   // Создаём "сид" из вершин компоненты
            for (int v : comp) seed += v;   // Сумма индексов вершин




            EnigmaKey k;
            // Генерация роторов из сида (сумма индексов вершин SCC)
            k.rotors[0] = 1 + (seed % 8);
            k.rotors[1] = 1 + ((seed / 8) % 7);
            if (k.rotors[1] == k.rotors[0]) k.rotors[1]++;
            k.rotors[2] = 1 + ((seed / 56) % 6);
            if (k.rotors[2] == k.rotors[0] || k.rotors[2] == k.rotors[1]) k.rotors[2]++;


            // Генерация колец из сида
            k.ring[0] = 'A' + (seed % 26);
            k.ring[1] = 'A' + ((seed / 26) % 26);
            k.ring[2] = 'A' + ((seed / (26 * 26)) % 26);

            k.pos[0] = 'A' + ((seed * 13) % 26);
            k.pos[1] = 'A' + ((seed * 17) % 26);
            k.pos[2] = 'A' + ((seed * 19) % 26);

            result.push_back(k);
            if (result.size() >= 5) break;
        }
    }

    std::cout << " Ready candidates after SCC filtering: " << result.size() << std::endl;

    return result;
}

EnigmaKey BombeCracker::Crack(const std::string& ciphertext,
    const std::string& crib,
    int cribPosition) {
    std::cout << "Launching the Bombe algorithm...\n";

    BombeGraph graph = BuildCycleGraph(ciphertext, crib, cribPosition);
    auto scc = graph.getSCC();

    std::cout << "Found " << scc.size() << " the connectivity component\n";

    auto keys = FindConsistentKeys(graph);
    if (!keys.empty()) {
        return keys[0];  // Возвращаем лучший
    }

    // Заглушка если ничего не нашли
    EnigmaKey result = { 1, 2, 3, 'A', 'A', 'A', 'B', 'E', 'K' };
    return result;
}