# EntPool

Легковесный ECS-фреймворк **(Entity Component System)**, написанный на современном C++, построенный на **разреженных множествах**. 


![Скрин](docs/sparse.png)

## Основные характеристики

- **Библиотека из одного заголовочного файла без внешних зависимостей:** Сделайте include `entpool.hpp` и начните использовать.
- **Cache-Friendly Data Layout:** Компоненты одного типа лежат непрерывно в плотных массивах, что обеспечивает быстрый последовательный перебор без лишних промахов кэша.
- **Поиск, добавление и удаление за $O(1)$:** В основе лежит структура Sparse Set с приёмом *swap-and-pop*, позволяющая удалять компоненты за константное время без фрагментации памяти
- **Переиспользование ID сущностей:** Идентификаторы удалённых сущностей возвращаются во внутренний список свободных слотов (*free list*), чтобы разреженные массивы не разрастались.
## Обзор архитектуры

Каждый тип компонента `T` управляется независимым объектом `SparseSet<T>`, содержащим три массива:

![Архитектура](docs/SparseSet_3.png)



Каждый пул наследуется от интерфейса `ISparseSet`. Это позволялет объекту `Registry` единообразно управлять разнородными пулами при удалении сущностей.

## Пример использования

```cpp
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

```

## Собрать пример

Чтобы собрать и запустить прилагаемый пример
```bash
git clone https://github.com/sasha-khan-dev/ent-pool.git
cd EntPool
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release

# Запустить на Linux / macOS:
./build/EntPool

# Запустить на Windows:
.\build\Release\EntPool.exe
```

## API Reference

| Метод | Описание |
| :--- | :--- |
| `Entity create()` | Создает новую сущность или повторно использует ранее уничтоженный ID. |
| `void destroy(Entity id)` | Удаляет сущность и все привязанные к ней компоненты. |
| `T& add(Entity id, T component)` | Создает и привязывает комнонент `T` к сущности. |
| `void remove<T>(Entity id)` | Удаляет компонент `T` у сущности за $O(1)$ время. |
| `bool has<T>(Entity id)` | Проверяет, есть ли у сущности компонент `T`. |
| `T& get<T>(Entity id)` | Возвращает ссылку на компонент `T` сущности. |
| `void each<T1,T2>(Func&& func)` | Проходит по всем сущностям с набором компонентов и вызывает func. |
