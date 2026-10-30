#include "renderer/vulkan/VulkanRenderData.hpp"
#include "renderer/vulkan/VulkanContext.hpp"
#include "renderer/vulkan/VulkanHelper.hpp"
#include "renderer/vulkan/VulkanDebug.hpp"
#include "Application.hpp"
#include "Log.hpp"

namespace mist {
	VkFormat ChooseSwapchainDepthFormat(const FramebufferProperties& properties) {
		bool validFormat = false;
		VkFormat preferredFormat;
		for (uint32_t i = 0; i < properties.attachments.size(); i++) {
			if (VulkanHelper::IsDepthFormat(properties.attachments[i].textureFormat)) {
				preferredFormat = VulkanHelper::GetVkFormat(properties.attachments[i].textureFormat);
				validFormat = true;
			}
		}
		
		if (!validFormat) {
			MIST_INFO("No valid depth buffer selected, skipping depth buffer creation");
			return VK_FORMAT_UNDEFINED;
		}

		return VulkanHelper::FindSupportedDepthStencilFormat(preferredFormat, VK_IMAGE_TILING_OPTIMAL, VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT);
	}

	VkAttachmentDescription CreateAttachmentDescription(const FramebufferType type, const size_t index, const FramebufferTextureProperties& textureProperties) {
		VkAttachmentDescription attachment {};
		attachment.format = VulkanHelper::GetVkFormat(textureProperties.textureFormat);
		attachment.samples = VK_SAMPLE_COUNT_1_BIT;
		attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		attachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		attachment.finalLayout = VulkanHelper::GetVkAttachmentDescriptionFinalLayout(type, index, textureProperties.textureFormat);

		return attachment;
	}

	void VulkanRenderData::CreateRenderpass(const FramebufferProperties& properties) {
		VulkanContext& context = VulkanContext::GetContext();
		
		if (renderPass != VK_NULL_HANDLE)
			vkDestroyRenderPass(context.GetDevice(), renderPass, context.GetAllocationCallbacks());
		
		std::vector<VkAttachmentDescription> attachments;
		std::vector<VkAttachmentReference> colorAttachmentRefs;
		std::vector<VkAttachmentReference> depthAttachmentRefs;
		
		depthAttachmentIndex = -1;
		bool hasDepthAttachment = false;

		for (size_t i = 0; i < properties.attachments.size(); ++i) {
			VkAttachmentDescription attachment = CreateAttachmentDescription(properties.type, i, properties.attachments[i]);
			attachments.push_back(attachment);

			VkAttachmentReference ref {};
			ref.attachment = static_cast<uint32_t>(i);
			if (VulkanHelper::IsDepthFormat(properties.attachments[i].textureFormat)) {
				if (depthAttachmentIndex == -1)
					depthAttachmentIndex = i;

				ref.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
				depthAttachmentRefs.push_back(ref);
				hasDepthAttachment = true;
			} else {
				ref.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
				colorAttachmentRefs.push_back(ref);
			}
		}

		colorAttachmentCount = static_cast<uint32_t>(colorAttachmentRefs.size());

		VkSubpassDescription subpassInfo {};
		subpassInfo.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
		subpassInfo.colorAttachmentCount = colorAttachmentCount;
		subpassInfo.pColorAttachments = colorAttachmentRefs.data();
		subpassInfo.pDepthStencilAttachment = hasDepthAttachment ? &depthAttachmentRefs[0] : nullptr;	// Just uses first in this case

		VkSubpassDependency dependency {};
		dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
		dependency.dstSubpass = 0;
		dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
		dependency.srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
		dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
		dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

		VkRenderPassCreateInfo renderpassInfo {};
		renderpassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
		renderpassInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
		renderpassInfo.pAttachments = attachments.data();
		renderpassInfo.subpassCount = 1;
		renderpassInfo.pSubpasses = &subpassInfo;
		renderpassInfo.dependencyCount = 1;
		renderpassInfo.pDependencies = &dependency;

		CheckVkResult(vkCreateRenderPass(context.GetDevice(), &renderpassInfo, context.GetAllocationCallbacks(), &renderPass));
	}

	void VulkanRenderData::ClearAndResizeFramebufferAttachments(const uint32_t count) {
		for (std::vector<FramebufferAttachment>& attachments : framebufferAttachments) {
			for (FramebufferAttachment& attachment : attachments) {
				attachment.Cleanup();
			}
		}
		framebufferAttachments.clear();
		framebufferAttachments.resize(count);
	}

