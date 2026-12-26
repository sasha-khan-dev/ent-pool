#include "EntPool/entpool.hpp"
#include <iostream>

struct Position {
    float x = 0.0f;
    float y = 0.0f;
};

struct Velocity {
    float dx = 0.0f;
    float dy = 0.0f;
};

struct Boss {
    float speed_multiplier = 2.0f;
};

int main() {
    entpool::Registry reg;

    // Создание Энтити Босса
    auto boss = reg.create();
    reg.add(boss, Position{0.0f, 0.0f});
    reg.add(boss, Velocity{1.5f, 1.0f});
    reg.add(boss, Boss{2.5f});

    // Создание статичного дерева (Position only)
    auto tree = reg.create();
    reg.add(tree, Position{50.0f, 50.0f});

    // Обновить только сущности, у которых есть компоненты Position, Velocity и Boss
    const float dt = 0.016f;  // Время одного кадра при 60 fps
    reg.each<Position, Velocity, Boss>([dt](entpool::Entity id, Position& pos, Velocity& vel, Boss& boss_data) {
        pos.x += vel.dx * boss_data.speed_multiplier * dt;
        pos.y += vel.dy * boss_data.speed_multiplier * dt;
        std::cout << "Boss " << id << " moved to (" << pos.x << ", " << pos.y << ")\n";
    });

    // Удаление сущности и переиспользование её ID
    reg.destroy(boss);
    auto recycled = reg.create();
    std::cout << "Recycled entity ID: " << recycled << "\n";

    return 0;
}
