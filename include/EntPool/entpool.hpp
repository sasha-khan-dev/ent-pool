#pragma once

#include <cstdint>
#include <limits>
#include <memory>
#include <vector>
#include <unordered_map>
#include <typeindex>
#include <utility>

namespace entpool {

using Entity = std::uint32_t;
//using Index  = std::uint32_t;

// Интерфейс, чтобы удалить Энтити
class ISparseSet
{
public:
    virtual ~ISparseSet() = default;
    virtual void remove(Entity entity)=0;
    virtual bool has(Entity entity) const=0;
};

// пул для хранения компонентов типа T
template<typename T>
class SparseSet : public ISparseSet
{
private:
    static constexpr std::uint32_t invalid_index = std::numeric_limits<std::uint32_t>::max();

    std::vector<T> _dense;  // Массив компонентов одного типа
    std::vector<Entity> _dense_entities;  //  ID энтити, соответствующие массиву _dense
    std::vector<std::uint32_t> _sparse;   //  Разряженный массив  ID энтити -> индекс 

public:
    bool has(Entity entity) const override
    {
        return entity < _sparse.size() && _sparse[entity] != invalid_index;
    }
    
    // Добавить компонент в пул
    T& add(Entity entity, T component)
    {
        if(entity >= _sparse.size())
            _sparse.resize(static_cast<std::size_t>(entity) + 1, invalid_index);
        
        _sparse[entity] = static_cast<std::uint32_t>(_dense.size());
        _dense_entities.push_back(entity);
        _dense.push_back(std::move(component));
        return _dense.back();
    }
    // Возвращает ссылку на T компонент Энтити
    T& get(Entity entity)
    {
        return _dense[_sparse[entity]];
    }
    
    const T& get(Entity entity) const
    {
        return _dense[_sparse[entity]];
    }

    // Удалить компонент по ID Энтити
    void remove(Entity entity) override
    {
        if(!has(entity))
            return;
        
        const std::uint32_t index_to_remove = _sparse[entity];
        const std::uint32_t last_index = static_cast<std::uint32_t>(_dense.size() - 1);

        if(index_to_remove != last_index)
        {
            Entity last_entity = _dense_entities[last_index];
            _dense[index_to_remove] = std::move(_dense[last_index]);
            _dense_entities[index_to_remove] = last_entity;
            _sparse[last_entity] = index_to_remove;
        }

        _dense.pop_back();
        _dense_entities.pop_back();
        _sparse[entity] = invalid_index;
    }
    
    std::size_t size() const noexcept { return _dense.size(); }
    const std::vector<Entity>& entities() const noexcept { return _dense_entities; }
};

// Главный класс Реестр Энтитей и компонентов
class Registry
{
private:
    Entity _next_id = 0;
    std::vector<Entity> _free_ids;
    std::unordered_map<std::type_index, std::unique_ptr<ISparseSet>> _pools;

    template<typename T>
    SparseSet<T>& get_or_create_pool()
    {
        const std::type_index type_id(typeid(T));
        auto it = _pools.find(type_id);
        if (it == _pools.end())
        {
            auto pool = std::make_unique<SparseSet<T>>();
            auto* raw_ptr = pool.get();
            _pools[type_id] = std::move(pool);
            return *raw_ptr;
        }
        return *static_cast<SparseSet<T>*>(it->second.get());
    }

    template<typename T>
    SparseSet<T>* find_pool()
    {
        auto it = _pools.find(std::type_index(typeid(T)));
        if (it == _pools.end()) {
            return nullptr;
        }
        return static_cast<SparseSet<T>*>(it->second.get());
    }

public:
    // Создает и возвращает новый ID Энтити
    Entity create()
    {
        if(!_free_ids.empty())
        {
            Entity id = _free_ids.back();
            _free_ids.pop_back();
            return id;
        }
        return _next_id++;
    }
    // Удаляет Энтити и все связанные с ней компоненты
    void destroy(Entity entity)
    {
        for(const auto& item : _pools)
        {
            item.second->remove(entity);
        }
        _free_ids.push_back(entity);
    }
    // Создает и привязывает компонент T к Энтите
    template<typename T>
    T& add(Entity entity, T componet)
    {
        return get_or_create_pool<T>().add(entity, std::move(componet));
    }
    // Удаляет компонент T у Энтити
    template<typename T>
    void remove(Entity entity)
    {
        if (auto* pool = find_pool<T>())
            pool->remove(entity);
    }

    template<typename T>
    bool has(Entity entity)
    {
        auto* pool = find_pool<T>();
        return pool != nullptr && pool->has(entity);
    }
    // Возвращает ссылку на T компонент Энтити
    template<typename T>
    T& get(Entity entity)
    {
        return find_pool<T>()->get(entity);
    }
    // Проходит по всем Энтити с компонентом T
    template<typename T, typename Func>
    void each(Func&& func)
    {
        auto* sparse_setT = find_pool<T>();
        if(!sparse_setT) return;

        const auto& entities = sparse_setT->entities();
        for(std::size_t i = entities.size(); i > 0; --i)
        {
            Entity entity = entities[i - 1];
            func(entity, sparse_setT->get(entity));
        }
    }
    // Проходит по всем Энтити с компонентами T1 и T2
    template<typename T1, typename T2, typename Func>
    void each(Func&& func)
    {
        auto* sparse_setT1 = find_pool<T1>();
        auto* sparse_setT2 = find_pool<T2>();
        if (!sparse_setT1 || !sparse_setT2) return;

        const auto& entities = sparse_setT1->entities();
        for (std::size_t i = entities.size(); i > 0; --i)
        {
            Entity entity = entities[i - 1];
            if (sparse_setT2->has(entity))
            {
                func(entity, sparse_setT1->get(entity), sparse_setT2->get(entity));
            }
        }
    }
// Проходит по всем Энтити с компонентами T1, T2 и T3
    template <typename T1, typename T2, typename T3, typename Func>
    void each(Func&& func) {
        auto* sparse_setT1 = find_pool<T1>();
        auto* sparse_setT2 = find_pool<T2>();
        auto* sparse_setT3 = find_pool<T3>();
        if (!sparse_setT1 || !sparse_setT2 || !sparse_setT3) return;

        const auto& entities = sparse_setT1->entities();
        for (std::size_t i = entities.size(); i > 0; --i) {
            Entity entity = entities[i - 1];
            if (sparse_setT2->has(entity) && sparse_setT3->has(entity)) {
                func(entity, sparse_setT1->get(entity), sparse_setT2->get(entity), sparse_setT3->get(entity));
            }
        }
    }
};




}