	void VulkanRenderData::ClearAndResizeFramebuffers(const uint32_t count) {
		VulkanContext& context = VulkanContext::GetContext();
		
		for (VkFramebuffer& framebuffer : framebuffers)
			vkDestroyFramebuffer(context.GetDevice(), framebuffer, context.GetAllocationCallbacks());
		framebuffers.clear();
		framebuffers.resize(count);
	}
	
	VulkanRenderData::VulkanRenderData(const uint8_t ID) : RenderData(ID) {}
	
	void VulkanRenderData::Resize(const uint32_t width, const uint32_t height) {
		VulkanContext& context = VulkanContext::GetContext();
		vkDeviceWaitIdle(context.GetDevice());
		framebufferProperties.width = width;
		framebufferProperties.height = height;
		Reset();	// While the swapchain recreation will reset this. This is still needed for SINGLE render datas
		CreateRenderData(framebufferProperties);
	}

	void VulkanRenderData::Cleanup() {
		VulkanContext& context = VulkanContext::GetContext();

		imguiContext.Cleanup();
		vda.Cleanup();
		pipeline.Cleanup();
		Reset();

		if (renderPass != VK_NULL_HANDLE) {
			vkDestroyRenderPass(context.GetDevice(), renderPass, context.GetAllocationCallbacks());
			renderPass = VK_NULL_HANDLE;
		}
	}

	void VulkanRenderData::Reset() {
		VulkanContext& context = VulkanContext::GetContext();

		for (VkFramebuffer& framebuffer : framebuffers)
			vkDestroyFramebuffer(context.GetDevice(), framebuffer, context.GetAllocationCallbacks());
		framebuffers.clear();

		for (std::vector<FramebufferAttachment>& attachments : framebufferAttachments)
			for (FramebufferAttachment& attachment : attachments)
				attachment.Cleanup();
		framebufferAttachments.clear();
	}

	VkImageLayout VulkanRenderData::GetFirstFramebufferImageLayout() {
		return VulkanHelper::GetVkAttachmentDescriptionLayout(framebufferProperties.type, framebufferProperties.attachments[0].textureFormat);
	}

	VkImageLayout VulkanRenderData::GetFramebufferImageLayout(const size_t attachmentIndex) {
		return VulkanHelper::GetVkAttachmentDescriptionLayout(framebufferProperties.type, framebufferProperties.attachments[attachmentIndex].textureFormat);
	}

