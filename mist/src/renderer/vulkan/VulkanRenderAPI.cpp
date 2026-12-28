#include "VulkanRenderAPI.hpp"
#include "renderer/vulkan/VulkanContext.hpp"
#include "renderer/RenderTypes.hpp"
#include "Application.hpp"
#include "renderer/vulkan/VulkanHelper.hpp"
#include "renderer/vulkan/VulkanMaterial.hpp"
#include "ResourceManagerInternal.hpp"
#include "Log.hpp"

namespace mist {
	void VulkanRenderAPI::Initialize() {
		VulkanContext& context = VulkanContext::GetContext();
		context.Initialize();
	}
	
	void VulkanRenderAPI::Shutdown() {
		VulkanContext& context = VulkanContext::GetContext();
		context.Cleanup();
	}

	void VulkanRenderAPI::BeginFrame() {
		VulkanContext& context = VulkanContext::GetContext();
		context.BeginFrame();
	}

	void VulkanRenderAPI::EndFrame() {
		VulkanContext& context = VulkanContext::GetContext();
		context.EndFrame();
	}

	void VulkanRenderAPI::BeginRenderPass(const uint8_t renderDataID) {
		VulkanContext& context = VulkanContext::GetContext();
		context.BeginRenderPass(renderDataID);
	}

	void VulkanRenderAPI::EndRenderPass() {
		VulkanContext& context = VulkanContext::GetContext();
		context.EndRenderPass();
	}

	// Im aware this isnt great in the long run and all shaders should share one but this will do for now
	void VulkanRenderAPI::UpdateFrameData(const uint8_t renderDataID, const float time, const float deltaTime) {
		UBOFrameData frameData{};
		frameData.Time = time;
		frameData.DeltaTime = deltaTime;

		const auto& materials = ResourceManagerInternal::GetAllMaterials(Application::Get().GetResourceManager());
		for (const auto&[id, material] : materials) {
			material->SetUniformData(renderDataID, "FrameData", sizeof(UBOFrameData), &frameData);
		}
	}

	// Im aware this isnt great in the long run and all shaders should share one but this will do for now
	void VulkanRenderAPI::UpdateDirectionalLight(const uint8_t renderDataID, const DirectionalLight& light) {
		UBODirectionalLightData lightData;
		lightData.LightDir = light.GetTransform().Forward();
		lightData.LightColor = light.lightColor;

		const auto& materials = ResourceManagerInternal::GetAllMaterials(Application::Get().GetResourceManager());
		for (const auto&[id, material] : materials) {
			material->SetUniformData(renderDataID, "DirectionalLightData", sizeof(lightData), &lightData);
		}
	}
	
	// Im aware this isnt great in the long run and all shaders should share one but this will do for now
	void VulkanRenderAPI::UpdateCamera(const uint8_t renderDataID, const Camera& camera) {
		UBOCameraData camData;
		camData.ViewMatrix = camera.GetViewMatrix();
		camData.ProjectionMatrix = VulkanHelper::GetFlippedProjectionMatrix(camera.GetProjectionMatrix());
		camData.depthParams = camera.GetDepthParams();
		camData.CameraPosition = camera.GetTransform().position;

		const auto& materials = ResourceManagerInternal::GetAllMaterials(Application::Get().GetResourceManager());
		for (const auto&[id, material] : materials) {
			material->SetUniformData(renderDataID, "CameraData", sizeof(camData), &camData);
		}
	}

	void VulkanRenderAPI::BindMeshRenderer(const uint8_t renderDataID, const MeshRenderer& meshRenderer) {
		VulkanContext& context = VulkanContext::GetContext();
		std::shared_ptr<VulkanRenderData> data = context.GetRenderData(renderDataID);

		meshRenderer.vBuffer->Bind();
		meshRenderer.iBuffer->Bind();
	}

	void VulkanRenderAPI::NextSubpass() {
		VulkanContext& context = VulkanContext::GetContext();
		vkCmdNextSubpass(context.GetCurrentFrameCommandBuffer(), VK_SUBPASS_CONTENTS_INLINE);
	}

	void VulkanRenderAPI::Draw(uint32_t indexCount) {
		VulkanContext& context = VulkanContext::GetContext();
		vkCmdDrawIndexed(context.GetCurrentFrameCommandBuffer(), indexCount, 1, 0, 0, 0);
	}

	void VulkanRenderAPI::DrawFullscreen() {
		VulkanContext& context = VulkanContext::GetContext();
		vkCmdDraw(context.GetCurrentFrameCommandBuffer(), 3, 1, 0, 0);
	}
	
	void VulkanRenderAPI::WaitForIdle() {
		VulkanContext& context = VulkanContext::GetContext();
		vkDeviceWaitIdle(context.GetDevice());
	}

	void VulkanRenderAPI::Resize(const uint32_t width, const uint32_t height) {
		VulkanContext::GetContext().RecreateSwapchain(width, height);
	}

	uint8_t VulkanRenderAPI::GetFrameIndex() {
		return VulkanContext::GetContext().GetCurrentFrameIndex();
	}

	uint32_t VulkanRenderAPI::GetImageIndex() {
		return VulkanContext::GetContext().GetCurrentImageIndex();
	}
}