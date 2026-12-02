//
// Created by ded on 30.09.2026.
//

#pragma once

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>

#include <nlohmann/json.hpp>
#include <assimp/material.h>
#include <glm/vec4.hpp>

#include "CommonCore/Utility/Exceptions.h"
#include "CommonCore/Utility/IO.h"

struct aiMesh;
struct aiScene;
struct aiMaterial;

namespace cgems::client::render::asset {
    inline constexpr uint32_t GEN_VER = 1;

    constexpr bool INVALID = true;
    constexpr bool VALID = false;

    namespace modelGen {
        struct CGemsAssetMeshData {
            std::string _id;
            std::string _materialId;
            uint32_t _idxOffset;
            uint32_t _idxSize;
            uint32_t _vtxOffset;
            uint32_t _vtxSize;
        };

        struct CGemsAssetModelData {
            std::string _id;
            std::vector<CGemsAssetMeshData> _meshes;
            io::CGemsResourcePath _materialsPath;
            io::CGemsResourcePath _cachePath;
            io::CGemsResourcePath _idxPath;
            io::CGemsResourcePath _vtxPath;
        };

        struct CGemsAssetMaterialData {
            std::string _id;
            io::CGemsResourcePath _texturePath;
            glm::vec4 _diffuseColor;
            bool _hasTransparency;
        };

        struct CGemsAssetModelBinData {
            std::ofstream _idxOutput;
            std::ofstream _vtxOutput;
            uint32_t _idxOffset{0};
            uint32_t _vtxOffset{0};

            void writeVTX(const float value) {
                _vtxOutput.write(reinterpret_cast<const char *>(&value), sizeof(value));
            }

            void writeIDX(const uint32_t value) {
                _idxOutput.write(reinterpret_cast<const char *>(&value), sizeof(value));
            }
        };

        struct CGemsAssetFileCacheInfo {
            uint64_t _size;
            int64_t _modifiedTime;
        };

        struct CGemsAssetModelCache {
            uint32_t _version;
            std::unordered_map<std::filesystem::path, CGemsAssetFileCacheInfo> _files;

            void write(std::ofstream& writer) const {
                const uint32_t version = _version;
                const uint64_t fileCount = _files.size();
                writer.write(reinterpret_cast<const char *>(&version), sizeof(version));
                writer.write(reinterpret_cast<const char *>(&fileCount), sizeof(fileCount));
                for (const auto& [path, info]: _files) {
                    const std::string pathString = path.generic_string();
                    const uint64_t pathLength = pathString.size();
                    writer.write(reinterpret_cast<const char *>(&pathLength), sizeof(pathLength));
                    writer.write(pathString.data(), static_cast<std::streamsize>(pathString.size()));
                    writer.write(reinterpret_cast<const char *>(&info._size), sizeof(info._size));
                    writer.write(reinterpret_cast<const char *>(&info._modifiedTime), sizeof(info._modifiedTime));
                }
                if (!writer) {
                    throw exc::CGemsException("Failed to write model cache");
                }
            }

            void read(std::ifstream& input) {
                uint32_t version;
                uint64_t fileCount;
                input.read(reinterpret_cast<char *>(&version), sizeof(version));
                input.read(reinterpret_cast<char *>(&fileCount), sizeof(fileCount));
                if (!input) {
                    throw exc::CGemsException("Failed to read model cache header");
                }
                this->_version = version;
                this->_files.clear();
                for (uint64_t i = 0; i < fileCount; ++i) {
                    uint64_t pathLength;
                    input.read(reinterpret_cast<char *>(&pathLength), sizeof(pathLength));
                    if (!input) {
                        throw exc::CGemsException("Failed to read model cache path length");
                    }
                    if (pathLength > 1024 * 1024) {
                        throw exc::CGemsException("Model cache path is too long");
                    }
                    std::string pathString(pathLength, '\0');
                    input.read(pathString.data(), static_cast<std::streamsize>(pathLength));
                    CGemsAssetFileCacheInfo info{};
                    input.read(reinterpret_cast<char*>(&info._size), sizeof(info._size));
                    input.read(reinterpret_cast<char*>(&info._modifiedTime), sizeof(info._modifiedTime));
                    if (!input) {
                        throw exc::CGemsException("Failed to read model cache entry");
                    }
                    this->_files.emplace(std::filesystem::path(pathString), info);
                }
            }
        };

        struct CGemsAssetProcessedModelOutputData {
            io::CGemsResourcePath _outputModelJSONPath;
            io::CGemsResourcePath _outputMaterialsJSONPath;
        };

        void to_json(nlohmann::json& json, const CGemsAssetMaterialData& material);

        void from_json(const nlohmann::json& json, CGemsAssetMaterialData& material);

        void to_json(nlohmann::json& json, const CGemsAssetMeshData& mesh);

        void from_json(const nlohmann::json& json, CGemsAssetMeshData& mesh);

        void to_json(nlohmann::json& json, const CGemsAssetModelData& model);

        void from_json(const nlohmann::json& json, CGemsAssetModelData& model);

        CGemsAssetProcessedModelOutputData processRawModelAndGetOutputJSON(const io::CGemsResourcePath& rawModelRelativeFile);

        CGemsAssetMaterialData processMaterial(const aiScene& assimpScene, const aiMaterial& assimpMaterial, const std::filesystem::path& currentPath, const std::filesystem::path& directoryToCopyTextures, const std::string& modelId,
                                            uint32_t pos);

        CGemsAssetMeshData processMesh(const aiScene& assimpScene, const aiMesh& assimpMesh, const std::vector<CGemsAssetMaterialData>& materials, CGemsAssetModelBinData& modelBinData, uint32_t pos);

        CGemsAssetModelCache genModelCache(const io::CGemsResourcePath& rawModelRootDirectory);

        bool isInvalidCache(const io::CGemsResourcePath& cacheFile, const io::CGemsResourcePath& modelRootDirectory);

        std::vector<float> processUV(const aiMesh& aiMesh);

        std::vector<uint32_t> processIndices(const aiMesh& aiMesh);

        std::vector<float> processVertices(const aiMesh& aiMesh);

        io::CGemsResourcePath processTextureAndGetRelativePath(const aiScene& assimpScene, const aiMaterial& assimpMaterial, const std::filesystem::path& currentPath, const std::filesystem::path& directoryToCopyTextures,
                                                                       aiTextureType textureType);
    }

    namespace modelLoad {
        struct CGemsAssetLoadedModelData {
            modelGen::CGemsAssetModelData _modelData;
            std::vector<modelGen::CGemsAssetMaterialData> _materialsData;
        };

        std::vector<modelGen::CGemsAssetMaterialData> loadMaterialsJSON(const io::CGemsResourcePath& materialsFile);

        modelGen::CGemsAssetModelData loadModelJSON(const io::CGemsResourcePath& modelFile);

        CGemsAssetLoadedModelData loadModelWithMaterials(const io::CGemsResourcePath& modelFile);
    }
}
