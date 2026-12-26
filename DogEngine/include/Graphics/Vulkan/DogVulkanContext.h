#pragma once

#ifndef DOG_VULKAN_CONTEXT_H
#define DOG_VULKAN_CONTEXT_H

#include <cstdint>
#include <string>
#include <vector>

#include <vulkan/vulkan.h>
#include <Graphics/Vulkan/VkBootstrap.h>
#include <vma/vk_mem_alloc.h>

struct SDL_Window;
// Inicializa Vulkan 1.3+ (instancia, GPU, device, VMA y swapchain).
// Los handles son Vk* normales: el resto del renderer no depende de vk-bootstrap.
class DogVulkanContext
{
public:
    DogVulkanContext() = default;
    ~DogVulkanContext() { Shutdown(); }

    DogVulkanContext(const DogVulkanContext&) = delete;
    DogVulkanContext& operator=(const DogVulkanContext&) = delete;

    // La ventana debe haberse creado con SDL_WINDOW_VULKAN.
    bool Init(SDL_Window* window, bool enableValidation);
    void Shutdown();

    // Llamar cuando el tamaño de la ventana cambie o present/acquire devuelvan OUT_OF_DATE.
    bool RecreateSwapchain(uint32_t width, uint32_t height);

    VkInstance       Instance()        const { return m_instance; }
    VkPhysicalDevice PhysicalDevice()  const { return m_physicalDevice; }
    VkDevice         Device()          const { return m_device; }
    VkSurfaceKHR     Surface()         const { return m_surface; }
    VmaAllocator     Allocator()       const { return m_allocator; }

    VkQueue          GraphicsQueue()   const { return m_graphicsQueue; }
    uint32_t         GraphicsFamily()  const { return m_graphicsFamily; }
    VkQueue          PresentQueue()    const { return m_presentQueue; }
    uint32_t         PresentFamily()   const { return m_presentFamily; }

    VkSwapchainKHR   Swapchain()       const { return m_swapchain.swapchain; }
    VkFormat         SwapchainFormat() const { return m_swapchain.image_format; }
    VkExtent2D       SwapchainExtent() const { return m_swapchain.extent; }
    const std::vector<VkImage>& SwapchainImages()     const { return m_swapchainImages; }
    const std::vector<VkImageView>& SwapchainImageViews() const { return m_swapchainImageViews; }

    const std::string& LastError() const { return m_lastError; }

private:
    bool CreateSwapchain(uint32_t width, uint32_t height);
    void DestroySwapchainViews();

    vkb::Instance       m_vkbInstance{};
    vkb::PhysicalDevice m_vkbPhysicalDevice{};
    vkb::Device         m_vkbDevice{};
    vkb::Swapchain      m_swapchain{};

    VkInstance       m_instance = VK_NULL_HANDLE;
    VkSurfaceKHR     m_surface = VK_NULL_HANDLE;
    VkPhysicalDevice m_physicalDevice = VK_NULL_HANDLE;
    VkDevice         m_device = VK_NULL_HANDLE;
    VmaAllocator     m_allocator = VK_NULL_HANDLE;

    VkQueue  m_graphicsQueue = VK_NULL_HANDLE;
    VkQueue  m_presentQueue = VK_NULL_HANDLE;
    uint32_t m_graphicsFamily = 0;
    uint32_t m_presentFamily = 0;

    std::vector<VkImage>     m_swapchainImages;
    std::vector<VkImageView> m_swapchainImageViews;

    std::string m_lastError;
};

#endif
