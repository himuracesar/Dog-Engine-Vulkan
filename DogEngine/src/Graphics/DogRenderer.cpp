#include <Core/DogEnginePCH.h>

#include "Graphics/DogRenderer.h"

#include <SDL3/SDL.h>

bool DogRenderer::Fail(const char* what, VkResult result)
{
    m_lastError = std::string(what) + " (VkResult " + std::to_string(static_cast<int>(result)) + ")";
    return false;
}

bool DogRenderer::Init(SDL_Window* window, bool enableValidation)
{
    m_window = window;

    if (!m_vulkan.Init(window, enableValidation))
    {
        m_lastError = m_vulkan.LastError();
        return false;
    }
    if (!CreateFrameData())
        return false;
    return CreateRenderFinishedSemaphores();
}

void DogRenderer::Shutdown()
{
    if (m_vulkan.Device() != VK_NULL_HANDLE)
    {
        vkDeviceWaitIdle(m_vulkan.Device());
        DestroyRenderFinishedSemaphores();
        DestroyFrameData();
    }
    m_vulkan.Shutdown();
}

// ------------------------------------------------------------------------
// Objetos de sincronización
// ------------------------------------------------------------------------
bool DogRenderer::CreateFrameData()
{
    VkDevice device = m_vulkan.Device();

    VkCommandPoolCreateInfo poolInfo{ VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
    poolInfo.queueFamilyIndex = m_vulkan.GraphicsFamily();

    VkSemaphoreCreateInfo semInfo{ VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };

    VkFenceCreateInfo fenceInfo{ VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT; // el primer WaitForFences no se bloquea

    for (FrameData& f : m_frames)
    {
        VkResult r = vkCreateCommandPool(device, &poolInfo, nullptr, &f.pool);
        if (r != VK_SUCCESS) return Fail("vkCreateCommandPool", r);

        VkCommandBufferAllocateInfo allocInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
        allocInfo.commandPool = f.pool;
        allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        allocInfo.commandBufferCount = 1;
        r = vkAllocateCommandBuffers(device, &allocInfo, &f.cmd);
        if (r != VK_SUCCESS) return Fail("vkAllocateCommandBuffers", r);

        r = vkCreateSemaphore(device, &semInfo, nullptr, &f.imageAvailable);
        if (r != VK_SUCCESS) return Fail("vkCreateSemaphore(imageAvailable)", r);

        r = vkCreateFence(device, &fenceInfo, nullptr, &f.fence);
        if (r != VK_SUCCESS) return Fail("vkCreateFence", r);
    }
    return true;
}

void DogRenderer::DestroyFrameData()
{
    VkDevice device = m_vulkan.Device();
    for (FrameData& f : m_frames)
    {
        if (f.fence)          vkDestroyFence(device, f.fence, nullptr);
        if (f.imageAvailable) vkDestroySemaphore(device, f.imageAvailable, nullptr);
        if (f.pool)           vkDestroyCommandPool(device, f.pool, nullptr); // libera también el cmd
        f = {};
    }
}

bool DogRenderer::CreateRenderFinishedSemaphores()
{
    VkSemaphoreCreateInfo semInfo{ VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
    m_renderFinished.resize(m_vulkan.SwapchainImages().size(), VK_NULL_HANDLE);

    for (VkSemaphore& s : m_renderFinished)
    {
        VkResult r = vkCreateSemaphore(m_vulkan.Device(), &semInfo, nullptr, &s);
        if (r != VK_SUCCESS) return Fail("vkCreateSemaphore(renderFinished)", r);
    }
    return true;
}

void DogRenderer::DestroyRenderFinishedSemaphores()
{
    for (VkSemaphore s : m_renderFinished)
    {
        if (s) vkDestroySemaphore(m_vulkan.Device(), s, nullptr);
    }
    m_renderFinished.clear();
}

bool DogRenderer::ResizeSwapchain(uint32_t width, uint32_t height)
{
    vkDeviceWaitIdle(m_vulkan.Device());
    DestroyRenderFinishedSemaphores();

    if (!m_vulkan.RecreateSwapchain(width, height))
    {
        m_lastError = m_vulkan.LastError();
        return false;
    }
    m_resizeRequested = false;
    return CreateRenderFinishedSemaphores();
}

// ------------------------------------------------------------------------
// Ciclo de frame
// ------------------------------------------------------------------------
bool DogRenderer::BeginFrame(Dog::FrameContext& out)
{
    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(m_window, &w, &h);
    if (w == 0 || h == 0)
        return false; // minimizada

    const uint32_t width = static_cast<uint32_t>(w);
    const uint32_t height = static_cast<uint32_t>(h);

    if (m_resizeRequested && !ResizeSwapchain(width, height))
        return false;

    VkDevice device = m_vulkan.Device();
    FrameData& f = m_frames[m_frameIndex];

    // Esperar a que la GPU termine este slot de frame (hace 2 frames).
    vkWaitForFences(device, 1, &f.fence, VK_TRUE, UINT64_MAX);

    uint32_t imageIndex = 0;
    VkResult r = vkAcquireNextImageKHR(device, m_vulkan.Swapchain(), UINT64_MAX,
        f.imageAvailable, VK_NULL_HANDLE, &imageIndex);
    if (r == VK_ERROR_OUT_OF_DATE_KHR)
    {
        ResizeSwapchain(width, height);
        return false;
    }
    if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR)
        return Fail("vkAcquireNextImageKHR", r);

    // Solo se resetea el fence cuando ya sabemos que vamos a enviar trabajo.
    vkResetFences(device, 1, &f.fence);
    vkResetCommandPool(device, f.pool, 0);

    VkCommandBufferBeginInfo beginInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    r = vkBeginCommandBuffer(f.cmd, &beginInfo);
    if (r != VK_SUCCESS) return Fail("vkBeginCommandBuffer", r);

    VkImage image = m_vulkan.SwapchainImages()[imageIndex];

    // UNDEFINED -> COLOR_ATTACHMENT_OPTIMAL
    TransitionImage(f.cmd, image,
        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, 0,
        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);

    out.cmd = f.cmd;
    out.frameIndex = m_frameIndex;
    out.imageIndex = imageIndex;
    out.targetImage = image;
    out.targetView = m_vulkan.SwapchainImageViews()[imageIndex];
    out.extent = m_vulkan.SwapchainExtent();
    return true;
}

void DogRenderer::EndFrame(const Dog::FrameContext& frame)
{
    FrameData& f = m_frames[m_frameIndex];

    // COLOR_ATTACHMENT_OPTIMAL -> PRESENT_SRC
    TransitionImage(frame.cmd, frame.targetImage,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
        VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT, 0);

    vkEndCommandBuffer(frame.cmd);

    VkSemaphoreSubmitInfo waitInfo{ VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO };
    waitInfo.semaphore = f.imageAvailable;
    waitInfo.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;

    VkSemaphoreSubmitInfo signalInfo{ VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO };
    signalInfo.semaphore = m_renderFinished[frame.imageIndex];
    signalInfo.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;

    VkCommandBufferSubmitInfo cmdInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO };
    cmdInfo.commandBuffer = frame.cmd;

    VkSubmitInfo2 submit{ VK_STRUCTURE_TYPE_SUBMIT_INFO_2 };
    submit.waitSemaphoreInfoCount = 1;
    submit.pWaitSemaphoreInfos = &waitInfo;
    submit.commandBufferInfoCount = 1;
    submit.pCommandBufferInfos = &cmdInfo;
    submit.signalSemaphoreInfoCount = 1;
    submit.pSignalSemaphoreInfos = &signalInfo;

    VkResult r = vkQueueSubmit2(m_vulkan.GraphicsQueue(), 1, &submit, f.fence);
    if (r != VK_SUCCESS)
    {
        Fail("vkQueueSubmit2", r);
        return;
    }

    VkSwapchainKHR swapchain = m_vulkan.Swapchain();
    VkPresentInfoKHR present{ VK_STRUCTURE_TYPE_PRESENT_INFO_KHR };
    present.waitSemaphoreCount = 1;
    present.pWaitSemaphores = &m_renderFinished[frame.imageIndex];
    present.swapchainCount = 1;
    present.pSwapchains = &swapchain;
    present.pImageIndices = &frame.imageIndex;

    r = vkQueuePresentKHR(m_vulkan.PresentQueue(), &present);
    if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR)
        m_resizeRequested = true; // se recrea al inicio del próximo frame
    else if (r != VK_SUCCESS)
        Fail("vkQueuePresentKHR", r);

    m_frameIndex = (m_frameIndex + 1) % Dog::kFramesInFlight;
}

