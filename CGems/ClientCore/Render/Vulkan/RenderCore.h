#pragma once

#include <cstdint>
#include <initializer_list>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

#include <fmt/format.h>

#include <vulkan/vk_enum_string_helper.h>
#include <vulkan/vulkan_core.h>

#include "Pipeline.h"
#include "CommonCore/Utility/Exceptions.h"
#include "CommonCore/Utility/System.h"

namespace cgems::client::window {
    class CGemsGlfwWindow;
}

namespace cgems::client::render::vk {
    class CGemsVkDescriptorAllocator;

    namespace memalloc {
        class CGemsVmaMemoryAllocator;
    }

    class CGemsVkSurface;
    class CGemsVkSwapChain;
}

namespace cgems::client::render::vk {
    using QueueFamilyBitMask = uint32_t;

    constexpr static uint32_t CGEMS_VK_API_VER = VK_API_VERSION_1_3;

    struct CGemsVkQueueFamilyBitMasks {
        static constexpr QueueFamilyBitMask GRAPHICS = 1u << 0;
        static constexpr QueueFamilyBitMask COMPUTE = 1u << 1;
        static constexpr QueueFamilyBitMask TRANSFER = 1u << 2;
        static constexpr QueueFamilyBitMask PRESENT = 1u << 3;
    };

    struct CGemsQueueFamilyCreationRequest {
        QueueFamilyBitMask _bitMask;
        uint32_t _queueCount;
        std::vector<float> _priorities;
    };

    struct CGemsQueueFamilyRegisteredData {
        QueueFamilyBitMask _bitMask;
        uint32_t _queueCount;
        uint32_t _queueFamilyIndex;
    };

    struct CGemsVkContextBuildData {
        bool _debugMode{false};
    };

    struct CGemsVkInstanceBuildData {
        std::initializer_list<std::string> _requiredLayers;
        std::initializer_list<std::string> _requiredExtensions;
    };

    struct CGemsVkPhysicalDeviceBuildData {
        std::initializer_list<std::string> _requiredLayers;
        std::initializer_list<std::string> _requiredExtensions;
    };

    struct CGemsVkLogicalDeviceBuildData {
        std::vector<CGemsQueueFamilyCreationRequest> _queueFamilyCreationRequests;
    };

    class CGemsVkQueueFamiliesRegistry {
    public:
        CGemsVkQueueFamiliesRegistry() = default;

        ~CGemsVkQueueFamiliesRegistry() = default;

        void registerQueueFamily(QueueFamilyBitMask bitMask, uint32_t queueCount, uint32_t queueFamilyIndex);

        [[nodiscard]] const std::vector<CGemsQueueFamilyRegisteredData>& registeredData() const {
            return _registeredData;
        }

    private:
        std::vector<CGemsQueueFamilyRegisteredData> _registeredData{};
    };

    struct CGemsVkLayersAndExtensionsData {
        std::unordered_set<std::string> _enabledLayers{};
        std::unordered_set<std::string> _enabledExtensions{};

        bool hasVkInstanceRequiredLayer(const std::string& layerName) const {
            return this->_enabledLayers.contains(layerName);
        }

        bool hasVkInstanceRequiredExtension(const std::string& extName) const {
            return this->_enabledExtensions.contains(extName);
        }
    };

    class CGemsVkInstance {
    public:
        CGemsVkInstance(
            const CGemsVkContextBuildData& contextBuildData,
            const CGemsVkInstanceBuildData& instanceBuildData);

        ~CGemsVkInstance();

        [[nodiscard]] VkInstance vkInstance() const {
            return _vkInstance;
        }

        [[nodiscard]] VkDebugUtilsMessengerEXT vkDebugMessenger() const {
            return _vkDebugMessenger;
        }

        [[nodiscard]] const CGemsVkLayersAndExtensionsData& vkInstanceLayersExtensionsData() const {
            return _vkInstanceLrExtData;
        }

    protected:
        void tryIncludeInstanceLayer(const std::unordered_set<std::string>& available, const std::string& layer);

        void tryIncludeInstanceExtension(const std::unordered_set<std::string>& available, const std::string& ext);

