//
// Created by gltex on 03.12.2026.
//

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <ranges>
#include <stdexcept>
#include <typeindex>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "CommonCore/Utility/Debug.h"
#include "CommonCore/Utility/System.h"

#define GET_TYPE_ID(t) std::type_index(typeid(t))

namespace cgems::ecs {
    template <typename...>
    struct AreTypesUnique : std::true_type {};

    template <typename T, typename... Rest>
    struct AreTypesUnique<T, Rest...> : std::bool_constant<
            (!std::is_same_v<T, Rest> && ...) && AreTypesUnique<Rest...>::value
    > {};

    template <typename... Components>
    concept Unique = AreTypesUnique<Components...>::value;

    using EntityID = uint64_t;
    using IndexInArray = std::size_t;

    using ComponentTypeID = std::uint32_t;

    using ComponentProfile = std::vector<ComponentTypeID>;

    class IComponentStorage {
    public:
        virtual ~IComponentStorage() = default;

        virtual uint64_t arraySize() = 0;
        virtual void setRaw(IndexInArray index, const void* data) = 0;
        virtual void* getRaw(IndexInArray index) = 0;
        virtual void pushDefault() = 0;
        virtual void removeSwap(IndexInArray index) = 0;
    };

    template <typename T>
    class CGemsComponentStorage : public IComponentStorage {
    public:
        CGemsComponentStorage() {
            static_assert(std::is_nothrow_move_assignable_v<T>, "Components must be nothrow move assignable");
            static_assert(std::is_default_constructible_v<T>, "Components must be default constructible");
        }

        uint64_t arraySize() override {
            return this->_values.size();
        }

        void setRaw(IndexInArray index, const void* data) override {
            this->_values.at(index) = std::move(*static_cast<T*>(data));
        }

        void* getRaw(IndexInArray index) override {
            return &this->_values.at(index);
        }

        void pushDefault() override {
            this->_values.emplace_back();
        }

        void removeSwap(std::size_t index) override {
            DEBUG::ASSERT(index < this->_values.size(), "Component index out of range: {}", index);
            if (index >= this->_values.size()) {
                throw std::out_of_range("Component index out of range");
            }
            if (index != this->_values.size() - 1) {
                this->_values[index] = std::move(this->_values.back());
            }
            this->_values.pop_back();
        }

    private:
        std::vector<T> _values;
    };

    class CGemsWorld;

    class CGemsEntity {
        explicit CGemsEntity(const EntityID entityId)
            : _entityId(entityId) {
        }
        EntityID _entityId{};
        friend class CGemsWorld;
    };

    namespace archetype {
        struct ComponentProfileHash {
            std::size_t operator()(const ComponentProfile& profile) const {
                std::size_t seed = 0;
                for (const auto id : profile) {
                    seed ^= std::hash<ComponentTypeID>{}(id) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
                }
                return seed;
            }
        };

        class IArchetype {
        public:
            virtual ~IArchetype() = default;

            virtual uint64_t getSize() = 0;

            virtual void addEntry(const EntityID& entityId) = 0;
            virtual void removeEntry(const EntityID& entityId) = 0;
            virtual void migrateDataFrom(const IArchetype& oldArchetype, EntityID entityId) = 0;

            [[nodiscard]] virtual const ComponentProfile& getComponentProfile() const = 0;
            [[nodiscard]] virtual bool hasComponent(ComponentTypeID componentId) const = 0;

            [[nodiscard]] virtual const void* getComponentRaw(ComponentTypeID componentId, EntityID entityId) const = 0;

            [[nodiscard]] virtual IComponentStorage* getStoragePtr(ComponentTypeID componentId);

            [[nodiscard]] const IComponentStorage* getStoragePtr(const ComponentTypeID componentId) const {
                return this->getStoragePtr(componentId);
            }
        };

        class CGemsArchetype : public IArchetype {
        public:
            explicit CGemsArchetype(ComponentProfile profile)
                : _profile(std::move(profile)) {}

            ~CGemsArchetype() override = default;

            CLASS_NO_COPY_NO_MOVE(CGemsArchetype)

            uint64_t getSize() override {
                return this->_entities.size();
            }

            void addComponentStorage(ComponentTypeID componentId, std::unique_ptr<IComponentStorage> storage);

            void addEntry(const EntityID& entityId) override;

            void removeEntry(const EntityID& entityId) override;

            const void* getComponentRaw(ComponentTypeID componentId, EntityID entityId) const override;

            void migrateDataFrom(const IArchetype& oldArchetype, EntityID entityId) override;

            bool hasComponent(ComponentTypeID componentId) const override;

            const ComponentProfile& getComponentProfile() const override {
                return _profile;
            }

            [[nodiscard]] IComponentStorage* getStoragePtr(const ComponentTypeID componentId) override {
                const auto it = this->_components.find(componentId);
                return it != this->_components.end() ? it->second.get() : nullptr;
            }

        private:
            void swapAndPop(EntityID entityId);

