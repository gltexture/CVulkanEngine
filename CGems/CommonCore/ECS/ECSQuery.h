//
// Created by ded on 14.12.2026.
//

#pragma once

#include <atomic>
#include <typeindex>

#include "ECSArchetypes.h"
#include "ECSComponent.h"

#include "CommonCore/Utility/Exceptions.h"
#include "CommonCore/Utility/System.h"

namespace cgems::ecs::registry {
    class CGemsECSComponentsRegistry;
}

namespace cgems::ecs::query {
    class ECSOperationGuard {
    public:
        explicit ECSOperationGuard(std::uint32_t& lockingCount) : _lockingCount(lockingCount) {
            ++_lockingCount;
        }

        ~ECSOperationGuard() {
            --_lockingCount;
        }

        CLASS_NO_COPY_NO_MOVE(ECSOperationGuard);

    private:
        std::uint32_t& _lockingCount;
    };

    template<registry::CGemsECSComponent Component>
    struct With {};

    template<registry::CGemsECSComponent Component>
    struct Without {};

    template<registry::CGemsECSComponent... Components>
    struct AnyOf {};

    template<registry::CGemsECSComponent Component>
    struct Read {};

    template<registry::CGemsECSComponent Component>
    struct Write {};

    enum class QueryAccessMode {
        Read,
        Write
    };

    struct QueryComponentAccess {
        registry::ComponentTypeID _typeID;
        QueryAccessMode _mode;

        bool operator==(const QueryComponentAccess& other) const {
            return _typeID == other._typeID && _mode == other._mode;
        };
    };

    struct CGemsQueryDescriptor {
        std::vector<registry::ComponentTypeID> _required;
        std::vector<registry::ComponentTypeID> _excluded;
        std::vector<std::vector<registry::ComponentTypeID>> _anyOf;
        std::vector<QueryComponentAccess> _access;

        bool operator==(const CGemsQueryDescriptor&) const = default;
    };

    struct CGemsQueryCacheKey {
        CGemsQueryDescriptor _descriptor;
        std::type_index _queryType;

        bool operator==(const CGemsQueryCacheKey&) const = default;
    };

    struct QueryComponentAccessHash {
        std::size_t operator()(const QueryComponentAccess& access) const noexcept {
            std::size_t seed = std::hash<registry::ComponentTypeID>{}(access._typeID);
            seed ^= std::hash<QueryAccessMode>{}(access._mode) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
            return seed;
        }
    };

    struct CGemsQueryDescriptorHash {
        std::size_t operator()(const CGemsQueryDescriptor& descriptor) const noexcept {
            std::size_t seed = 0;
            const auto combine = [&seed](const std::size_t value) {
                seed ^= value + 0x9e3779b9 + (seed << 6) + (seed >> 2);
            };
            for (const auto t : descriptor._required) {
                combine(std::hash<registry::ComponentTypeID>{}(t));
            }
            for (const auto t : descriptor._excluded) {
                combine(std::hash<registry::ComponentTypeID>{}(t));
            }
            for (const auto& t : descriptor._anyOf) {
                combine(t.size());
                for (const auto t_inner : t) {
                    combine(std::hash<registry::ComponentTypeID>{}(t_inner));
                }
            }
            for (const auto& t : descriptor._access) {
                combine(QueryComponentAccessHash{}(t));
            }
            return seed;
        }
    };

    struct CGemsQueryCacheKeyHash {
        std::size_t operator()(const CGemsQueryCacheKey& key) const noexcept {
            std::size_t seed = CGemsQueryDescriptorHash{}(key._descriptor);
            const auto hash = key._queryType.hash_code();
            seed ^= hash + 0x9e3779b9 + (seed << 6) + (seed >> 2);
            return seed;
        }
    };

    enum class QueryFilterKind {
        Required,
        Excluded,
        AnyOf,
        Read,
        Write
    };

    template<typename T>
    struct QueryFilterTraits;

