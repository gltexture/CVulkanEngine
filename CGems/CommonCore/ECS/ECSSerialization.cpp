//
// Created by gltex on 21.12.2026.
//

#include "ECSSerialization.h"

#include "ECSWorld.h"
#include "CommonCore/Binary/BInaryOperations.h"
#include "CommonCore/Utility/Logging.h"

namespace cgems::ecs::registry {
    void CGemsECSWorldSerializer::serialize(const world::CGemsECSWorld& world, binary::BinaryWriter& writer, const ExceptionStrategy exceptionStrategy) {
        const std::size_t start = writer.getDataSize();
        try {
            std::uint32_t serializedArchetypesCount{0};
            const std::size_t archetypesCountOffset = writer.reserveUInt32();
            for (const auto& [signature, archetype] : world._archetypesManager._archetypes) {
                const auto entityCount = archetype->getEntityCount();
                if (entityCount == 0) {
                    continue;
                }
                std::vector<const ComponentMeta*> metaPerSignatureID;
                if (!serializeArchetypeSignature(world, metaPerSignatureID, signature, writer, exceptionStrategy)) {
                    continue;
                }
                const std::size_t entitiesCountOffset = writer.reserveUInt32();
                std::uint32_t serializedEntitiesCount{0};
                for (std::uint32_t i = 0; i < entityCount; ++i) {
                    const std::size_t entityDataSizeOffset = writer.reserveUInt32();
                    const std::size_t entityDataStart = writer.getDataSize();
                    try {
                        for (std::size_t componentIndex = 0; componentIndex < signature.size(); ++componentIndex) {
                            const auto typeID = signature[componentIndex];
                            auto* componentStorage = archetype->getComponentStorage(typeID);
                            const auto* meta = metaPerSignatureID[componentIndex];
                            const void* data = componentStorage->dataAt(i);
                            const std::size_t componentDataSizeOffset = writer.reserveUInt32();
                            const std::size_t componentDataStart = writer.getDataSize();
                            meta->_serialize(data, writer);
                            const std::size_t componentDataSize = writer.getDataSize() - componentDataStart;
                            if (componentDataSize > std::numeric_limits<std::uint32_t>::max()) {
                                throw exc::CGemsException("Serialized component data is too large");
                            }
                            writer.patchUInt32(componentDataSizeOffset, static_cast<std::uint32_t>(componentDataSize));
                        }
                        const std::size_t entityDataSize = writer.getDataSize() - entityDataStart;
                        if (entityDataSize > std::numeric_limits<std::uint32_t>::max()) {
                            throw exc::CGemsException("Entity data size is too large");
                        }
                        writer.patchUInt32(entityDataSizeOffset, static_cast<std::uint32_t>(entityDataSize));
                        ++serializedEntitiesCount;
                    } catch (const std::exception& ex) {
                        writer.truncate(entityDataSizeOffset);
                        switch (exceptionStrategy) {
                        case ExceptionStrategy::Throw:
                            throw;
                        case ExceptionStrategy::WarnAndSkip:
                            log::warn("Failed to serialize entity: {}", ex.what());
                            continue;
                        case ExceptionStrategy::Skip:
                            continue;
                        }
                        throw exc::CGemsException("Invalid exception strategy");
                    }
                }
                writer.patchUInt32(entitiesCountOffset, serializedEntitiesCount);
                ++serializedArchetypesCount;
            }
            writer.patchUInt32(archetypesCountOffset, serializedArchetypesCount);
        } catch (...) {
            writer.truncate(start);
            throw;
        }
    }

    void CGemsECSWorldSerializer::deserialize(world::CGemsECSWorld& world, binary::BinaryReader& reader, const ExceptionStrategy exceptionStrategy) {
        const std::size_t start = reader.getPosition();
        try {
            const std::uint32_t archetypesCount = reader.readUInt32();
            for (std::uint32_t i = 0; i < archetypesCount; ++i) {
                const auto signatureData = deserializeArchetypeSignature(world, reader, exceptionStrategy);
                const std::uint32_t entitiesCount = reader.readUInt32();
                if (!signatureData.has_value()) {
                    for (std::uint32_t e = 0; e < entitiesCount; ++e) {
                        reader.skip(reader.readUInt32());
                    }
                    continue;
                }
                for (std::uint32_t e = 0; e < entitiesCount; ++e) {
                    const std::uint32_t entityDataSize = reader.readUInt32();
                    binary::BinaryReader entityReader(reader.readBytes(entityDataSize));
                    const entity::EntityID entityId = world.createEntity();
                    try {
                        for (const auto& [_typeID, _version, _meta] : *signatureData) {
                            const std::uint32_t componentDataSize = entityReader.readUInt32();
                            void* data = world.addComponentByTypeID(entityId, _typeID);
                            if (data == nullptr) {
                                throw exc::CGemsException("Failed to create component on entity: {}", entityId._index);
                            }
                            binary::BinaryReader componentReader(entityReader.readBytes(componentDataSize));
                            _meta->_deserialize(data, componentReader, _version);
                            if (!componentReader.isFinished()) {
                                throw exc::CGemsException("Component deserializer did not consume all data");
                            }
                        }
                        if (!entityReader.isFinished()) {
                            throw exc::CGemsException("Entity deserializer did not consume all data");
                        }
                    } catch (const std::exception& ex) {
                        world.destroyEntity(entityId);
                        switch (exceptionStrategy) {
                        case ExceptionStrategy::Throw:
                            throw;
                        case ExceptionStrategy::WarnAndSkip:
                            log::warn("Failed to deserialize entity: {}", ex.what());
                            continue;
                        case ExceptionStrategy::Skip:
                            continue;
                        }
                        throw exc::CGemsException("Invalid exception strategy");
                    } catch (...) {
                        world.destroyEntity(entityId);
                        throw;
                    }
                }
            }
        } catch (...) {
            reader.setPosition(start);
            throw;
        }
    }

