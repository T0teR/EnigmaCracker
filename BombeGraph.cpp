#include "BombeGraph.h"

BombeGraph::BombeGraph(int vertices) : n(vertices), adj(vertices), adjT(vertices) {}

void BombeGraph::addEdge(int u, int v) {
    adj[u].push_back(v);   // куда
    adjT[v].push_back(u);   // откуда 
}

void BombeGraph::fillOrder(int v, std::vector<bool>& visited, std::stack<int>& stack) const {
    visited[v] = true;
    // Рекурсивно обходим всех соседей
    for (int u : adj[v]) {         // Для каждого u, куда можно пойти из v
        if (!visited[u]) fillOrder(u, visited, stack);     // Идём в соседа
    }
    stack.push(v);     // Кладём вершину в стек после всех соседей
}

void BombeGraph::DFS(int v, std::vector<bool>& visited, std::vector<int>& component) const {
    visited[v] = true;
    component.push_back(v);
    for (int u : adjT[v]) {    // Обходим транспонированный граф
        if (!visited[u]) DFS(u, visited, component);     // Идём "назад" по рёбрам
    }
}

std::vector<std::vector<int>> BombeGraph::getSCC() const {
    std::stack<int> stack;    // ШАГ 1: Первый проход DFS на исходном графе
    std::vector<bool> visited(n, false);

    for (int i = 0; i < n; ++i) {
        if (!visited[i]) fillOrder(i, visited, stack);   // Заполняем стек порядком
    }


    // ШАГ 2: Второй проход DFS на транспонированном графе
    std::fill(visited.begin(), visited.end(), false);
    std::vector<std::vector<int>> scc;  // Здесь все SCC живут

    while (!stack.empty()) {
        int v = stack.top(); 
        stack.pop();     // Берём вершину из стека


        if (!visited[v]) {
            std::vector<int> component;   // Новая компонента связности
            DFS(v, visited, component);   // Находим ВСЮ SCC, содержащую v
            scc.push_back(component);     // Добавляем
        }
    }
    return scc;
}