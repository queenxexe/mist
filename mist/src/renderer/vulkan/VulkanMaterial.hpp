#pragma once
#include <string>
#include <unordered_map>
#include "renderer/Material.hpp"
#include "renderer/vulkan/VulkanShader.hpp"
#include "renderer/vulkan/VulkanBuffer.hpp"
#include "data/RefTypes.hpp"

namespace mist {
	struct VulkanMaterialRenderData {
		std::vector<VkDescriptorSet> descriptorSets;
		std::unordered_map<std::string, GPUBuffer> gpuBuffers;
		std::unordered_map<std::string, std::shared_ptr<Image>> textures;
		bool descriptorDirty = true;
	};

	class VulkanMaterial : public Material {
	public:
		VulkanMaterial(const ShaderRef& shader);
		virtual ~VulkanMaterial() override;
	
		VulkanMaterial(const VulkanMaterial& other) = delete;
		VulkanMaterial& operator=(const VulkanMaterial& other) = delete;

		virtual void Cleanup() override;

		virtual void Bind(const uint8_t renderDataID) override;

		virtual void SetTexture(const uint8_t renderDataID, const std::string& name, const std::shared_ptr<Image>& texture) override;
		virtual void SetUniformData(const uint8_t renderDataID, const std::string& name, const size_t size, const void* value) override;
		virtual void SetStorageData(const uint8_t renderDataID, const std::string& name, const size_t size, const void* value) override;
		virtual void SetPushConstant(const uint8_t renderDataID, const std::string& name, const size_t size, const void* value) override;
		virtual void ForceUpdate(const uint8_t renderDataID) override;
	private:
		void UpdateDescriptors(const uint8_t renderDataID);
		void SetBuffer(VulkanMaterialRenderData& data, GPUBuffer& buffer, const size_t size, const void* value);

		std::unordered_map<std::string, MaterialParameter> parameters;
		std::unordered_map<uint8_t, VulkanMaterialRenderData> materialRenderData;
	};
}