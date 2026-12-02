#include "RenderCore.h"

#include <unordered_map>

#include <GLFW/glfw3.h>

#include "ClientCore/Render/Vulkan/MemoryAllocation.h"
#include "ClientCore/Render/Vulkan/Extensions.h"
#include "ClientCore/Render/Vulkan/Swapchain.h"
#include "ClientCore/Render/Scene/RenderLoop.h"
#include "CommonCore/Utility/Logging.h"

namespace cgems::client::render::vk {
    void CGemsVkQueueFamiliesRegistry::registerQueueFamily(const QueueFamilyBitMask bitMask, const uint32_t queueCount, const uint32_t queueFamilyIndex) {
        this->_registeredData.emplace_back(bitMask, queueCount, queueFamilyIndex);
    }

    CGemsVkInstance::CGemsVkInstance(const CGemsVkContextBuildData& contextBuildData, const CGemsVkInstanceBuildData& instanceBuildData) {
        bool USE_PORTABILITY_MODE = false;
        const std::unordered_set<std::string> setOfExtensions = availableInstanceExtensions();
        const std::unordered_set<std::string> setOfLayers = availableInstanceLayers();
        {
            for (const auto& t: instanceBuildData._requiredLayers) {
                this->tryIncludeInstanceLayer(setOfLayers, t);
            }
            for (const auto& t: instanceBuildData._requiredExtensions) {
                this->tryIncludeInstanceExtension(setOfExtensions, t);
            }

            if (contextBuildData._debugMode) {
                this->tryIncludeInstanceLayer(setOfLayers, LR_VK_LAYER_KHRONOS_validation());
                this->tryIncludeInstanceExtension(setOfExtensions, EXT_VK_EXT_DEBUG_UTILS_EXTENSION_NAME());
            }

            for (const auto glfwExtensions = getGLFWExtensions(); const auto& extension: glfwExtensions) {
                this->tryIncludeInstanceExtension(setOfExtensions, extension);
            }

            if constexpr (system::checkOS(system::MAC)) {
                this->tryIncludeInstanceExtension(setOfExtensions, EXT_VK_KHR_portability_enumeration());
                USE_PORTABILITY_MODE = this->_vkInstanceLrExtData.hasVkInstanceRequiredExtension(EXT_VK_KHR_portability_enumeration());
            }
        }

        {
            std::vector<const char *> enabledLayerNames{};
            std::vector<const char *> enabledExtNames{};

            enabledLayerNames.reserve(this->_vkInstanceLrExtData._enabledLayers.size());
            for (const auto& layer: this->_vkInstanceLrExtData._enabledLayers) {
                enabledLayerNames.emplace_back(layer.c_str());
            }

            enabledExtNames.reserve(this->_vkInstanceLrExtData._enabledExtensions.size());
            for (const auto& layer: this->_vkInstanceLrExtData._enabledExtensions) {
                enabledExtNames.emplace_back(layer.c_str());
            }

            VkApplicationInfo appInfo{};
            VkInstanceCreateInfo instanceCreateInfo{};
            appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
            appInfo.pApplicationName = "CGems";
            appInfo.apiVersion = CGEMS_VK_API_VER;
            appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
            instanceCreateInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
            instanceCreateInfo.pApplicationInfo = &appInfo;
            if (USE_PORTABILITY_MODE) {
                instanceCreateInfo.flags = VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
            }
            instanceCreateInfo.enabledExtensionCount = static_cast<uint32_t>(this->_vkInstanceLrExtData._enabledExtensions.size());
            instanceCreateInfo.enabledLayerCount = static_cast<uint32_t>(enabledLayerNames.size());
            instanceCreateInfo.ppEnabledLayerNames = enabledLayerNames.data();
            instanceCreateInfo.ppEnabledExtensionNames = enabledExtNames.data();
            VkDebugUtilsMessengerCreateInfoEXT vk_debug_utils_messenger_create_info_ext{};
            if (contextBuildData._debugMode && this->_vkInstanceLrExtData.hasVkInstanceRequiredExtension(EXT_VK_EXT_DEBUG_UTILS_EXTENSION_NAME())) {
                vk_debug_utils_messenger_create_info_ext = ext::createDebugMessengerCreateInfo();
                instanceCreateInfo.pNext = &vk_debug_utils_messenger_create_info_ext;
            }
            vk::util::vkCheck(vkCreateInstance(&instanceCreateInfo, nullptr, &this->_vkInstance));
            log::info("Created Vulkan instance");

            if (contextBuildData._debugMode && this->_vkInstanceLrExtData.hasVkInstanceRequiredExtension(EXT_VK_EXT_DEBUG_UTILS_EXTENSION_NAME())) {
                const auto func = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(this->_vkInstance, "vkCreateDebugUtilsMessengerEXT"));
                if (func == nullptr) {
                    throw exc::CGemsException{"Failed to load vkCreateDebugUtilsMessengerEXT"};
                }
                vk::util::vkCheck(func(this->_vkInstance, &vk_debug_utils_messenger_create_info_ext, nullptr, &this->_vkDebugMessenger));
                log::debug("Created Vulkan debug messenger");
            }
        }
    }

    CGemsVkInstance::~CGemsVkInstance() {
        if (this->_vkDebugMessenger != VK_NULL_HANDLE) {
            const auto func = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(this->_vkInstance, "vkDestroyDebugUtilsMessengerEXT"));
            if (func == nullptr) {
                log::error("Failed to load vkDestroyDebugUtilsMessengerEXT");
            } else {
                func(this->_vkInstance, this->_vkDebugMessenger, nullptr);
            }
            log::debug("Destroyed Vulkan debug messenger");
            this->_vkDebugMessenger = VK_NULL_HANDLE;
        }
        if (this->_vkInstance != VK_NULL_HANDLE) {
            vkDestroyInstance(this->_vkInstance, nullptr);
            this->_vkInstance = VK_NULL_HANDLE;
            log::info("Destroyed Vulkan instance");
        }
    }

    void CGemsVkInstance::tryIncludeInstanceLayer(const std::unordered_set<std::string>& available, const std::string& layer) {
        if (available.contains(layer)) {
            this->_vkInstanceLrExtData._enabledLayers.insert(layer);
            log::info("Enabled instance layer '{}'", layer);
        } else {
            log::error("Instance layer '{}' is not available", layer);
        }
    }

    void CGemsVkInstance::tryIncludeInstanceExtension(const std::unordered_set<std::string>& available, const std::string& ext) {
        if (available.contains(ext)) {
            this->_vkInstanceLrExtData._enabledExtensions.insert(ext);
            log::info("Enabled instance extension '{}'", ext);
        } else {
            log::error("Instance extension '{}' is not available", ext);
        }
    }

    CGemsVkPhysicalDevice::~CGemsVkPhysicalDevice() {
    }

    CGemsVkPhysicalDevice::CGemsVkPhysicalDevice(
        const CGemsVkContextBuildData& contextBuildData,
        const CGemsVkInstance& instance,
        const CGemsVkPhysicalDeviceBuildData& physicalDeviceBuildData) {
        uint32_t physicalDeviceCount = 0;
        vk::util::vkCheck(vkEnumeratePhysicalDevices(instance.vkInstance(), &physicalDeviceCount, nullptr), "Failed to get physical devices");
        if (physicalDeviceCount > 0) {
            std::vector<VkPhysicalDevice> priorityVectorToChooseDevice{};
            std::vector<VkPhysicalDevice> physicalDevices{};
            physicalDevices.resize(physicalDeviceCount);
            vk::util::vkCheck(vkEnumeratePhysicalDevices(instance.vkInstance(), &physicalDeviceCount, physicalDevices.data()), "Failed to get physical devices");
            {
                std::unordered_set<std::string> availableLayers{};
                std::unordered_set<std::string> availableExtensions{};

                for (const auto& physicalDevice: physicalDevices) {
                    bool success = true;
                    VkPhysicalDeviceProperties physicalDeviceProperties{};
                    vkGetPhysicalDeviceProperties(physicalDevice, &physicalDeviceProperties);

                    availableLayers = availableDeviceLayers(physicalDevice);
                    availableExtensions = availableDeviceExtensions(physicalDevice);

                    for (const auto& layer: physicalDeviceBuildData._requiredLayers) {
                        if (!availableLayers.contains(layer)) {
                            log::debug("Skipping device '{}': layer '{}' is not supported", physicalDeviceProperties.deviceName, layer);
                            success = false;
                        }
                    }

                    for (const auto& extension: physicalDeviceBuildData._requiredExtensions) {
                        if (!availableExtensions.contains(extension)) {
                            log::debug("Skipping device '{}': extension '{}' is not supported", physicalDeviceProperties.deviceName, extension);
                            success = false;
                        }
                    }

                    if (!success) {
                        continue;
                    }

                    {
                        uint32_t queueFamilyCount = 0;
                        vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, nullptr);

                        if (queueFamilyCount == 0) {
                            log::debug("Skipping device '{}': required queue families are not supported", physicalDeviceProperties.deviceName);
                            continue;
                        }

                        success = false;
                        std::vector<VkQueueFamilyProperties> family_properties(queueFamilyCount);
                        vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, family_properties.data());
                        for (const auto& t: family_properties) {
                            if ((t.queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0) {
                                success = true;
                            }
                        }
                    }

                    if (!success) {
                        continue;
                    }

                    if (physicalDeviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
                        priorityVectorToChooseDevice.insert(priorityVectorToChooseDevice.begin(), physicalDevice);
                    }
                }

                if (!priorityVectorToChooseDevice.empty()) {
                    this->_vkPhysicalDevice = priorityVectorToChooseDevice[0];
                    {
                        uint32_t queueFamilyCount = 0;
                        vkGetPhysicalDeviceQueueFamilyProperties(this->_vkPhysicalDevice, &queueFamilyCount, nullptr);
                        this->_vkQueueFamilyProps.resize(queueFamilyCount);
                        vkGetPhysicalDeviceQueueFamilyProperties(this->_vkPhysicalDevice, &queueFamilyCount, this->_vkQueueFamilyProps.data());

                        vkGetPhysicalDeviceProperties(this->_vkPhysicalDevice, &this->_vkPhysicalDeviceProperties);
                        vkGetPhysicalDeviceProperties2(this->_vkPhysicalDevice, &this->_vkPhysicalDeviceProperties2);

                        uint32_t count = 0;
                        vk::util::vkCheck(vkEnumerateDeviceExtensionProperties(this->_vkPhysicalDevice, nullptr, &count, nullptr), "Failed to get device ext");
                        this->_vkDeviceExtensions.resize(count);
                        vk::util::vkCheck(vkEnumerateDeviceExtensionProperties(this->_vkPhysicalDevice, nullptr, &count, this->_vkDeviceExtensions.data()), "Failed to get device ext");

                        vkGetPhysicalDeviceMemoryProperties(this->_vkPhysicalDevice, &this->_vkMemoryProperties);
                        vkGetPhysicalDeviceFeatures(this->_vkPhysicalDevice, &this->_vkPhysicalDeviceFeatures);

                        vkGetPhysicalDeviceQueueFamilyProperties(this->_vkPhysicalDevice, &count, nullptr);
                        this->_vkDeviceExtensions.resize(count);
                        vkGetPhysicalDeviceQueueFamilyProperties(this->_vkPhysicalDevice, &count, this->_vkQueueFamilyProps.data());

                        log::info("Selected physical device '{}', type {}", this->_vkPhysicalDeviceProperties.deviceName, static_cast<int>(this->_vkPhysicalDeviceProperties.deviceType));
                    }

                    for (const auto& t: physicalDeviceBuildData._requiredLayers) {
                        this->tryIncludeDeviceLayer(availableLayers, t);
                    }

                    for (const auto& t: physicalDeviceBuildData._requiredExtensions) {
                        this->tryIncludeDeviceExtension(availableExtensions, t);
                    }

                    if constexpr (system::checkOS(system::MAC)) {
                        this->tryIncludeDeviceExtension(availableExtensions, EXT_VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME());
                    }
                } else {
                    throw exc::CGemsException{"Failed to find a suitable physical device"};
                }
            }
        } else {
            throw exc::CGemsException("No suitable Vulkan physical device found");
        }
    }

    void CGemsVkPhysicalDevice::tryIncludeDeviceLayer(const std::unordered_set<std::string>& available, const std::string& layer) {
        if (available.contains(layer)) {
            this->_vkDeviceLrExtData._enabledLayers.insert(layer);
            log::info("Enabled device layer '{}'", layer);
        } else {
            log::error("Device layer '{}' is not available", layer);
        }
    }

    void CGemsVkPhysicalDevice::tryIncludeDeviceExtension(const std::unordered_set<std::string>& available, const std::string& ext) {
        if (available.contains(ext)) {
            this->_vkDeviceLrExtData._enabledExtensions.insert(ext);
            log::info("Enabled device extension '{}'", ext);
        } else {
            log::error("Device extension '{}' is not available", ext);
        }
    }

    CGemsVkDevice::CGemsVkDevice(
        const CGemsVkInstance& instance,
        const CGemsVkContextBuildData& contextBuildData,
        const CGemsVkPhysicalDevice& physicalDevice,
        VkSurfaceKHR surface,
        const CGemsVkLogicalDeviceBuildData& logicalDeviceBuildData) {
        std::unordered_map<uint32_t, CGemsQueueFamilyCreationRequest> queueFamilies{};
        std::vector<VkDeviceQueueCreateInfo> queueCreateInfos{};
        for (const auto& t: logicalDeviceBuildData._queueFamilyCreationRequests) {
            const uint32_t queueFamilyIndex = findVulkanQueueFamily(t._bitMask, physicalDevice, surface);
            if (queueFamilyIndex == UINT32_MAX) {
                throw exc::CGemsException("Graphics queue family not found (queue flags: {})", t._bitMask);
            }
            queueFamilies.emplace(queueFamilyIndex, t);
            this->_queueFamiliesRegistry.registerQueueFamily(t._bitMask, t._queueCount, queueFamilyIndex);
        }
        queueCreateInfos.reserve(queueFamilies.size());
        for (const auto& [fst, snd]: queueFamilies) {
            const VkDeviceQueueCreateInfo queueCreateInfo{
                .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
                .queueFamilyIndex = fst,
                .queueCount = snd._queueCount,
                .pQueuePriorities = snd._priorities.data(),
            };
            queueCreateInfos.emplace_back(queueCreateInfo);
        }

        VkDeviceCreateInfo vkDeviceCreateInfo{.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        vkDeviceCreateInfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size());
        vkDeviceCreateInfo.pQueueCreateInfos = queueCreateInfos.data();

        VkPhysicalDeviceVulkan12Features features12{
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
            .scalarBlockLayout = VK_TRUE,
            .bufferDeviceAddress = VK_TRUE
        };
        VkPhysicalDeviceVulkan13Features features13{
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
            .pNext = &features12,
            .synchronization2 = VK_TRUE,
            .dynamicRendering = VK_TRUE
        };
        VkPhysicalDeviceFeatures2 features2{
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
            .pNext = &features13
        };

        features2.features.shaderInt64 = VK_TRUE;

        if (physicalDevice.vkPhysicalDeviceFeatures().samplerAnisotropy) {
            this->_supportedSamplerAnisotropy = true;
            features2.features.samplerAnisotropy = VK_TRUE;
        }

        vkDeviceCreateInfo.pNext = &features2;
        vkDeviceCreateInfo.pEnabledFeatures = nullptr;
        vkDeviceCreateInfo.enabledExtensionCount = static_cast<uint32_t>(physicalDevice.vkDeviceLayersExtensionsData()._enabledExtensions.size());
        vkDeviceCreateInfo.enabledLayerCount = static_cast<uint32_t>(physicalDevice.vkDeviceLayersExtensionsData()._enabledLayers.size());

        std::vector<const char *> enabledLayerNames{};
        std::vector<const char *> enabledExtNames{};

        for (const auto& layer: physicalDevice.vkDeviceLayersExtensionsData()._enabledLayers) {
            enabledLayerNames.emplace_back(layer.c_str());
        }
        for (const auto& layer: physicalDevice.vkDeviceLayersExtensionsData()._enabledExtensions) {
            enabledExtNames.emplace_back(layer.c_str());
        }

        vkDeviceCreateInfo.ppEnabledExtensionNames = enabledExtNames.data();
        vkDeviceCreateInfo.ppEnabledLayerNames = enabledLayerNames.data();

        util::vkCheck(vkCreateDevice(physicalDevice.vkPhysicalDevice(), &vkDeviceCreateInfo, nullptr, &this->_vkDevice));

        for (const auto& t: this->_queueFamiliesRegistry.registeredData()) {
            log::info("Available queue family {}: {} queue(s), flags {}", t._queueFamilyIndex, t._queueCount, t._bitMask);
        }
        log::info("Created Vulkan device");

        {
            this->_vkMemoryAllocator = std::make_unique<memalloc::CGemsVmaMemoryAllocator>(instance.vkInstance(), this->_vkDevice, physicalDevice.vkPhysicalDevice());
        }
    }

    CGemsVkDevice::~CGemsVkDevice() {
        if (this->_vkDevice != VK_NULL_HANDLE) {
            this->deviceWaitIdle();
            this->_vkMemoryAllocator.reset();
            vkDestroyDevice(this->_vkDevice, nullptr);
            this->_vkDevice = VK_NULL_HANDLE;
            log::info("Destroyed Vulkan device");
        }
    }


    CGemsVkContext::CGemsVkContext(
        const window::CGemsGlfwWindow& window,
        const CGemsVkContextBuildData& contextBuildData,
        const CGemsVkInstanceBuildData& instanceBuildData,
        const CGemsVkPhysicalDeviceBuildData& physicalDeviceBuildData,
        const CGemsVkLogicalDeviceBuildData& logicalDeviceBuildData) : _glfwWindow{window},
                                                                       _instance{contextBuildData, instanceBuildData},
                                                                       _physicalDevice(contextBuildData, this->_instance, physicalDeviceBuildData),
                                                                       _surface{std::make_unique<CGemsVkSurface>(*this)},
                                                                       _device{this->_instance, contextBuildData, this->_physicalDevice, this->_surface->vkSurface(), logicalDeviceBuildData},
                                                                       _swapChain{
                                                                           std::make_unique<CGemsVkSwapChain>(*this, this->_surface->vkSurface(), this->_surface->vkSurfaceCapabilities(), this->_surface->vkFormat(), this->_surface->vkColorSpace())
                                                                       },
                                                                       _pipelineCache{*this} {
    }

    void CGemsVkContext::resize() {
        {
            this->_swapChain.reset();
            this->_surface.reset();
        }
        {
            this->_surface = std::make_unique<CGemsVkSurface>(*this);
            this->_swapChain = std::make_unique<CGemsVkSwapChain>(*this, this->_surface->vkSurface(), this->_surface->vkSurfaceCapabilities(), this->_surface->vkFormat(), this->_surface->vkColorSpace());
        }
    }

    std::unique_ptr<CGemsVkContext> VulkanContext;

    std::unordered_set<std::string> availableInstanceExtensions() {
        std::unordered_set<std::string> set{};
        uint32_t extensionsCount = 0;
        std::vector<VkExtensionProperties> extensionProperties{};
        vk::util::vkCheck(vkEnumerateInstanceExtensionProperties(nullptr, &extensionsCount, nullptr), "Failed to get instance ext");
        if (extensionsCount == 0) {
            log::error("No Vulkan instance extensions available");
            return set;
        }
        log::debug("Found {} instance extensions", extensionsCount);
        extensionProperties.resize(extensionsCount);
        vk::util::vkCheck(vkEnumerateInstanceExtensionProperties(nullptr, &extensionsCount, extensionProperties.data()), "Failed to get instance ext");
        for (uint32_t i = 0; i < extensionsCount; i++) {
            const VkExtensionProperties& prop = extensionProperties[i];
            log::trace("Instance extension '{}'", prop.extensionName);
            set.emplace(prop.extensionName);
        }
        return set;
    }

    std::unordered_set<std::string> availableInstanceLayers() {
        std::unordered_set<std::string> set{};
        uint32_t layerCount = 0;
        std::vector<VkLayerProperties> layerProperties{};
        vk::util::vkCheck(vkEnumerateInstanceLayerProperties(&layerCount, nullptr), "Failed to enumerate Vulkan instance layers");
        if (layerCount == 0) {
            log::warn("No Vulkan instance layers available");
            return set;
        }
        log::debug("Found {} Vulkan instance layers", layerCount);
        layerProperties.resize(layerCount);
        vk::util::vkCheck(vkEnumerateInstanceLayerProperties(&layerCount, layerProperties.data()), "Failed to enumerate Vulkan instance layers");
        for (uint32_t i = 0; i < layerCount; i++) {
            const VkLayerProperties& prop = layerProperties[i];
            log::trace("Vulkan instance layer: '{}'", prop.layerName);
            set.emplace(prop.layerName);
        }
        return set;
    }

    std::unordered_set<std::string> availableDeviceExtensions(const VkPhysicalDevice& device) {
        std::unordered_set<std::string> set{};
        uint32_t extensionsCount = 0;
        std::vector<VkExtensionProperties> extensionProperties{};
        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(device, &properties);
        util::vkCheck(vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionsCount, nullptr), fmt::format("Failed to get device extensions for '{}'", properties.deviceName));
        if (extensionsCount == 0) {
            log::error("No Vulkan device extensions available for '{}'", properties.deviceName);
            return set;
        }
        log::debug("Found {} device extensions for '{}'", extensionsCount, properties.deviceName);
        extensionProperties.resize(extensionsCount);
        util::vkCheck(vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionsCount, extensionProperties.data()), fmt::format("Failed to get device extensions for '{}'", properties.deviceName));
        for (uint32_t i = 0; i < extensionsCount; i++) {
            const VkExtensionProperties& prop = extensionProperties[i];
            set.emplace(prop.extensionName);
        }
        return set;
    }

    std::unordered_set<std::string> availableDeviceLayers(const VkPhysicalDevice& device) {
        std::unordered_set<std::string> set{};
        uint32_t layerCount = 0;
        std::vector<VkLayerProperties> layerProperties{};
        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(device, &properties);
        util::vkCheck(vkEnumerateDeviceLayerProperties(device, &layerCount, nullptr), fmt::format("Failed to get device layers for '{}'", properties.deviceName));
        if (layerCount == 0) {
            log::error("No Vulkan device layers available for '{}'", properties.deviceName);
            return set;
        }
        log::debug("Found {} device layers for '{}'", layerCount, properties.deviceName);
        layerProperties.resize(layerCount);
        util::vkCheck(vkEnumerateDeviceLayerProperties(device, &layerCount, layerProperties.data()), fmt::format("Failed to get device layers for '{}'", properties.deviceName));
        for (uint32_t i = 0; i < layerCount; i++) {
            const VkLayerProperties& prop = layerProperties[i];
            set.emplace(prop.layerName);
        }
        return set;
    }

    std::unordered_set<std::string> getGLFWExtensions() {
        std::unordered_set<std::string> set{};
        uint32_t countGlfwExtensions = 0;
        const char** extensions = glfwGetRequiredInstanceExtensions(&countGlfwExtensions);
        if (extensions == nullptr) {
            log::error("Failed to get required GLFW Vulkan extensions");
            return {};
        }
        for (uint32_t i = 0; i < countGlfwExtensions; i++) {
            set.emplace(extensions[i]);
        }
        return set;
    }

    uint32_t findVulkanQueueFamily(QueueFamilyBitMask bitmask, const CGemsVkPhysicalDevice& device, const VkSurfaceKHR surface) {
        const bool checkPresentation = bitmask & CGemsVkQueueFamilyBitMasks::PRESENT;
        bitmask &= ~CGemsVkQueueFamilyBitMasks::PRESENT;
        for (uint32_t i = 0; i < device.vkQueueFamilyProps().size(); ++i) {
            const auto& queueFamily = device.vkQueueFamilyProps()[i];
            if (checkPresentation) {
                VkBool32 flag{};
                vkGetPhysicalDeviceSurfaceSupportKHR(device.vkPhysicalDevice(), i, surface, &flag);
                if (!flag) {
                    continue;
                }
            }
            VkQueueFlags requiredQueueFlags = 0;
            if (bitmask & CGemsVkQueueFamilyBitMasks::GRAPHICS) {
                requiredQueueFlags |= VK_QUEUE_GRAPHICS_BIT;
            }
            if (bitmask & CGemsVkQueueFamilyBitMasks::COMPUTE) {
                requiredQueueFlags |= VK_QUEUE_COMPUTE_BIT;
            }
            if (bitmask & CGemsVkQueueFamilyBitMasks::TRANSFER) {
                requiredQueueFlags |= VK_QUEUE_TRANSFER_BIT;
            }
            if ((queueFamily.queueFlags & requiredQueueFlags) == requiredQueueFlags) {
                return i;
            }
        }
        return UINT32_MAX;
    }

    void createRenderCore(const window::CGemsGlfwWindow& window) {
        constexpr CGemsVkContextBuildData contextBuildData{
            system::debug_mode
        };

        constexpr CGemsVkInstanceBuildData instanceBuildData{
            {},
            {}
        };

        const CGemsVkPhysicalDeviceBuildData physicalDeviceBuildData{
            {},
            {EXT_VK_KHR_SWAPCHAIN_EXTENSION_NAME()}
        };

        const CGemsVkLogicalDeviceBuildData logicalDeviceBuildData{
            std::vector<CGemsQueueFamilyCreationRequest>{
                {
                    ._bitMask = CGemsVkQueueFamilyBitMasks::GRAPHICS,
                    ._queueCount = 1,
                    ._priorities = {1.0f}
                },
                {
                    ._bitMask = CGemsVkQueueFamilyBitMasks::PRESENT,
                    ._queueCount = 1,
                    ._priorities = {1.0f}
                },
                {
                    ._bitMask = CGemsVkQueueFamilyBitMasks::TRANSFER,
                    ._queueCount = 1,
                    ._priorities = {1.0f}
                },
            }
        };

        VulkanContext = std::make_unique<CGemsVkContext>(
            window,
            contextBuildData,
            instanceBuildData,
            physicalDeviceBuildData,
            logicalDeviceBuildData
        );
        loop::createRendering(*VulkanContext);
    }

    void tickRender(const double deltaTime) {
        loop::runRendering(deltaTime);
    }

    void cleanRenderCore() {
        VulkanContext->device().deviceWaitIdle();
        {
            loop::destroyRendering();
        }
        VulkanContext.reset();
    }

    uint32_t util::getMemoryTypeIndexFromProperties(const VkPhysicalDeviceMemoryProperties& memoryProperties, uint32_t typeBits, const uint32_t& reqMask) {
        const VkMemoryType* vkMemoryTypes = memoryProperties.memoryTypes;
        uint32_t result = UINT32_MAX;
        for (uint32_t i = 0; i < VK_MAX_MEMORY_TYPES; i++) {
            if ((typeBits & 1) && (vkMemoryTypes[i].propertyFlags & reqMask) == reqMask) {
                result = i;
                break;
            }
            typeBits >>= 1;
        }
        if (result == UINT32_MAX) {
            throw exc::CGemsException("Failed to find suitable Vulkan memory type");
        }
        return result;
    }

    uint32_t util::findQueueFamilyIndex(const CGemsVkContext& context, QueueFamilyBitMask bitMask) {
        for (const auto& queue: context.device().queueFamiliesRegistry().registeredData()) {
            if (queue._bitMask & bitMask) {
                return queue._queueFamilyIndex;
            }
        }
        return UINT32_MAX;
    }
}
