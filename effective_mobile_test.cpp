#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cstdint>
#include <memory>
#include <unordered_map>

struct ListNode {
    ListNode* prev = nullptr;
    ListNode* next = nullptr;
    ListNode* rand = nullptr;
    std::string data;
};

// 1. Чтение inlet.in и построение списка
ListNode* buildListFromText(const std::string& filename) {
    std::ifstream in(filename);
    if (!in.is_open()) {
        std::cerr << "Error: cannot open " << filename << std::endl;
        return nullptr;
    }

    std::vector<std::pair<std::string, int>> nodes_info;
    std::string line;

    while (std::getline(in, line)) {
        if (line.empty()) continue;
        size_t semicolon_pos = line.rfind(';');
        if (semicolon_pos == std::string::npos) {
            std::cerr << "Invalid line format: " << line << std::endl;
            continue;
        }
        std::string data = line.substr(0, semicolon_pos);
        std::string rand_idx_str = line.substr(semicolon_pos + 1);
        int rand_idx = std::stoi(rand_idx_str);
        nodes_info.emplace_back(data, rand_idx);
    }
    in.close();

    if (nodes_info.empty()) return nullptr;

    // Создаем узлы
	std::vector<ListNode*> nodes;
	for (const auto& nodes_info : nodes_info) {
		ListNode* node = new ListNode();
		node->data = nodes_info.first;
		node->prev = node->next = node->rand = nullptr;
		nodes.push_back(node);
	}

    // Связываем prev, next и rand
    for (size_t i = 0; i < nodes.size(); ++i) {
        if (i > 0) nodes[i]->prev = nodes[i - 1];
        if (i + 1 < nodes.size()) nodes[i]->next = nodes[i + 1];
        int rand_idx = nodes_info[i].second;
        if (rand_idx >= 0 && static_cast<size_t>(rand_idx) < nodes.size()) {
            nodes[i]->rand = nodes[rand_idx];
        } else {
            nodes[i]->rand = nullptr;
        }
    }

    return nodes.empty() ? nullptr : nodes[0];
}

// Оптимизированный вариант с map для O(N) сериализации
void serializeList(const std::string& filename, ListNode* head) {
    std::ofstream out(filename, std::ios::binary);
    if (!out.is_open()) {
        std::cerr << "Error: cannot create " << filename << std::endl;
        return;
    }

    // Собираем узлы и строим map указатель -> индекс
    std::vector<ListNode*> nodes;
    std::unordered_map<ListNode*, uint64_t> node_to_index;
    ListNode* current = head;
    uint64_t idx = 0;
    while (current) {
        node_to_index[current] = idx;
        nodes.push_back(current);
        current = current->next;
        ++idx;
    }

    uint64_t node_count = nodes.size();
    out.write(reinterpret_cast<const char*>(&node_count), sizeof(node_count));

    for (uint64_t i = 0; i < node_count; ++i) {
        // data
        const std::string& data = nodes[i]->data;
        uint64_t data_len = data.size();
        out.write(reinterpret_cast<const char*>(&data_len), sizeof(data_len));
        out.write(data.c_str(), data_len);

        // rand index
        int64_t rand_index = -1;
        if (nodes[i]->rand) {
            auto it = node_to_index.find(nodes[i]->rand);
            if (it != node_to_index.end()) {
                rand_index = static_cast<int64_t>(it->second);
            }
        }
        out.write(reinterpret_cast<const char*>(&rand_index), sizeof(rand_index));
    }

    out.close();
}

// 3. Десериализация (для проверки)
ListNode* deserializeList(const std::string& filename) {
    std::ifstream in(filename, std::ios::binary);
    if (!in.is_open()) {
        std::cerr << "Error: cannot open " << filename << std::endl;
        return nullptr;
    }

    uint64_t node_count = 0;
    in.read(reinterpret_cast<char*>(&node_count), sizeof(node_count));
    if (node_count == 0) return nullptr;

    std::vector<ListNode*> nodes(node_count, nullptr);
    std::vector<int64_t> rand_indices(node_count, -1);

    // Сначала создаем все узлы без связей
    for (uint64_t i = 0; i < node_count; ++i) {
        uint64_t data_len = 0;
        in.read(reinterpret_cast<char*>(&data_len), sizeof(data_len));
        std::string data(data_len, '\0');
        in.read(&data[0], data_len);
        nodes[i] = new ListNode();
		nodes[i]->data = data;
        // читаем rand_index
        in.read(reinterpret_cast<char*>(&rand_indices[i]), sizeof(rand_indices[i]));
    }
    in.close();

    // Восстанавливаем связи prev, next, rand
    for (uint64_t i = 0; i < node_count; ++i) {
        if (i > 0) nodes[i]->prev = nodes[i - 1];
        if (i + 1 < node_count) nodes[i]->next = nodes[i + 1];
        if (rand_indices[i] >= 0 && static_cast<uint64_t>(rand_indices[i]) < node_count) {
            nodes[i]->rand = nodes[rand_indices[i]];
        }
    }

    return node_count > 0 ? nodes[0] : nullptr;
}

// Вспомогательная функция для вывода списка (отладка)
void printList(ListNode* head) {
    ListNode* current = head;
    int idx = 0;
    while (current) {
        std::cout << "Node " << idx << ": data=\"" << current->data << "\"";
        if (current->rand) {
            // Найдем индекс rand узла для вывода
            ListNode* tmp = head;
            int ridx = 0;
            while (tmp && tmp != current->rand) {
                tmp = tmp->next;
                ++ridx;
            }
            std::cout << ", rand=" << ridx;
        } else {
            std::cout << ", rand=nullptr";
        }
        std::cout << std::endl;
        current = current->next;
        ++idx;
    }
}

// Очистка списка
void deleteList(ListNode* head) {
    while (head) {
        ListNode* next = head->next;
        delete head;
        head = next;
    }
}

int main() {
    const std::string input_file = "inlet.in";
    const std::string output_file = "outlet.out";

    // 1. Строим список из текстового файла
    ListNode* head = buildListFromText(input_file);
    if (!head) {
        std::cerr << "Failed to build list from " << input_file << std::endl;
        return 1;
    }

    std::cout << "Original list:" << std::endl;
    printList(head);

    // 2. Сериализуем в бинарный файл
    serializeList(output_file, head);
    std::cout << "\nSerialized to " << output_file << std::endl;

    // 3. (Проверка) Десериализуем обратно
    ListNode* new_head = deserializeList(output_file);
    if (new_head) {
        std::cout << "\nDeserialized list:" << std::endl;
        printList(new_head);
        deleteList(new_head);
    }

    deleteList(head);
    return 0;
}