    template<registry::CGemsECSComponent Component>
    struct QueryFilterTraits<With<Component>> {
        static constexpr bool IsValid = true;
        static constexpr auto Kind = QueryFilterKind::Required;

        using ComponentType = Component;
        using AccessType = void;
    };

    template<registry::CGemsECSComponent Component>
    struct QueryFilterTraits<Without<Component>> {
        static constexpr bool IsValid = true;
        static constexpr auto Kind = QueryFilterKind::Excluded;

        using ComponentType = Component;
        using AccessType = void;
    };

    template<registry::CGemsECSComponent... Components>
    struct QueryFilterTraits<AnyOf<Components...>> {
        static_assert(sizeof...(Components) > 0);

        static constexpr bool IsValid = true;
        static constexpr auto Kind = QueryFilterKind::AnyOf;

        using ComponentsTypes = std::tuple<Components...>;
        using AccessType = void;
    };

    template<registry::CGemsECSComponent Component>
    struct QueryFilterTraits<Read<Component>> {
        static constexpr bool IsValid = true;
        static constexpr auto Kind = QueryFilterKind::Read;

        using ComponentType = Component;
        using AccessType = const Component&;
    };

    template<registry::CGemsECSComponent Component>
    struct QueryFilterTraits<Write<Component>> {
        static constexpr bool IsValid = true;
        static constexpr auto Kind = QueryFilterKind::Write;

        using ComponentType = Component;
        using AccessType = Component&;
    };

    enum class QueryAccessKind {
        Read,
        Write
    };

    template<QueryAccessKind Kind, typename... Filters>
    struct QueryAccessTypes;

    template<QueryAccessKind Kind>
    struct QueryAccessTypes<Kind> {
        using Type = std::tuple<>;
    };

    template<QueryAccessKind Kind, typename Filter, typename... Rest>
    struct QueryAccessTypes<Kind, Filter, Rest...> {
    private:
        using Current = QueryFilterTraits<Filter>;
        using Remaining = typename QueryAccessTypes<Kind, Rest...>::Type;

        static constexpr bool IsAccessible =
            Kind == QueryAccessKind::Read
                ? Current::Kind == QueryFilterKind::Read ||
                  Current::Kind == QueryFilterKind::Write
                : Current::Kind == QueryFilterKind::Write;

    public:
        using Type = std::conditional_t<
            IsAccessible,
            decltype(std::tuple_cat(
                std::declval<std::tuple<typename Current::AccessType>>(),
                std::declval<Remaining>()
            )),
            Remaining
        >;
    };

    template<typename... Rest>
    struct QueryGetTypesForGenerationCheck;

    template<>
    struct QueryGetTypesForGenerationCheck<> {
        using TypesExcluded = std::tuple<>;
        using TypesRequired = std::tuple<>;
        using TypesAny = std::tuple<>;
    };

    template<typename Component, typename... Rest>
    struct QueryGetTypesForGenerationCheck<With<Component>, Rest...> {
        using Remaining = QueryGetTypesForGenerationCheck<Rest...>;
        using TypesExcluded = typename Remaining::TypesExcluded;
        using TypesRequired = decltype(std::tuple_cat(
            std::declval<std::tuple<Component>>(),
            std::declval<typename Remaining::TypesRequired>()
        ));
        using TypesAny = typename Remaining::TypesAny;
    };

    template<typename Component, typename... Rest>
    struct QueryGetTypesForGenerationCheck<Without<Component>, Rest...> {
        using Remaining = QueryGetTypesForGenerationCheck<Rest...>;
        using TypesExcluded = decltype(std::tuple_cat(
            std::declval<std::tuple<Component>>(),
            std::declval<typename Remaining::TypesExcluded>()
        ));
        using TypesRequired = typename Remaining::TypesRequired;
        using TypesAny = typename Remaining::TypesAny;
    };

    template<typename... Components, typename... Rest>
    struct QueryGetTypesForGenerationCheck<AnyOf<Components...>, Rest...> {
        using Remaining = QueryGetTypesForGenerationCheck<Rest...>;
        using TypesExcluded = typename Remaining::TypesExcluded;
        using TypesRequired = typename Remaining::TypesRequired;
        using TypesAny = decltype(std::tuple_cat(
            std::declval<std::tuple<std::tuple<Components...>>>(),
            std::declval<typename Remaining::TypesAny>()
        ));
    };