            ComponentProfile _profile;
            std::unordered_map<ComponentTypeID, std::unique_ptr<IComponentStorage>> _components{};
            std::vector<EntityID> _entities{};
            std::unordered_map<EntityID, IndexInArray> _entityIndexes{};
        };

        class CGemsArchetypesManager {
            struct ComponentMeta {
                explicit ComponentMeta(std::function<std::unique_ptr<IComponentStorage>()> factory)
                    : _createStorage(std::move(factory)) {}

                [[nodiscard]]
                std::unique_ptr<IComponentStorage> createStorage() const {
                    return _createStorage();
                }

            private:
                std::function<std::unique_ptr<IComponentStorage>()> _createStorage;
            };

        public:
            CGemsArchetypesManager() = default;
            ~CGemsArchetypesManager() = default;

            CLASS_NO_COPY_NO_MOVE(CGemsArchetypesManager);

            template <typename... Components>
            requires Unique<Components...>
            std::vector<ComponentTypeID> getArrayOfTypes();

            template <typename T>
            std::optional<ComponentTypeID> getComponentTypeID() const;

            template <typename... Components>
            requires Unique<Components...>
            ComponentProfile getProfile() const;

            template <typename... Components>
            requires Unique<Components...>
            std::vector<IArchetype*> getArchetypesWithAll() const;

            template <typename... Components>
            requires Unique<Components...>
            std::vector<IArchetype*> getArchetypesWithAny() const;

        protected:
            template <typename T>
            ComponentTypeID getOrRegisterComponentTypeID();

            template <typename... Components>
            requires Unique<Components...>
            IArchetype& getOrCreateArchetype();

            IArchetype& getOrCreateArchetype(const ComponentProfile& profile);

            IArchetype* getArchetypeWithExact(const ComponentProfile& profile) const;

            template <typename... Components>
            requires Unique<Components...>
            ComponentProfile getProfileOrCreate();

            template <typename... Components>
            requires Unique<Components...>
            std::vector<ComponentTypeID> getArrayAndRegisterTypes();

            template <typename... Components>
            requires Unique<Components...>
            ComponentProfile getProfileWithAddedOrCreate(const ComponentProfile& existing);

            template <typename... Components>
            requires Unique<Components...>
            ComponentProfile getProfileWithRemoved(const ComponentProfile& existing) const;

        public:
            [[nodiscard]] uint64_t cachedVersion() const {
                return _cachedVersion;
            }

        private:
            friend CGemsWorld;

            uint64_t _cachedVersion {0};
            ComponentTypeID _nextComponentID = 0;
            std::unordered_map<std::type_index, ComponentTypeID> _componentTypes {};
            std::unordered_map<ComponentProfile, std::unique_ptr<IArchetype>, ComponentProfileHash> _archetypesMap {};
            std::unordered_map<ComponentTypeID, std::vector<IArchetype*>> _componentArchetypes {};
            std::unordered_map<ComponentTypeID, ComponentMeta> _componentMeta{};
        };
    }

    namespace query {
        struct ArchetypeData {
            archetype::IArchetype* _archetype{};
            std::vector<IComponentStorage*> _storages;
        };

        class ICGemsQuery {
        public:

        private:
        };

        template<typename... Components>
        class CGemsQuery : public ICGemsQuery {
        public:
            static constexpr std::size_t COMPONENTS_COUNT = sizeof...(Components);

            template<typename Func>
            void each(Func&& fun);

        private:
            explicit CGemsQuery(archetype::CGemsArchetypesManager* manager) : _archetypesManager(manager) {}

            void refresh();

            friend CGemsWorld;
            archetype::CGemsArchetypesManager* _archetypesManager{};
            std::vector<ArchetypeData> _archetypesData {};
            uint64_t _cachedVersion {0};
        };
    }

    class CGemsWorld {
    public:
        struct EntityLocation {
            archetype::IArchetype* _archetype;
        };

        CGemsWorld() = default;
        ~CGemsWorld() = default;

        CLASS_NO_COPY_NO_MOVE(CGemsWorld)

        CGemsEntity createEntity();

        void destroyEntity(const CGemsEntity& entity);

        bool isAlive(const CGemsEntity& entity) const;

        template <typename... Components>
        requires Unique<Components...>
        query::CGemsQuery<Components...>& query();

        template <typename Component>
        Component* addComponent(const CGemsEntity& entity);

        template <typename Component>
        Component* getComponent(const CGemsEntity& entity);

        template <typename Component>
        bool removeComponent(const CGemsEntity& entity);

        template <typename Component>
        bool hasComponent(const CGemsEntity& entity) const;

    private:
        uint64_t _globalEntityCounter {0};
        std::unordered_map<EntityID, EntityLocation> _entityLocations;
        std::unordered_map<ComponentProfile, query::ICGemsQuery, archetype::ComponentProfileHash> _queryCache;
        archetype::CGemsArchetypesManager _archetypesManager {};
    };
}

#include "ECS.tpp"