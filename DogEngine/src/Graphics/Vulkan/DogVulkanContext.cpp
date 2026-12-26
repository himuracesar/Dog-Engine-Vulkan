#include <Core/DogEnginePCH.h>

#include "Graphics/Vulkan/DogVulkanContext.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

// Implementación de VMA: definir en UN solo .cpp.
#define VMA_IMPLEMENTATION
#include <vma/vk_mem_alloc.h>

bool DogVulkanContext::Init(SDL_Window* window, bool enableValidation)
{
    // --- Instancia ---------------------------------------------------------
    uint32_t sdlExtCount = 0;
    const char* const* sdlExts = SDL_Vulkan_GetInstanceExtensions(&sdlExtCount);
    if (!sdlExts)
    {
        m_lastError = std::string("SDL_Vulkan_GetInstanceExtensions: ") + SDL_GetError();
        return false;
    }

    vkb::InstanceBuilder instanceBuilder;
    instanceBuilder.set_app_name("Dog Engine App")
        .set_engine_name("DogEngine")
        .require_api_version(1, 3, 0)
        .enable_extensions(sdlExtCount, sdlExts);

    if (enableValidation)
    {
        instanceBuilder.request_validation_layers(true)
            .use_default_debug_messenger();
    }

    auto instanceRet = instanceBuilder.build();
    if (!instanceRet)
    {
        m_lastError = "Instance: " + instanceRet.error().message();
        return false;
    }
    m_vkbInstance = instanceRet.value();
    m_instance = m_vkbInstance.instance;

    // --- Superficie (SDL3) ------------------------------------------------
    if (!SDL_Vulkan_CreateSurface(window, m_instance, nullptr, &m_surface))
    {
        m_lastError = std::string("SDL_Vulkan_CreateSurface: ") + SDL_GetError();
        return false;
    }

    // --- GPU: features mínimas requeridas ---------------------------------
    VkPhysicalDeviceVulkan13Features features13{};
    features13.dynamicRendering = VK_TRUE;
    features13.synchronization2 = VK_TRUE;

    VkPhysicalDeviceVulkan12Features features12{};
    features12.bufferDeviceAddress = VK_TRUE;
    features12.descriptorIndexing = VK_TRUE;
    features12.timelineSemaphore = VK_TRUE;

    vkb::PhysicalDeviceSelector selector{ m_vkbInstance };
    auto physRet = selector.set_minimum_version(1, 3)
        .set_surface(m_surface)
        .set_required_features_13(features13)
        .set_required_features_12(features12)
        .prefer_gpu_device_type(vkb::PreferredDeviceType::discrete)
        .select();
    if (!physRet)
    {
        m_lastError = "GPU: " + physRet.error().message();
        return false;
    }
    m_vkbPhysicalDevice = physRet.value();
    m_physicalDevice = m_vkbPhysicalDevice.physical_device;

    // --- Device y colas ---------------------------------------------------
    vkb::DeviceBuilder deviceBuilder{ m_vkbPhysicalDevice };
    auto deviceRet = deviceBuilder.build();
    if (!deviceRet)
    {
        m_lastError = "Device: " + deviceRet.error().message();
        return false;
    }
    m_vkbDevice = deviceRet.value();
    m_device = m_vkbDevice.device;

    auto gq = m_vkbDevice.get_queue(vkb::QueueType::graphics);
    auto gqi = m_vkbDevice.get_queue_index(vkb::QueueType::graphics);
    auto pq = m_vkbDevice.get_queue(vkb::QueueType::present);
    auto pqi = m_vkbDevice.get_queue_index(vkb::QueueType::present);
    if (!gq || !gqi || !pq || !pqi)
    {
        m_lastError = "It couldn't get the queues graphics/present";
        return false;
    }
    m_graphicsQueue = gq.value();
    m_graphicsFamily = gqi.value();
    m_presentQueue = pq.value();
    m_presentFamily = pqi.value();

    // --- VMA --------------------------------------------------------------
    VmaAllocatorCreateInfo allocInfo{};
    allocInfo.physicalDevice = m_physicalDevice;
    allocInfo.device = m_device;
    allocInfo.instance = m_instance;
    allocInfo.vulkanApiVersion = VK_API_VERSION_1_3;
    allocInfo.flags = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT;

    if (vmaCreateAllocator(&allocInfo, &m_allocator) != VK_SUCCESS)
    {
        m_lastError = "vmaCreateAllocator failed";
        return false;
    }

    // --- Swapchain --------------------------------------------------------
    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(window, &w, &h);
    return CreateSwapchain(static_cast<uint32_t>(w), static_cast<uint32_t>(h));
}

bool DogVulkanContext::CreateSwapchain(uint32_t width, uint32_t height)
{
    vkb::SwapchainBuilder builder{ m_vkbPhysicalDevice, m_vkbDevice, m_surface };

    vkb::Swapchain oldSwapchain = m_swapchain;

    auto swapRet = builder
        .set_desired_format({ VK_FORMAT_B8G8R8A8_SRGB, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR })
        .set_desired_present_mode(VK_PRESENT_MODE_FIFO_KHR) // vsync, siempre disponible
        .set_desired_extent(width, height)
        .add_image_usage_flags(VK_IMAGE_USAGE_TRANSFER_DST_BIT)
        .set_old_swapchain(oldSwapchain)
        .build();

    if (!swapRet)
    {
        m_lastError = "Swapchain: " + swapRet.error().message();
        return false;
    }

    // El swapchain viejo (si existía) ya se puede destruir.
    if (oldSwapchain.swapchain != VK_NULL_HANDLE)
    {
        vkb::destroy_swapchain(oldSwapchain);
    }

    m_swapchain = swapRet.value();

    auto images = m_swapchain.get_images();
    auto views = m_swapchain.get_image_views();
    if (!images || !views)
    {
        m_lastError = "No se pudieron obtener imágenes/vistas del swapchain";
        return false;
    }
    m_swapchainImages = images.value();
    m_swapchainImageViews = views.value();
    return true;
}

void DogVulkanContext::DestroySwapchainViews()
{
    if (!m_swapchainImageViews.empty())
    {
        m_swapchain.destroy_image_views(m_swapchainImageViews);
        m_swapchainImageViews.clear();
    }
    m_swapchainImages.clear();
}

bool DogVulkanContext::RecreateSwapchain(uint32_t width, uint32_t height)
{
    if (width == 0 || height == 0)
        return false; // ventana minimizada: esperar

    vkDeviceWaitIdle(m_device);
    DestroySwapchainViews();
    return CreateSwapchain(width, height);
}

void DogVulkanContext::Shutdown()
{
    if (m_device != VK_NULL_HANDLE)
        vkDeviceWaitIdle(m_device);

    DestroySwapchainViews();

    if (m_swapchain.swapchain != VK_NULL_HANDLE)
    {
        vkb::destroy_swapchain(m_swapchain);
        m_swapchain = {};
    }

    if (m_allocator != VK_NULL_HANDLE)
    {
        vmaDestroyAllocator(m_allocator);
        m_allocator = VK_NULL_HANDLE;
    }

    if (m_device != VK_NULL_HANDLE)
    {
        vkb::destroy_device(m_vkbDevice);
        m_device = VK_NULL_HANDLE;
    }

    if (m_surface != VK_NULL_HANDLE)
    {
        vkb::destroy_surface(m_vkbInstance, m_surface);
        m_surface = VK_NULL_HANDLE;
    }

    if (m_instance != VK_NULL_HANDLE)
    {
        vkb::destroy_instance(m_vkbInstance);
        m_instance = VK_NULL_HANDLE;{}
    }
}