    template<typename Component, typename... Rest>
    struct QueryGetTypesForGenerationCheck<Write<Component>, Rest...> {
        using Remaining = QueryGetTypesForGenerationCheck<Rest...>;
        using TypesExcluded = typename Remaining::TypesExcluded;
        using TypesRequired = decltype(std::tuple_cat(
            std::declval<std::tuple<Component>>(),
            std::declval<typename Remaining::TypesRequired>()
        ));
        using TypesAny = typename Remaining::TypesAny;
    };

    template<typename Component, typename... Rest>
    struct QueryGetTypesForGenerationCheck<Read<Component>, Rest...> {
        using Remaining = QueryGetTypesForGenerationCheck<Rest...>;
        using TypesExcluded = typename Remaining::TypesExcluded;
        using TypesRequired = decltype(std::tuple_cat(
            std::declval<std::tuple<Component>>(),
            std::declval<typename Remaining::TypesRequired>()
        ));
        using TypesAny = typename Remaining::TypesAny;
    };


    template<typename... Types>
    struct QueryDeduplicateTypes;

    template<>
    struct QueryDeduplicateTypes<> {
        using Type = std::tuple<>;
    };

    template<typename Component, typename... Rest>
    struct QueryDeduplicateTypes<Component, Rest...> {
    private:
        using Remaining = typename QueryDeduplicateTypes<Rest...>::Type;

        template<typename T, typename Tuple>
        struct Contains;

        template<typename T, typename... Types>
        struct Contains<T, std::tuple<Types...>>
            : std::bool_constant<(std::is_same_v<T, Types> || ...)> {};
    public:
        using Type = std::conditional_t<
            Contains<Component, Remaining>::value,
            Remaining, decltype(std::tuple_cat(
                std::declval<std::tuple<Component>>(),
                std::declval<Remaining>()
            ))
        >;
    };


    template<typename Tuple>
    struct QueryDeduplicateGroupOfTypes;

    template<typename... Types>
    struct QueryDeduplicateGroupOfTypes<std::tuple<Types...>> {
        using Type = typename QueryDeduplicateTypes<Types...>::Type;
    };

    template<typename Tuple>
    struct QueryDeduplicateGroups;

    template<typename... Groups>
    struct QueryDeduplicateGroups<std::tuple<Groups...>> {
        using Type = std::tuple<typename QueryDeduplicateGroupOfTypes<Groups>::Type...>;
    };


    template<typename T>
    using QueryComponentType = std::remove_cvref_t<T>;

    template<typename T>
    concept ECSQueryFilter =
        requires {
            { QueryFilterTraits<T>::IsValid } -> std::convertible_to<bool>;
            { QueryFilterTraits<T>::Kind } -> std::convertible_to<QueryFilterKind>;
        };

    template<typename Component, typename Tuple>
    struct ECSComponentContainsInCheck;

    template<typename Component, typename... Types>
    struct ECSComponentContainsInCheck<Component, std::tuple<Types...>>
        : std::bool_constant<(std::is_same_v<Component, std::remove_cvref_t<Types>> || ...)> {};

    class CGemsQueryDescriptorBuilder {
    public:
        explicit CGemsQueryDescriptorBuilder(const registry::CGemsECSComponentsRegistry& componentsRegistry)
            : _componentsRegistry(componentsRegistry) {}

        CLASS_NO_COPY_NO_MOVEASSIGN(CGemsQueryDescriptorBuilder);

        template<ECSQueryFilter... Filters>
        CGemsQueryDescriptor build();

    private:
        const registry::CGemsECSComponentsRegistry& _componentsRegistry;

        template<registry::CGemsECSComponent Component>
        [[nodiscard]] registry::ComponentTypeID getTypeID() const;

