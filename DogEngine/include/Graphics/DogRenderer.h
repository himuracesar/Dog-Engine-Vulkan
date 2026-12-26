#pragma once
#ifndef DOG_RENDERER_H
#define DOG_RENDERER_H

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "Graphics/Vulkan/DogVulkanContext.h"

struct SDL_Window;

namespace Dog
{
    constexpr uint32_t kFramesInFlight = 2;

    // Lo que la escena recibe en cada frame: ya viene listo para grabar comandos.
    struct FrameContext
    {
        VkCommandBuffer cmd = VK_NULL_HANDLE;   // en estado "recording"
        uint32_t        frameIndex = 0;         // 0 .. kFramesInFlight-1 (para recursos por frame)
        uint32_t        imageIndex = 0;         // imagen del swapchain adquirida
        VkImage         targetImage = VK_NULL_HANDLE;
        VkImageView     targetView = VK_NULL_HANDLE;
        VkExtent2D      extent{};
    };
}

// Dueño del DogVulkanContext y del ciclo de frames (acquire / submit / present).
class DogRenderer
{
public:
    DogRenderer() = default;
    ~DogRenderer() { Shutdown(); }

    DogRenderer(const DogRenderer&) = delete;
    DogRenderer& operator=(const DogRenderer&) = delete;

    bool Init(SDL_Window* window, bool enableValidation);
    void Shutdown();

    // Devuelve false si este frame debe saltarse (ventana minimizada, swapchain recreado...).
    bool DOG_API BeginFrame(Dog::FrameContext& outFrame);
    void DOG_API EndFrame(const Dog::FrameContext& frame);

    // Helpers de dynamic rendering sobre la imagen del swapchain (limpia el color).
    void DOG_API BeginRendering(const Dog::FrameContext& frame,
        const VkClearColorValue& clear = { { 0.02f, 0.02f, 0.05f, 1.0f } });
    void DOG_API EndRendering(const Dog::FrameContext& frame);

    // Llamar desde el evento de resize de la ventana.
    void RequestResize() { m_resizeRequested = true; }

    // Acceso avanzado (nivel 2): device, allocator, colas.
    const DogVulkanContext& Vulkan() const { return m_vulkan; }
    VkFormat ColorFormat() const { return m_vulkan.SwapchainFormat(); }

    const std::string& LastError() const { return m_lastError; }

private:
    struct FrameData
    {
        VkCommandPool   pool = VK_NULL_HANDLE;
        VkCommandBuffer cmd = VK_NULL_HANDLE;
        VkSemaphore     imageAvailable = VK_NULL_HANDLE;
        VkFence         fence = VK_NULL_HANDLE;
    };

    bool CreateFrameData();
    void DestroyFrameData();
    bool CreateRenderFinishedSemaphores();
    void DestroyRenderFinishedSemaphores();
    bool ResizeSwapchain(uint32_t width, uint32_t height);

    void TransitionImage(VkCommandBuffer cmd, VkImage image,
        VkImageLayout oldLayout, VkImageLayout newLayout,
        VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess,
        VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess);

    bool Fail(const char* what, VkResult result);

    SDL_Window* m_window = nullptr;
    DogVulkanContext m_vulkan;

    std::array<FrameData, Dog::kFramesInFlight> m_frames{};
    // Un semáforo "render finished" por imagen del swapchain (no por frame).
    std::vector<VkSemaphore> m_renderFinished;

    uint32_t m_frameIndex = 0;
    bool     m_resizeRequested = false;

    std::string m_lastError;
};

#endif