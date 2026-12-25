#include "EntPool/entpool.hpp"
#include <iostream>

struct Position
{
    float x = 0.0f;
    float y = 0.0f;
};

struct Velocity
{
    float dx = 0.0f;
    float dy = 0.0f;
};

struct Boss
{
    int hp = 100;
    int rage_level = 1;
    float speed_multiplier = 1.0f;
};



int main()
{
    entpool::Registry reg;
    entpool::Entity player = reg.create();
    reg.add(player, Position{.x = 5.0f, .y = 10.0f});
    reg.add(player, Velocity{.dx = 4.0f, .dy = 4.0f});

    entpool::Entity tree = reg.create();
    reg.add(tree, Position{-6.0f, 8.0f});
    
    entpool::Entity barrel = reg.create();
    reg.add(barrel, Position{});
    reg.add(barrel, Velocity{});

    std::cout << "Created 3 Entity\n";
    std::cout << "Player: " << "Entity ID  " << player;
    if(reg.has<Position>(player)) std::cout << " has Position ";
    if(reg.has<Velocity>(player)) std::cout << "Velocity component\n";
    else std::cout << "component\n";

    reg.destroy(player);
    entpool::Entity tree_2 = reg.create();
    std::cout << "Tree 2: " << "Entity ID  " << tree_2; // Должно быть снова 0
    if(reg.has<Position>(tree_2)) std::cout << " has Position ";
    if(reg.has<Velocity>(tree_2)) std::cout << "Velocity component\n";
    else std::cout << "component\n";

}