    private:
        VkInstance _vkInstance{};
        VkDebugUtilsMessengerEXT _vkDebugMessenger{};
        CGemsVkLayersAndExtensionsData _vkInstanceLrExtData{};
    };

    class CGemsVkPhysicalDevice {
    public:
        ~CGemsVkPhysicalDevice();

        CGemsVkPhysicalDevice(
            const CGemsVkContextBuildData& contextBuildData,
            const CGemsVkInstance& instance,
            const CGemsVkPhysicalDeviceBuildData& physicalDeviceBuildData);

        [[nodiscard]] VkPhysicalDevice vkPhysicalDevice() const {
            return _vkPhysicalDevice;
        }

        [[nodiscard]] const std::vector<VkExtensionProperties>& vkDeviceExtensions() const {
            return _vkDeviceExtensions;
        }

        [[nodiscard]] const VkPhysicalDeviceMemoryProperties& vkMemoryProperties() const {
            return _vkMemoryProperties;
        }

        [[nodiscard]] const VkPhysicalDeviceFeatures& vkPhysicalDeviceFeatures() const {
            return _vkPhysicalDeviceFeatures;
        }

        [[nodiscard]] const VkPhysicalDeviceProperties& vkPhysicalDeviceProperties() const {
            return _vkPhysicalDeviceProperties;
        }

        [[nodiscard]] const VkPhysicalDeviceProperties2& vkPhysicalDeviceProperties2() const {
            return _vkPhysicalDeviceProperties2;
        }

        [[nodiscard]] const std::vector<VkQueueFamilyProperties>& vkQueueFamilyProps() const {
            return _vkQueueFamilyProps;
        }

        [[nodiscard]] const CGemsVkLayersAndExtensionsData& vkDeviceLayersExtensionsData() const {
            return _vkDeviceLrExtData;
        }

    protected:
        void tryIncludeDeviceLayer(const std::unordered_set<std::string>& available, const std::string& layer);

        void tryIncludeDeviceExtension(const std::unordered_set<std::string>& available, const std::string& ext);

    private:
        VkPhysicalDevice _vkPhysicalDevice{};
        std::vector<VkExtensionProperties> _vkDeviceExtensions{};
        VkPhysicalDeviceMemoryProperties _vkMemoryProperties{};
        VkPhysicalDeviceFeatures _vkPhysicalDeviceFeatures{};
        VkPhysicalDeviceProperties _vkPhysicalDeviceProperties{};
        VkPhysicalDeviceProperties2 _vkPhysicalDeviceProperties2{
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2
        };
        std::vector<VkQueueFamilyProperties> _vkQueueFamilyProps{};
        CGemsVkLayersAndExtensionsData _vkDeviceLrExtData{};
    };

    class CGemsVkDevice {
    public:
        CGemsVkDevice(
            const CGemsVkInstance& instance,
            const CGemsVkContextBuildData& contextBuildData,
            const CGemsVkPhysicalDevice& physicalDevice,
            VkSurfaceKHR surface,
            const CGemsVkLogicalDeviceBuildData& logicalDeviceBuildData);

        ~CGemsVkDevice();

        [[nodiscard]] VkDevice vkDevice() const {
            return _vkDevice;
        }

        [[nodiscard]] const CGemsVkQueueFamiliesRegistry& queueFamiliesRegistry() const {
            return _queueFamiliesRegistry;
        }

        [[nodiscard]] bool supportSamplerAnisotropy() const {
            return _supportedSamplerAnisotropy;
        }

        void deviceWaitIdle() const {
            vkDeviceWaitIdle(this->_vkDevice);
        }

        [[nodiscard]] const memalloc::CGemsVmaMemoryAllocator& vkMemoryAllocator() const {
            return *_vkMemoryAllocator;
        }

    private:
        VkDevice _vkDevice{};
        CGemsVkQueueFamiliesRegistry _queueFamiliesRegistry{};
        bool _supportedSamplerAnisotropy{false};
        std::unique_ptr<memalloc::CGemsVmaMemoryAllocator> _vkMemoryAllocator;
    };