        template<typename... Components>
        void appendAnyOf(CGemsQueryDescriptor& descriptor, std::tuple<Components...>);

        template<typename Filter>
        void appendFilter(CGemsQueryDescriptor& descriptor);

        void normalize(CGemsQueryDescriptor& descriptor);
        void validate(const CGemsQueryDescriptor& descriptor) const;
    };

    template<typename ReadTypes, typename WriteTypes>
    class CGemsECSQueryContext {
    public:
        CGemsECSQueryContext(const registry::CGemsECSComponentsRegistry& componentsRegistry, archetype::CGemsECSArchetype* archetype, const archetype::ArchetypeEntityIndex entityIndex)
            : _componentsRegistry(componentsRegistry), _archetype(archetype), _entityIndex(entityIndex) {}
        ~CGemsECSQueryContext() = default;

        CLASS_NO_COPY_NO_MOVEASSIGN(CGemsECSQueryContext);

        template<registry::CGemsECSComponent Component>
        requires ECSComponentContainsInCheck<Component, ReadTypes>::value
        const Component& read();

        template<registry::CGemsECSComponent Component>
        requires ECSComponentContainsInCheck<Component, WriteTypes>::value
        Component& write();

    private:
        const registry::CGemsECSComponentsRegistry& _componentsRegistry;
        archetype::CGemsECSArchetype* _archetype;
        archetype::ArchetypeEntityIndex _entityIndex;
    };

    struct QueryGeneration {
        std::unordered_map<registry::ComponentTypeID, uint64_t> _componentsGeneration;
        uint64_t _archetypesGeneration {0};
    };

    class ICGemsQuery {
    public:
        virtual ~ICGemsQuery() = default;
        QueryGeneration _generation {};

        [[nodiscard]] std::uint64_t getInstanceID() const noexcept {
            return _instanceID;
        }

    private:
        inline static std::atomic_uint64_t _nextInstanceID{0};

        const std::uint64_t _instanceID {
            _nextInstanceID.fetch_add(1, std::memory_order_relaxed)
        };
    };

    template<ECSQueryFilter... Filters>
    class CGemsECSQuery : public ICGemsQuery {
    public:
        CGemsECSQuery(std::vector<archetype::CGemsECSArchetype*>&& archetypes, const registry::CGemsECSComponentsRegistry& componentsRegistry, std::uint32_t& lockingCount)
            : _lockingCount(lockingCount), _componentsRegistry(componentsRegistry), _archetypes(std::move(archetypes)) {}
        ~CGemsECSQuery() override = default;

        CLASS_NO_COPY_NO_MOVEASSIGN(CGemsECSQuery);

        template<typename Function>
        void forEach(Function&& function);

    private:
        std::uint32_t& _lockingCount;
        const registry::CGemsECSComponentsRegistry& _componentsRegistry;
        std::vector<archetype::CGemsECSArchetype*> _archetypes;
    };

    class CGemsECSQueryManager {
    public:
        explicit CGemsECSQueryManager(const archetype::CGemsECSArchetypesManager& archetypesManager, const registry::CGemsECSComponentsRegistry& componentsRegistry)
            : _archetypesManager(archetypesManager), _componentsRegistry(componentsRegistry) {}

        CLASS_NO_COPY_NO_MOVE(CGemsECSQueryManager);

        template<ECSQueryFilter... Filters>
        CGemsECSQuery<Filters...>& query(uint32_t& lockingCount);

        template<typename... AccessTypes>
        std::vector<registry::ComponentTypeID> getComponentTypeIDs(const std::tuple<AccessTypes...>&) const;

    private:
        template<ECSQueryFilter... Filters>
        bool shouldBeInvalidated(ICGemsQuery& query);

        const archetype::CGemsECSArchetypesManager& _archetypesManager;
        const registry::CGemsECSComponentsRegistry& _componentsRegistry;
        std::unordered_map<CGemsQueryCacheKey, std::unique_ptr<ICGemsQuery>, CGemsQueryCacheKeyHash> _cache;
    };
}

#include "ECSQuery.tpp"