	void VulkanRenderData::CreateRenderData(FramebufferProperties& properties) {
		VulkanContext& context = VulkanContext::GetContext();
		framebufferProperties = properties;
		SetViewportAndScissor(properties.width, properties.height);

		switch(properties.type) {
		case FramebufferType::SWAPCHAIN:
			CreateSwapchainFramebuffers(properties);
			break;
		case FramebufferType::SINGLE:
			CreateFramebuffers(properties);
			break;
		}

		// Transitions all depth attachments to correct layout immediately
		if (depthAttachmentIndex != -1) {
			VulkanContext& context = VulkanContext::GetContext();
			context.BeginSingleTimeCommands();
			VkCommandBuffer cmd = context.GetTempCommandBuffer();
			for (auto& attachments : framebufferAttachments) {
				attachments[depthAttachmentIndex].image->TransitionLayout(cmd, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
			}
			context.EndSingleTimeCommands();
		}
	}

	void VulkanRenderData::CreateAttachmentImage(const FramebufferProperties& properties, const TextureFormat& attachmentFormat, const size_t imageIndex, const size_t attachmentIndex) {
		VulkanContext& context = VulkanContext::GetContext();
		bool isDepthFormat = VulkanHelper::IsDepthFormat(attachmentFormat);

		VkImageUsageFlags usage = isDepthFormat ? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT : VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;

		framebufferAttachments[imageIndex][attachmentIndex].image = std::make_shared<VulkanImage>(properties.width, properties.height, attachmentFormat, usage);
		framebufferAttachments[imageIndex][attachmentIndex].isDepth = isDepthFormat;
	}

	void VulkanRenderData::CreateSwapchainFramebuffers(const FramebufferProperties& properties) {
		MIST_ASSERT(properties.type == FramebufferType::SWAPCHAIN, "Trying to create offscreen framebuffer as a swapchain framebuffer");
		VulkanContext& context = VulkanContext::GetContext();

		int framebufferColorIndex;
		for (uint32_t i = 0; i < properties.attachments.size(); ++i) {
			if (VulkanHelper::IsColorFormat(properties.attachments[i].textureFormat)) {
				framebufferColorIndex = i;
				break;
			}
		}

		ClearAndResizeFramebufferAttachments(context.GetSwapchainImageCount());

		for (size_t swapchainImageIndex = 0; swapchainImageIndex < context.GetSwapchainImageCount(); ++swapchainImageIndex) {
			framebufferAttachments[swapchainImageIndex].resize(properties.attachments.size() - 1);
			size_t attachmentIndex = 0;
			for (size_t i = 0; i < properties.attachments.size(); ++i) {
				// Skip as already used for swapchain
				if (framebufferColorIndex == i)
					continue;

				CreateAttachmentImage(properties, properties.attachments[i].textureFormat, swapchainImageIndex, attachmentIndex);
				attachmentIndex++;
			}
		}

		CreateRenderpass(properties);

		ClearAndResizeFramebuffers(context.GetSwapchainImageCount());
		for (size_t i = 0; i < context.GetSwapchainImageCount(); ++i) {
			std::vector<VkImageView> attachments { context.GetSwapchainImageView(i) };

			for (FramebufferAttachment& attachment : framebufferAttachments[i]) {
				attachments.push_back(attachment.image->GetImageView());
			}

			VkFramebufferCreateInfo framebufferInfo {};
			framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
			framebufferInfo.renderPass = renderPass;
			framebufferInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
			framebufferInfo.pAttachments = attachments.data();
			framebufferInfo.width = properties.width;
			framebufferInfo.height = properties.height;
			framebufferInfo.layers = 1;
			
			CheckVkResult(vkCreateFramebuffer(context.GetDevice(), &framebufferInfo, context.GetAllocationCallbacks(), &framebuffers[i]));
		}

		context.BeginSingleTimeCommands();
		VkCommandBuffer cmd = context.GetTempCommandBuffer();
		for (size_t i = 0; i < context.GetSwapchainImageCount(); ++i) {
			for (FramebufferAttachment& attachment : framebufferAttachments[i]) {
				VkImageLayout targetLayout = attachment.isDepth ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
				attachment.image->TransitionLayout(cmd, targetLayout);
			}
		}
		context.EndSingleTimeCommands();
	}

	void VulkanRenderData::CreateFramebuffers(const FramebufferProperties& properties) {
		MIST_ASSERT(properties.type != FramebufferType::SWAPCHAIN, "Trying to create swapchain buffer as an offscreen framebuffer");
		VulkanContext& context = VulkanContext::GetContext();
		uint32_t framebufferCount = context.GetSwapchainImageCount();
		
		ClearAndResizeFramebufferAttachments(framebufferCount);
		for (size_t imageIndex = 0; imageIndex < framebufferCount; ++imageIndex) {
			framebufferAttachments[imageIndex].resize(properties.attachments.size());
			for (size_t i = 0; i < properties.attachments.size(); ++i) {
				CreateAttachmentImage(properties, properties.attachments[i].textureFormat, imageIndex, i);
			}
		}

		CreateRenderpass(properties);

		ClearAndResizeFramebuffers(framebufferCount);
		for (size_t i = 0; i < framebufferCount; ++i) {
			std::vector<VkImageView> attachments;
			for (FramebufferAttachment& attachment : framebufferAttachments[i]) {
				attachments.push_back(attachment.image->GetImageView());
			}

			VkFramebufferCreateInfo framebufferInfo {};
			framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
			framebufferInfo.renderPass = renderPass;
			framebufferInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
			framebufferInfo.pAttachments = attachments.data();
			framebufferInfo.width = properties.width;
			framebufferInfo.height = properties.height;
			framebufferInfo.layers = 1;
			
			CheckVkResult(vkCreateFramebuffer(context.GetDevice(), &framebufferInfo, context.GetAllocationCallbacks(), &framebuffers[i]));
		}

		context.BeginSingleTimeCommands();
		VkCommandBuffer cmd = context.GetTempCommandBuffer();
		for (size_t i = 0; i < framebufferCount; ++i) {
			for (size_t j = 0; j < framebufferAttachments[i].size(); ++j) {
				VkImageLayout targetLayout = framebufferAttachments[i][j].isDepth ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
				framebufferAttachments[i][j].image->TransitionLayout(cmd, targetLayout);
			}
		}
		context.EndSingleTimeCommands();
	}

	void VulkanRenderData::SetViewportAndScissor(const uint32_t width, const uint32_t height) {
		viewport = {
			.x = 0,
			.y = 0,
			.width = static_cast<float>(width),
			.height = static_cast<float>(height),
			.minDepth = 0.0f,
			.maxDepth = 1.0f
		};

		scissor = {
			.offset = { 0, 0 },
			.extent = { width, height }
		};
	}
}