    class CGemsVkContext {
    public:
        CGemsVkContext(
            const window::CGemsGlfwWindow& window,
            const CGemsVkContextBuildData& contextBuildData,
            const CGemsVkInstanceBuildData& instanceBuildData,
            const CGemsVkPhysicalDeviceBuildData& physicalDeviceBuildData,
            const CGemsVkLogicalDeviceBuildData& logicalDeviceBuildData);

        ~CGemsVkContext() = default;

        CLASS_NO_COPY(CGemsVkContext)

        void resize();

        [[nodiscard]] const window::CGemsGlfwWindow& glfwWindow() const {
            return _glfwWindow;
        }

        [[nodiscard]] const CGemsVkInstance& instance() const {
            return _instance;
        }

        [[nodiscard]] const CGemsVkPhysicalDevice& physicalDevice() const {
            return _physicalDevice;
        }

        [[nodiscard]] const CGemsVkSurface& surface() const {
            return *_surface;
        }

        [[nodiscard]] const CGemsVkSwapChain& swapChain() const {
            return *_swapChain;
        }

        [[nodiscard]] const CGemsVkDevice& device() const {
            return _device;
        }

        [[nodiscard]] const CGemsVkPipelineCache& pipelineCache() const {
            return _pipelineCache;
        }

    private:
        const window::CGemsGlfwWindow& _glfwWindow;
        CGemsVkInstance _instance;
        CGemsVkPhysicalDevice _physicalDevice;
        std::unique_ptr<CGemsVkSurface> _surface{};
        CGemsVkDevice _device;
        std::unique_ptr<CGemsVkSwapChain> _swapChain;
        CGemsVkPipelineCache _pipelineCache;
    };

    inline std::string EXT_VK_KHR_portability_enumeration() {
        return "VK_KHR_portability_enumeration";
    }

    inline std::string EXT_VK_EXT_DEBUG_UTILS_EXTENSION_NAME() {
        return VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
    }

    inline std::string EXT_VK_EXT_DEBUG_REPORT_EXTENSION_NAME() {
        return VK_EXT_DEBUG_REPORT_EXTENSION_NAME;
    }

    inline std::string EXT_VK_KHR_SWAPCHAIN_EXTENSION_NAME() {
        return VK_KHR_SWAPCHAIN_EXTENSION_NAME;
    }

    inline std::string LR_VK_LAYER_KHRONOS_validation() {
        return "VK_LAYER_KHRONOS_validation";
    }

    inline std::string EXT_VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME() {
        return "VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME";
    }

    extern std::unique_ptr<CGemsVkContext> VulkanContext;

    std::unordered_set<std::string> availableInstanceExtensions();

    std::unordered_set<std::string> availableInstanceLayers();

    std::unordered_set<std::string> availableDeviceExtensions(const VkPhysicalDevice& device);

    std::unordered_set<std::string> availableDeviceLayers(const VkPhysicalDevice& device);

    std::unordered_set<std::string> getGLFWExtensions();

    uint32_t findVulkanQueueFamily(QueueFamilyBitMask bitmask, const CGemsVkPhysicalDevice& device, VkSurfaceKHR surface);

    void createRenderCore(const window::CGemsGlfwWindow& window);

    void tickRender(double deltaTime);

    void cleanRenderCore();

    namespace util {
        [[nodiscard]] uint32_t getMemoryTypeIndexFromProperties(const VkPhysicalDeviceMemoryProperties& memoryProperties, uint32_t typeBits, const uint32_t& reqMask);

        [[nodiscard]] uint32_t findQueueFamilyIndex(const CGemsVkContext& context, QueueFamilyBitMask bitMask);

        inline void vkCheck(const VkResult vkResult, std::string_view errMsg) {
            if (vkResult != VK_SUCCESS) {
                throw exc::CGemsException{fmt::format("{} (VkResult: {})", errMsg, string_VkResult(vkResult))};
            }
        }

        inline void vkCheck(const VkResult vkResult) {
            vkCheck(vkResult, "Unknown");
        }
    }
}