    bool CGemsECSWorldSerializer::serializeArchetypeSignature(const world::CGemsECSWorld& world, std::vector<const ComponentMeta*>& metaPerSignatureID, const archetype::ArchetypeSignature& archetypeSignature, binary::BinaryWriter& writer, const ExceptionStrategy exceptionStrategy) {
        if (archetypeSignature.size() > std::numeric_limits<std::uint32_t>::max()) {
            throw exc::CGemsException("Archetype signature is too large");
        }
        std::vector<const ComponentMeta*> temporaryMeta;
        temporaryMeta.reserve(archetypeSignature.size());
        try {
            for (const auto& typeID : archetypeSignature) {
                const auto* meta = world._componentsRegistry.getMetaByID(typeID);
                if (meta == nullptr) {
                    throw exc::CGemsException("Unknown type, ComponentID: {}", typeID);
                }
                if (!meta->needsSerialization()) {
                    throw exc::CGemsException("The component should be serializable!, ComponentID: {}", typeID);
                }
                temporaryMeta.push_back(meta);
            }
        } catch (const exc::CGemsException& ex) {
            switch (exceptionStrategy) {
            case ExceptionStrategy::Throw:
                throw;
            case ExceptionStrategy::WarnAndSkip:
                log::warn("{}", ex.what());
                return false;
            case ExceptionStrategy::Skip:
                return false;
            }
            throw exc::CGemsException("Invalid exception strategy");
        }
        writer.writeUInt32(static_cast<std::uint32_t>(temporaryMeta.size()));
        for (const auto* meta : temporaryMeta) {
            writer.writeUInt64(meta->_guid);
            writer.writeUInt32(meta->_version);
        }
        metaPerSignatureID = std::move(temporaryMeta);
        return true;
    }

    CGemsECSWorldSerializer::DeserializedData CGemsECSWorldSerializer::deserializeArchetypeSignature(const world::CGemsECSWorld& world, binary::BinaryReader& reader, const ExceptionStrategy exceptionStrategy) {
        const auto componentCount = reader.readUInt32();
        std::vector<DeserializedComponentMeta> result;
        if (componentCount > reader.getRemainingSize() / (sizeof(std::uint64_t) + sizeof(std::uint32_t))) {
            throw exc::CGemsException("Truncated archetype signature");
        }
        result.reserve(componentCount);
        const auto signatureEnd = reader.getPosition() + componentCount * (sizeof(std::uint64_t) + sizeof(std::uint32_t));
        try {
            for (std::uint32_t i = 0; i < componentCount; ++i) {
                const auto guid = reader.readUInt64();
                const auto version = reader.readUInt32();
                const auto* meta = world._componentsRegistry.getMetaByGUID(guid);
                if (meta == nullptr) {
                    throw exc::CGemsException("Unknown component GUID: {}", guid);
                }
                if (!meta->needsSerialization()) {
                    throw exc::CGemsException("Component is not serializable, GUID: {}", guid);
                }
                result.push_back({
                    ._typeID = meta->_typeID,
                    ._version = version,
                    ._meta = meta
                });
            }
        } catch (const exc::CGemsException& ex) {
            switch (exceptionStrategy) {
            case ExceptionStrategy::Throw:
                throw;
            case ExceptionStrategy::WarnAndSkip:
                log::warn("{}", ex.what());
                reader.setPosition(signatureEnd);
                return std::nullopt;
            case ExceptionStrategy::Skip:
                reader.setPosition(signatureEnd);
                return std::nullopt;
            }
            throw exc::CGemsException("Invalid exception strategy");
        }
        return result;
    }
}