// ------------------------------------------------------------------------
// Helpers
// ------------------------------------------------------------------------
void DogRenderer::BeginRendering(const Dog::FrameContext& frame, const VkClearColorValue& clear)
{
    VkRenderingAttachmentInfo color{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
    color.imageView = frame.targetView;
    color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    color.clearValue.color = clear;

    VkRenderingInfo info{ VK_STRUCTURE_TYPE_RENDERING_INFO };
    info.renderArea = { { 0, 0 }, frame.extent };
    info.layerCount = 1;
    info.colorAttachmentCount = 1;
    info.pColorAttachments = &color;

    vkCmdBeginRendering(frame.cmd, &info);

    VkViewport viewport{ 0.0f, 0.0f,
                            static_cast<float>(frame.extent.width),
                            static_cast<float>(frame.extent.height),
                            0.0f, 1.0f };
    VkRect2D scissor{ { 0, 0 }, frame.extent };
    vkCmdSetViewport(frame.cmd, 0, 1, &viewport);
    vkCmdSetScissor(frame.cmd, 0, 1, &scissor);
}

void DogRenderer::EndRendering(const Dog::FrameContext& frame)
{
    vkCmdEndRendering(frame.cmd);
}

void DogRenderer::TransitionImage(VkCommandBuffer cmd, VkImage image,
    VkImageLayout oldLayout, VkImageLayout newLayout,
    VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess,
    VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess)
{
    VkImageMemoryBarrier2 barrier{ VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 };
    barrier.srcStageMask = srcStage;
    barrier.srcAccessMask = srcAccess;
    barrier.dstStageMask = dstStage;
    barrier.dstAccessMask = dstAccess;
    barrier.oldLayout = oldLayout;
    barrier.newLayout = newLayout;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = image;
    barrier.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };

    VkDependencyInfo dep{ VK_STRUCTURE_TYPE_DEPENDENCY_INFO };
    dep.imageMemoryBarrierCount = 1;
    dep.pImageMemoryBarriers = &barrier;
    vkCmdPipelineBarrier2(cmd, &dep);
}
