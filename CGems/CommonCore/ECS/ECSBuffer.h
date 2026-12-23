//
// Created by gltex on 18.12.2026.
//

#pragma once

#include <variant>

#include "ECSComponent.h"
#include "ECSEntity.h"
#include "CommonCore/Utility/Exceptions.h"

namespace cgems::ecs::world {
#ifdef CGEMS_BUILD_TESTS
    namespace command_buffer_tests {
        class ECSCommandBufferTests;
    }
#endif

    class CGemsECSWorld;
}

namespace cgems::ecs::buffer {
    class CGemsECSCommandBuffer;

    struct DeferredEntityID {
        std::size_t _index{};
        bool operator==(const DeferredEntityID&) const = default;
    };

    using EntityReference = std::variant<entity::EntityID, DeferredEntityID>;

    class ICommand {
    public:
        virtual ~ICommand() = default;

        virtual void execute(world::CGemsECSWorld& world, CGemsECSCommandBuffer& commandBuffer) = 0;
    };

    class CreateEntityCommand final : public ICommand {
    public:
        explicit CreateEntityCommand(const DeferredEntityID deferredID)
            : _deferredID(deferredID) {}

        void execute(world::CGemsECSWorld& world, CGemsECSCommandBuffer& commandBuffer) override;

    private:
        DeferredEntityID _deferredID;
    };

    class DestroyEntityCommand final : public ICommand {
    public:
        explicit DestroyEntityCommand(const EntityReference& entity)
            : _entity(entity) {}

        void execute(world::CGemsECSWorld& world, CGemsECSCommandBuffer& commandBuffer) override;

    private:
        EntityReference _entity;
    };

    template<registry::CGemsECSComponent Component>
    class AddComponentCommand final : public ICommand {
    public:
        AddComponentCommand(const EntityReference& entity, Component component)
            : _entity(entity), _component(std::move(component)) {}

        void execute(world::CGemsECSWorld& world, CGemsECSCommandBuffer& commandBuffer) override;

    private:
        EntityReference _entity;
        Component _component;
    };

    template<registry::CGemsECSComponent Component>
    class RemoveComponentCommand final : public ICommand {
    public:
        explicit RemoveComponentCommand(const EntityReference& entity)
            : _entity(entity) {}

        void execute(world::CGemsECSWorld& world,CGemsECSCommandBuffer& commandBuffer) override;

    private:
        EntityReference _entity;
    };

    class CGemsECSCommandBuffer {
    public:
        explicit CGemsECSCommandBuffer(world::CGemsECSWorld& world) : _world(world) {}
        ~CGemsECSCommandBuffer() = default;

        CLASS_NO_COPY_NO_MOVE(CGemsECSCommandBuffer);

        [[nodiscard]] DeferredEntityID createEntity() {
            const DeferredEntityID deferredID{
                ._index = this->_deferredEntities.size()
            };
            this->_deferredEntities.emplace_back(std::nullopt);
            try {
                this->_commands.push_back(std::make_unique<CreateEntityCommand>(deferredID));
            } catch (...) {
                this->_deferredEntities.pop_back();
                throw;
            }
            return deferredID;
        }

        [[nodiscard]] entity::EntityID resolveEntity(const EntityReference& reference) const {
            return std::visit(
                [this]<typename T0>(const T0& value) -> entity::EntityID {
                    using T = std::decay_t<T0>;
                    if constexpr (std::is_same_v<T, entity::EntityID>) {
                        return value;
                    } else {
                        if (value._index >= this->_deferredEntities.size()) {
                            throw exc::CGemsException("Tried to resolve EntityID, but command buffer doesn't contain passed EntityReference");
                        }
                        return this->_deferredEntities.at(value._index).value();
                    }
                }, reference
            );
        }

        template<registry::CGemsECSComponent Component, typename... Args>
        void addComponent(EntityReference entity, Args&&... args) {
            this->_commands.push_back(
                std::make_unique<AddComponentCommand<Component>>(std::move(entity), Component{std::forward<Args>(args)...})
            );
        }

        template<registry::CGemsECSComponent Component>
        void removeComponent(EntityReference entity) {
            this->_commands.push_back(std::make_unique<RemoveComponentCommand<Component>>(std::move(entity)));
        }

        void destroyEntity(EntityReference entity) {
            this->_commands.push_back(std::make_unique<DestroyEntityCommand>(entity));
        }

        void execute() {
            auto it = this->_commands.begin();
            try {
                for (; it != this->_commands.end(); ++it) {
                    (*it)->execute(this->_world, *this);
                }
            } catch (...) {
                this->_commands.erase(this->_commands.begin(), it);
                throw;
            }
            this->_commands.clear();
            //this->_deferredEntities.clear();
        }

        void clear() noexcept {
            this->_commands.clear();
            this->_deferredEntities.clear();
        }

        [[nodiscard]]
        bool empty() const noexcept {
            return this->_commands.empty();
        }

        [[nodiscard]]
        std::size_t size() const noexcept {
            return this->_commands.size();
        }

    private:
#ifdef CGEMS_BUILD_TESTS
        friend class world::command_buffer_tests::ECSCommandBufferTests;
#endif

        friend CreateEntityCommand;

        world::CGemsECSWorld& _world;
        std::vector<std::unique_ptr<ICommand>> _commands;
        std::vector<std::optional<entity::EntityID>> _deferredEntities;
    };
}

#include "ECSBuffer.tpp"